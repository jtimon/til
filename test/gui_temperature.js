// Optional #507 experiment. From the checkout root after make:
//   xvfb-run -a node test/gui_temperature.js
// Uses the checkout compiler and Chromium's debugging pipe; no npm packages.
'use strict';
const assert = require('node:assert/strict');
const {execFileSync, spawn} = require('node:child_process');
const fs = require('node:fs');
const path = require('node:path');
const {pathToFileURL} = require('node:url');

// Consume only the requested unit of the compiler's typed observer output.
// Its body contains straight-line hoisted declarations, then a return.
function declarations(source, phase) {
    const ast = execFileSync('bin/til', ['ast', '--phase='+phase, source],
        {encoding: 'utf8', maxBuffer: 128 * 1024 * 1024});
    const marker = `\nunit ${source}\n`;
    assert.ok(ast.includes(marker), `missing typed unit ${source}`);
    const stack = [], root = [];
    for (const line of ast.split(marker)[1].split('\nunit ')[0].trim().split('\n')) {
        const [depth, kind, loc, type] = line.split(' ');
        const attrs = Object.fromEntries([...line.matchAll(/ (\w+)=(?:"((?:\\.|[^"\\])*)"|(\S+))/g)]
            .map(([, key, quoted, bare]) => [key, quoted === undefined ? bare : observerText(quoted)]));
        const node = {kind, type, attrs, children: []};
        const d = Number(depth);
        (d ? stack[d-1].children : root).push(node);
        stack.length = d; stack.push(node);
    }
    return root[0].children;
}

// Observer strings quote UTF-8 bytes outside ASCII as \xNN.
function observerText(s) {
    const bytes = s.replace(/\\(?:x([\da-f]{2})|([\\"nrt]))/g, (_,hex,c) =>
        hex ? String.fromCharCode(parseInt(hex,16)) : ({n:'\n',r:'\r',t:'\t'}[c] ?? c));
    return Buffer.from(bytes,'latin1').toString('utf8');
}

// Recognize the fixture's form initializer, ordered bindings and return.
// Read the parsed view before the typer hoists its labels into temporaries.
function formDefinition(source, name) {
    const view = declarations(source,'parsed').find(d => d.attrs.name === name);
    const [body] = view.children[0].children;
    const [local,...rest] = body.children;
    assert.equal(local.kind,'Decl');
    const [ctor] = local.children[0].children;
    assert.equal(ctor.attrs.name,'TemperatureForm');
    const inputs = [], outputs = [];
    const ret = rest.pop(); assert.equal(ret.kind,'Return'); assert.equal(ret.children[0].attrs.name,local.attrs.name);
    for (const call of rest) {
        assert.equal(call.kind,'FCall');
        const [method,label,calc,...bindings] = call.children;
        assert.equal(method.kind,'FieldAccess'); assert.equal(method.children[0].attrs.name,local.attrs.name);
        assert.equal(label.kind,'LiteralStr');
        if (method.attrs.name === 'input') {
            const name=label.attrs.value;
            assert.match(name,/^[a-z][a-z0-9_]*$/); assert.ok(!inputs.some(f=>f.name===name));
            assert.equal(calc.kind,'LiteralStr'); inputs.push({name,label:calc.attrs.value,choices:[]}); continue;
        }
        if (method.attrs.name === 'option') {
            const input=inputs.find(f=>f.name===label.attrs.value); assert.ok(input);
            assert.equal(calc.kind,'LiteralStr'); assert.equal(bindings.length,1);
            assert.equal(bindings[0].kind,'LiteralNum'); assert.match(bindings[0].attrs.text,/^\d+$/);
            const value=Number(bindings[0].attrs.text); assert.equal(value,value|0);
            assert.ok(!input.choices.some(c=>c.value===value));
            input.choices.push({label:calc.attrs.value,value}); continue;
        }
        const type = {decimal:'F64',integer:'I32',amount:'F64'}[method.attrs.name]; assert.ok(type);
        assert.equal(calc.kind,'Ident');
        const amount = method.attrs.name === 'amount';
        const params=amount ? ['F64','I32','I32'] : [type]; assert.equal(bindings.length,params.length);
        const names=bindings.map(b=>{
            assert.equal(b.kind,'LiteralStr'); assert.ok(inputs.some(f=>f.name===b.attrs.value), `unknown field ${b.attrs.value}`);
            return b.attrs.value;
        });
        outputs.push({label:label.attrs.value, calc:calc.attrs.name, type, params, names, amount});
    }
    return {inputs,outputs};
}

function functionsJS(source, outputs) {
    function identifier(name) {
        assert.match(name, /^[A-Za-z][A-Za-z0-9_]*$/);
        return 'til_' + name;
    }
    function expression(node, type) {
        assert.equal(node.type, type);
        if (node.kind === 'Ident') return identifier(node.attrs.name);
        if (node.kind === 'LiteralNum') {
            assert.match(node.attrs.text, /^\d+$/); return node.attrs.text;
        }
        assert.equal(node.kind, 'FCall'); assert.equal(node.children.length, 3);
        const [member, lhs, rhs] = node.children;
        if (member.kind === 'Ident' && member.attrs.name === 'cast') {
            assert.equal(type,'F64'); assert.equal(rhs.attrs.name,'F64');
            return expression(lhs,'I32'); // Every I32 is exactly representable in JS Number.
        }
        assert.equal(member.kind, 'FieldAccess');
        assert.equal(member.children[0].attrs.name, type);
        const op = {add: '+', sub: '-', mul: '*', div: '/'}[member.attrs.name];
        assert.ok(op, `unsupported operation ${member.attrs.name}`);
        const a = expression(lhs, type), b = expression(rhs, type);
        if (type === 'I32' && op === '*') return `Math.imul(${a}, ${b})`;
        const arithmetic = `(${a} ${op} ${b})`;
        // ToInt32 truncates toward zero and wraps signed overflow. It also
        // maps infinity/NaN to 0, matching Til's integer divide by zero.
        return type === 'I32' ? `(${arithmetic} | 0)` : arithmetic;
    }
    const typed = declarations(source,'typed');
    return [...new Map(outputs.map(o => [o.calc,o]))].map(([name,output]) => {
        const decl = typed.find(d => d.attrs.name === name);
        assert.equal(decl.kind, 'Decl'); const [fn] = decl.children;
        assert.equal(fn.kind, 'FuncDef');
        const type = fn.attrs.return_type, body = fn.children.at(-1), params = fn.children.slice(0,-1);
        assert.equal(type,output.type); assert.deepEqual(params.map(p=>p.attrs.til_type),output.params);
        assert.equal(body.kind, 'Body');
        const lines = body.children.map(stmt => {
            const rhs = expression(stmt.children[0], type);
            if (stmt.kind === 'Return') return `return ${rhs};`;
            assert.equal(stmt.kind, 'Decl'); return `const ${identifier(stmt.attrs.name)} = ${rhs};`;
        });
        return `function ${identifier(decl.attrs.name)}(${params.map(p=>identifier(p.attrs.name)).join(', ')}) {\n${lines.join('\n')}\n}`;
    }).join('\n');
}

function page(source, name) {
    const {inputs,outputs} = formDefinition(source,name);
    const escape = s => s.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;');
    const id=name=>`field-${name}`;
    const optionId=(f,i)=>`${id(f.name)}-${i}`;
    function renderInput(f) {
        if (!f.choices.length) return `<label for="${id(f.name)}">${escape(f.label)}</label> <input id="${id(f.name)}" name="${f.name}" type="number" step="any">`;
        return `<fieldset><legend>${escape(f.label)}</legend>${f.choices.map((c,i)=>
            `<label for="${optionId(f,i)}">${escape(c.label)}</label><input id="${optionId(f,i)}" type="radio" name="${f.name}" value="${c.value}"${i===0?' checked':''}>`).join('\n')}</fieldset>`;
    }
    function relatedIds(name) {
        const f=inputs.find(f=>f.name===name);
        return f.choices.length ? f.choices.map((_,i)=>optionId(f,i)) : [id(name)];
    }
    return `<!doctype html><meta charset="utf-8"><title>${escape(inputs[0].label)}</title>
${inputs.map(renderInput).join('\n')}
${outputs.map((o,i) => `<div><label for="r${i}">${escape(o.label)}</label> <output id="r${i}" for="${o.names.flatMap(relatedIds).join(' ')}"></output></div>`).join('\n')}
<script>${functionsJS(source,outputs)}
const fields = [...document.querySelectorAll('input')];
function update() {
    const values = Object.fromEntries(fields.filter(f=>f.type!=='radio'||f.checked).map(f=>[f.name, f.type==='radio'?Number(f.value):f.valueAsNumber]));
    ${outputs.map((o,i) => {
        const args=o.names.map(name=>`values[${JSON.stringify(name)}]`);
        const accepts = args.map((n,j)=>o.params[j] === 'I32' ? `${n} === (${n} | 0)` : `Number.isFinite(${n})`).join(' && ');
        const call=`til_${o.calc}(${args.join(', ')})`;
        return `document.getElementById('r${i}').value = ${accepts} ? ${call}${o.amount ? '.toFixed(2)' : ''} : '';`;
    }).join('\n    ')}
}
for (const field of fields) field.addEventListener('input',update);</script>`;
}

// Drive real input and observe the DOM before blur. Keep the child alive
// only for this check, and reject pending commands if it exits early.
async function browserReadings(file, profile, saleOrder) {
    const child = spawn('chromium', ['--headless', '--disable-dev-shm-usage',
        '--remote-debugging-pipe', '--user-data-dir='+path.resolve(profile), 'about:blank'],
        {stdio: ['ignore','ignore','inherit','pipe','pipe']});
    let sessionId, serial=0, buf=''; const pending = new Map();
    function stopped(err) { for (const p of pending.values()) p.reject(err); pending.clear(); }
    const closed = new Promise(resolve => child.once('close', code => {
        stopped(new Error(`Chromium closed: ${code}`)); resolve();
    }));
    child.on('error', stopped); child.stdio[3].on('error', stopped);
    child.stdio[4].setEncoding('utf8').on('data', data => {
        buf += data; let end;
        while ((end=buf.indexOf('\0')) >= 0) {
            const m=JSON.parse(buf.slice(0,end)); buf=buf.slice(end+1);
            if (!m.id) continue;
            const p=pending.get(m.id); pending.delete(m.id);
            if (m.error) p.reject(new Error(m.error.message)); else p.resolve(m.result);
        }
    });
    function cmd(method, params={}) {
        const id=++serial;
        return new Promise((resolve,reject) => {
            pending.set(id,{resolve,reject});
            child.stdio[3].write(JSON.stringify({id,method,params,sessionId})+'\0');
        });
    }
    async function key(key, code, windowsVirtualKeyCode) {
        for (const type of ['keyDown','keyUp']) await cmd('Input.dispatchKeyEvent',{type,key,code,windowsVirtualKeyCode});
    }
    const timer=setTimeout(()=>child.kill('SIGKILL'),30000);
    try {
        const {targetInfos}=await cmd('Target.getTargets');
        ({sessionId}=await cmd('Target.attachToTarget',{targetId:targetInfos.find(t=>t.type==='page').targetId,flatten:true}));
        const url=pathToFileURL(path.resolve(file)).href;
        await cmd('Page.navigate',{url});
        // Wait for this document, not the initial about:blank.
        const evaluate=async expression=>(await cmd('Runtime.evaluate',{expression})).result.value;
        while (!await evaluate(`location.href === ${JSON.stringify(url)} && document.readyState === 'complete'`))
            await new Promise(resolve=>setTimeout(resolve,20));
        await key('Tab','Tab',9);
        const focused=()=>evaluate('document.activeElement.id');
        assert.equal(await focused(),'field-'+(saleOrder ? saleOrder[0] : 'celsius'));
        const readings=[];
        const labels=JSON.parse(await evaluate(`JSON.stringify([...document.querySelectorAll('legend,input,output')].map(e=>e.tagName==='LEGEND'?e.textContent:e.labels[0].textContent))`));
        if (saleOrder) {
            const insert=text=>cmd('Input.insertText',{text});
            const read=async()=>readings.push(await evaluate(`document.querySelector('output').value`));
            const sample={quantity:'3',price:'2.50'};
            await insert(sample[saleOrder[0]]); await read(); await key('Tab','Tab',9);
            assert.equal(await focused(),'field-'+saleOrder[1]);
            await insert(sample[saleOrder[1]]); await read();
            assert.equal(await evaluate(`document.querySelector('output').getAttribute('for')`),'field-price field-quantity field-shipping-0 field-shipping-1');
            await key('Tab','Tab',9);
            const checked=()=>evaluate(`Array.from(document.querySelectorAll('input[name="shipping"]:checked'),r=>r.labels[0].textContent).join('/')`);
            assert.equal(await focused(),'field-shipping-0'); assert.equal(await checked(),'Pickup');
            await key('ArrowRight','ArrowRight',39); assert.equal(await checked(),'Delivery'); await read();
            await key('ArrowLeft','ArrowLeft',37); assert.equal(await checked(),'Pickup'); await read();
            for (const [name,text] of Object.entries(sample)) assert.equal(await evaluate(`document.getElementById('field-${name}').value`),text);
            await evaluate(`document.getElementById('field-quantity').focus()`);
            await key('Backspace','Backspace',8); await read();
            await insert('4'); await read(); await evaluate(`document.getElementById('field-price').focus()`);
            for (let i=0;i<4;i++) await key('Backspace','Backspace',8);
            await read(); await insert('0'); await read();
            return {labels,readings};
        }
        for (const text of ['0','-40','7','-7','2.5','-2.5','7.0']) {
            await cmd('Input.insertText',{text}); readings.push(await evaluate(`Array.from(document.querySelectorAll('output'), o=>o.value).join('/')`));
            for (const ch of text) await key('Backspace','Backspace',8);
            assert.ok(await evaluate(`Array.from(document.querySelectorAll('output')).every(o=>o.value==='')`));
        }
        return {labels,readings};
    } finally { clearTimeout(timer); child.kill(); await closed; }
}

async function main() {
    const dir=fs.mkdtempSync('tmp/gui-temperature-');
    try {
        fs.mkdirSync(`${dir}/imports`);
        const formula=`${dir}/imports/temperature.til`, desktop=`${dir}/desktop.til`;
        const original=fs.readFileSync('test/imports/temperature.til','utf8');
        fs.writeFileSync(desktop,fs.readFileSync('test/gui_temperature.til','utf8')
            .replace('link_c("templeos/', 'link_c("../../test/templeos/'));
        const changed=original.replace('c * 9 / 5 + 32','(c + 10) * 2'); assert.notEqual(changed,original);
        const relabeled=original.replace('"Celsius"','"Temperature (\u00b0C)"')
            .replace(/(    form\.integer\([^\n]+)\n(    form\.decimal\("Decimal half"[^\n]+)/,'$2\n$1')
            .replace(/(    form\.input\("quantity"[^\n]+)\n(    form\.input\("price"[^\n]+)/,'$2\n$1');
        const labels=['Celsius','Fahrenheit','Integer half','Decimal half'];
        for (const [source, expected, expectedLabels] of [
            [original,['32/0/0','-40/-20/-20','44.6/3/3.5','19.4/-3/-3.5','36.5//1.25','27.5//-1.25','44.6/3/3.5'],labels],
            [changed,['20/0/0','-60/-20/-20','34/3/3.5','6/-3/-3.5','25//1.25','15//-1.25','34/3/3.5'],labels],
            [relabeled,['32/0/0','-40/-20/-20','44.6/3.5/3','19.4/-3.5/-3','36.5/1.25/','27.5/-1.25/','44.6/3.5/3'],['Temperature (\u00b0C)','Fahrenheit','Decimal half','Integer half']]
        ]) {
            fs.writeFileSync(formula,source);
            const log=execFileSync('bin/til',['run','--force-rebuild','-o',`${dir}/desktop`,'-c',`${dir}/desktop.c`,desktop],{encoding:'utf8'});
            const native={labels:[...log.matchAll(/^label:(.*)$/gm)].map(m=>m[1]), readings:[...log.matchAll(/^reading:(.*)$/gm)].map(m=>m[1])};
            assert.deepEqual(native,{labels:expectedLabels,readings:expected});
            fs.writeFileSync(`${dir}/temperature.html`,page(formula,'temperature_form'));
            assert.deepEqual(await browserReadings(`${dir}/temperature.html`,`${dir}/profile`),native);
            console.log('Desktop and Chromium:',native.labels.join(' / '),native.readings.join(', '));
            if (source!==changed) {
                const totals=[...log.matchAll(/^total:(.*)$/gm)].map(m=>m[1]);
                assert.deepEqual(totals,['','7.50','10.50','7.50','','10.00','','0.00']);
                const order=source===original ? ['quantity','price'] : ['price','quantity'];
                const saleLabels=[...order.map(name=>({quantity:'Quantity',price:'Unit price'})[name]),'Fulfillment','Pickup','Delivery'];
                assert.deepEqual([...log.matchAll(/^sale label:(.*)$/gm)].map(m=>m[1]),saleLabels);
                fs.writeFileSync(`${dir}/temperature.html`,page(formula,'price_form'));
                assert.deepEqual(await browserReadings(`${dir}/temperature.html`,`${dir}/profile`,order),
                    {labels:[...saleLabels,'Total'],readings:totals});
                console.log('Desktop and Chromium totals:', JSON.stringify(totals));
            }
        }
    } finally { fs.rmSync(dir,{recursive:true,force:true}); }
}
main().catch(err=>{console.error(err);process.exitCode=1;});
