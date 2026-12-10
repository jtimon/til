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
    let submit;
    const ret = rest.pop(); assert.equal(ret.kind,'Return'); assert.equal(ret.children[0].attrs.name,local.attrs.name);
    for (const call of rest) {
        assert.equal(call.kind,'FCall');
        const [method,label,calc,...bindings] = call.children;
        assert.equal(method.kind,'FieldAccess'); assert.equal(method.children[0].attrs.name,local.attrs.name);
        assert.equal(label.kind,'LiteralStr');
        if (method.attrs.name === 'on_submit') {
            assert.equal(submit,undefined); assert.equal(bindings.length,3);
            const [source,handler,note]=bindings; assert.equal(note.kind,'LiteralStr');
            assert.equal(calc.kind,'LiteralStr'); assert.equal(source.kind,'LiteralStr'); assert.equal(handler.kind,'Ident');
            const index=outputs.findIndex(o=>o.label===source.attrs.value);
            assert.ok(outputs[index]?.amount,'submit source must be an amount output');
            submit={button:label.attrs.value,receipt:calc.attrs.value,index,handler:handler.attrs.name,note:note.attrs.value}; continue;
        }
        if (method.attrs.name === 'input') {
            const name=label.attrs.value;
            assert.match(name,/^[a-z][a-z0-9_]*$/); assert.ok(!inputs.some(f=>f.name===name));
            assert.equal(calc.kind,'LiteralStr'); inputs.push({name,label:calc.attrs.value,choices:[],rules:[]}); continue;
        }
        if (method.attrs.name === 'validate' || method.attrs.name === 'validate_with') {
            const input=inputs.find(f=>f.name===label.attrs.value); assert.ok(input);
            const names=[input.name]; let predicate=calc;
            if (method.attrs.name === 'validate_with') {
                assert.equal(calc.kind,'LiteralStr'); assert.ok(inputs.some(f=>f.name===calc.attrs.value));
                names.push(calc.attrs.value); predicate=bindings.shift();
            }
            assert.equal(predicate.kind,'Ident'); assert.equal(bindings.length,1); assert.equal(bindings[0].kind,'LiteralStr');
            input.rules.push({calc:predicate.attrs.name,names,message:bindings[0].attrs.value}); continue;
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
    return {inputs,outputs,submit};
}

function functionsJS(source, outputs, submit, inputs) {
    function identifier(name) {
        assert.match(name, /^[A-Za-z][A-Za-z0-9_]*$/);
        return 'til_' + name;
    }
    function expression(node, type) {
        assert.equal(node.type, type);
        if (node.kind === 'Ident') return identifier(node.attrs.name);
        if (node.kind === 'FieldAccess') {
            const [base]=node.children;
            assert.equal(base.kind,'Ident'); assert.equal(base.type,'StructSym(Applied)');
            return `${identifier(base.attrs.name)}.${identifier(node.attrs.name)}`;
        }
        if (node.kind === 'LiteralNum') {
            assert.match(node.attrs.text, /^-?\d+$/); return node.attrs.text;
        }
        if (node.kind === 'LiteralBool') { assert.match(node.attrs.value,/^(true|false)$/); return node.attrs.value; }
        assert.equal(node.kind, 'FCall');
        const [member, lhs, rhs] = node.children;
        if (member.kind==='FieldAccess' && member.attrs.name==='clone') {
            assert.ok(['I32','F64','StructSym(Str)'].includes(type)); assert.equal(node.children.length,2);
            return expression(lhs,type);
        }
        assert.equal(node.children.length, 3);
        if (member.kind === 'Ident' && member.attrs.name === 'cast') {
            if (type==='I32') {
                assert.equal(rhs.attrs.name,'I32'); return `checkedI32(${expression(lhs,'F64')})`;
            }
            assert.equal(type,'F64'); assert.equal(rhs.attrs.name,'F64');
            return expression(lhs,'I32'); // Every I32 is exactly representable in JS Number.
        }
        assert.equal(member.kind, 'FieldAccess');
        if (type==='Bool') {
            const cmp={eq:'===',lt:'<',gt:'>',lte:'<='}[member.attrs.name]; assert.ok(cmp);
            assert.equal(member.children[0].attrs.name,'F64');
            return `(${expression(lhs,'F64')} ${cmp} ${expression(rhs,'F64')})`;
        }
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
    const functions=new Map(outputs.map(o=>[o.calc,o]));
    for (const f of inputs) for (const rule of f.rules) functions.set(rule.calc,{params:rule.names.map(()=>'F64'),type:'Bool'});
    if (submit) functions.set(submit.handler,{params:['CustomSym(Applied)','F64','StructSym(Str)'],type:''});
    return [...functions].map(([name,output]) => {
        const decl = typed.find(d => d.attrs.name === name);
        assert.equal(decl.kind, 'Decl'); const [fn] = decl.children;
        assert.equal(fn.kind, 'FuncDef');
        const type = fn.attrs.return_type, body = fn.children.at(-1), params = fn.children.slice(0,-1);
        assert.equal(type,output.type); assert.deepEqual(params.map(p=>p.attrs.til_type),output.params);
        assert.equal(body.kind, 'Body');
        function statement(stmt) {
            if (stmt.kind==='If') {
                assert.equal(stmt.children.length,2); const [test,block]=stmt.children; assert.equal(block.kind,'Body');
                return `if (${expression(test,'Bool')}) {\n${block.children.map(statement).join('\n')}\n}`;
            }
            if (stmt.kind==='FieldAssign') {
                const [state,rhs]=stmt.children;
                assert.equal(type,''); assert.equal(state.kind,'Ident'); assert.equal(state.attrs.name,params[0].attrs.name);
                return `${identifier(state.attrs.name)}.${identifier(stmt.attrs.name)} = ${expression(rhs,rhs.type)};`;
            }
            const rhs = expression(stmt.children[0],stmt.kind==='Return'?type:stmt.type);
            if (stmt.kind === 'Return') return `return ${rhs};`;
            assert.equal(stmt.kind, 'Decl'); return `const ${identifier(stmt.attrs.name)} = ${rhs};`;
        }
        const lines=body.children.map(statement);
        return `function ${identifier(decl.attrs.name)}(${params.map(p=>identifier(p.attrs.name)).join(', ')}) {\n${lines.join('\n')}\n}`;
    }).join('\n');
}

function markup({inputs,outputs,submit}) {
    const escape = s => s.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;');
    const id=name=>`field-${name}`;
    const optionId=(f,i)=>`${id(f.name)}-${i}`;
    function renderInput(f) {
        if (!f.choices.length) {
            const errorId=`error-${f.name}`;
            return `<label for="${id(f.name)}">${escape(f.label)}</label> <input id="${id(f.name)}" name="${f.name}" type="number" step="any"${f.rules.length ? ` aria-describedby="${errorId}" aria-invalid="false"> <span id="${errorId}" hidden></span>` : '>'}`;
        }
        return `<fieldset><legend>${escape(f.label)}</legend>${f.choices.map((c,i)=>
            `<label for="${optionId(f,i)}">${escape(c.label)}</label><input id="${optionId(f,i)}" type="radio" name="${f.name}" value="${c.value}"${i===0?' checked':''}>`).join('\n')}</fieldset>`;
    }
    function relatedIds(name) {
        const f=inputs.find(f=>f.name===name);
        return f.choices.length ? f.choices.map((_,i)=>optionId(f,i)) : [id(name)];
    }
    return `<!doctype html><meta charset="utf-8"><title>${escape(inputs[0].label)}</title>
${submit ? `<style>@font-face{font-family:TilLogo;src:url(data:font/ttf;base64,${fs.readFileSync('img/til_logo.ttf').toString('base64')})}#saved-note{font-family:TilLogo,sans-serif}</style><form>` : ''}
${inputs.map(renderInput).join('\n')}
${outputs.map((o,i) => `<div><label for="r${i}">${escape(o.label)}</label> <output id="r${i}" for="${o.names.flatMap(relatedIds).join(' ')}"></output></div>`).join('\n')}
${submit ? `<label for="note">${escape(submit.note)}</label> <input id="note" type="text"><button type="submit">${escape(submit.button)}</button><label for="receipt">${escape(submit.receipt)}</label> <output id="receipt" data-count="0"></output> <span id="saved-note"></span></form>` : ''}`;
}

function page(source, name) {
    const form = formDefinition(source,name);
    const {inputs,outputs,submit} = form;
    const id=name=>`field-${name}`;
    return `${markup(form)}\n<script>${functionsJS(source,outputs,submit,inputs)}
const fields = [...document.querySelectorAll('input')];
const whole = n => n === (n | 0);
function checkedI32(n) {
    const i=Math.trunc(n);
    if (!whole(i)) throw Error('cast out of I32 range');
    return i;
}
function update() {
    const values = Object.fromEntries(fields.filter(f=>f.type!=='radio'||f.checked).map(f=>[f.name, f.type==='radio'?Number(f.value):f.valueAsNumber]));
    const invalid = new Set();
    ${inputs.filter(f=>f.rules.length).map(f=>`{
        const field=document.getElementById('${id(f.name)}'), error=document.getElementById('error-${f.name}');
        let message='';
        if (field.value!=='' || field.validity.badInput) {
            ${f.rules.map(r=>{
                const args=r.names.map(name=>`values[${JSON.stringify(name)}]`);
                const missing=args.map(arg=>`!Number.isFinite(${arg})`).join(' || ');
                return `if (field.validity.badInput || ${missing} || !til_${r.calc}(${args.join(', ')})) message=${JSON.stringify(r.message).replaceAll('<','\\u003c')};`;
            }).join(' else ')}
        }
        error.hidden=!message; error.textContent=message;
        field.setAttribute('aria-invalid',String(!!message)); field.setCustomValidity(message);
        if (message) invalid.add(field.name);
    }`).join('\n')}
    for (const name of invalid) values[name]=NaN;
    ${outputs.map((o,i) => {
        const args=o.names.map(name=>`values[${JSON.stringify(name)}]`);
        const accepts = args.map((n,j)=>o.params[j] === 'I32' ? `whole(${n})` : `Number.isFinite(${n})`).join(' && ');
        const call=`til_${o.calc}(${args.join(', ')})`;
        return `const result${i} = ${accepts} ? ${call} : null;\n    document.getElementById('r${i}').value = result${i} === null ? '' : result${i}${o.amount ? '.toFixed(2)' : ''};`;
    }).join('\n    ')}
    ${submit ? `return result${submit.index};` : ''}
}
for (const field of fields) field.addEventListener('input',update);
${submit ? `const state = {til_amount:0,til_count:0,til_note:''};
document.querySelector('form').addEventListener('submit', event => {
    event.preventDefault();
    const amount=update(); if (amount === null) return;
    til_${submit.handler}(state,amount,document.getElementById('note').value);
    document.getElementById('saved-note').textContent=state.til_note;
    const receipt=document.getElementById('receipt');
    receipt.value=state.til_amount.toFixed(2); receipt.dataset.count=state.til_count;
});` : ''}</script>`;
}

// Drive real input and observe the DOM before blur. Keep the child alive
// only for this check, and reject pending commands if it exits early.
async function withBrowser(file, profile, exercise) {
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
            if (m.method==='Runtime.exceptionThrown') console.error(m.params.exceptionDetails.exception?.description ?? m.params.exceptionDetails.text);
            if (m.method==='Runtime.consoleAPICalled') for (const arg of m.params.args) { if (typeof arg.value==='string' && arg.value.includes('panic')) console.error(arg.value); }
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
        for (const type of ['keyDown','keyUp']) await cmd('Input.dispatchKeyEvent',{type,key,code,windowsVirtualKeyCode,
            ...(type==='keyDown' && key==='Enter' ? {text:'\r'} : {})});
    }
    const timer=setTimeout(()=>child.kill('SIGKILL'),30000);
    try {
        const {targetInfos}=await cmd('Target.getTargets');
        ({sessionId}=await cmd('Target.attachToTarget',{targetId:targetInfos.find(t=>t.type==='page').targetId,flatten:true}));
        await cmd('Runtime.enable');
        const url=pathToFileURL(path.resolve(file)).href;
        await cmd('Page.navigate',{url});
        // Wait for this document, not the initial about:blank.
        const evaluate=async expression=>(await cmd('Runtime.evaluate',{expression})).result.value;
        while (!await evaluate(`location.href === ${JSON.stringify(url)} && document.readyState === 'complete' && !document.querySelector('[inert]')`))
            await new Promise(resolve=>setTimeout(resolve,20));
        return await exercise({cmd,key,evaluate});
    } finally {
        // Let Chromium finish its profile writes before the fixture removes
        // the scratch directory. Keep the existing timeout for a stuck exit.
        if (child.exitCode===null && child.signalCode===null) await cmd('Browser.close');
        await closed; clearTimeout(timer);
    }
}

async function browserReadings(file, profile, saleOrder, raised=false) {
    return withBrowser(file,profile,async ({cmd,key,evaluate})=>{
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
            const receipt=async(value,count)=>assert.deepEqual(JSON.parse(await evaluate(`JSON.stringify([document.getElementById('receipt').value,Number(document.getElementById('receipt').dataset.count)])`)),[value,count]);
            await receipt('',0);
            const pos=JSON.parse(await evaluate(`JSON.stringify((()=>{const r=document.querySelector('button').getBoundingClientRect();return {x:r.x+r.width/2,y:r.y+r.height/2}})())`));
            async function apply() {
                for (const type of ['mousePressed','mouseReleased']) await cmd('Input.dispatchMouseEvent',{type,button:'left',clickCount:1,...pos});
            }
            const noteFocus=()=>evaluate(`document.getElementById('note').focus()`);
            const saved=()=>evaluate(`document.getElementById('saved-note').textContent`);
            await noteFocus(); await insert('T');
            await apply();
            await receipt('7.50',1); assert.equal(await saved(),'T');
            await noteFocus(); await insert('\u00e9'); assert.equal(await saved(),'T');
            await evaluate(`document.getElementById('field-quantity').focus()`);
            await key('End','End',35); await insert('.5');
            const fieldError=()=>evaluate(`(()=>{const q=document.getElementById('field-quantity'), e=document.getElementById(q.getAttribute('aria-describedby')); return e.hidden ? '' : e.textContent})()`);
            assert.equal(await fieldError(),'Enter a whole number'); assert.equal(await evaluate('r0.value'),'');
            await key('Enter','Enter',13); await receipt('7.50',1);
            for(let i=0;i<3;i++) await key('Backspace','Backspace',8);
            await insert('4'); assert.equal(await fieldError(),''); assert.equal(await evaluate('r0.value'),'10.00');
            await apply(); await receipt('10.00',2); assert.equal(await saved(),'T\u00e9');
            await cmd('Runtime.evaluate',{expression:'document.fonts.ready',awaitPromise:true});
            assert.ok(await evaluate(`[...document.fonts].some(f=>f.family==='TilLogo' && f.status==='loaded')`));
            await noteFocus(); await key('Backspace','Backspace',8); await key('Backspace','Backspace',8);
            assert.equal(await saved(),'T\u00e9');
            await evaluate(`document.getElementById('field-quantity').focus()`);
            await key('Backspace','Backspace',8); await insert('3');
            assert.equal(await evaluate(`document.querySelector('output').getAttribute('for')`),'field-price field-quantity field-shipping-0 field-shipping-1');
            await evaluate(`document.getElementById('field-${saleOrder[1]}').focus()`); await key('Tab','Tab',9);
            const checked=()=>evaluate(`Array.from(document.querySelectorAll('input[name="shipping"]:checked'),r=>r.labels[0].textContent).join('/')`);
            assert.equal(await focused(),'field-shipping-0'); assert.equal(await checked(),'Pickup');
            await key('ArrowRight','ArrowRight',39); assert.equal(await checked(),'Delivery'); await read();
            await receipt('10.00',2);
            await evaluate(`document.getElementById('field-quantity').focus()`); await key('Enter','Enter',13);
            await receipt('10.50',3); assert.equal(await saved(),'');
            await evaluate(`document.querySelector('input[name="shipping"]:checked').focus()`);
            await key('ArrowLeft','ArrowLeft',37); assert.equal(await checked(),'Pickup'); await read();
            for (const [name,text] of Object.entries(sample)) assert.equal(await evaluate(`document.getElementById('field-${name}').value`),text);
            await evaluate(`document.getElementById('field-quantity').focus()`);
            await key('Backspace','Backspace',8); await read();
            await insert('4'); await read(); await evaluate(`document.getElementById('field-price').focus()`);
            for (let i=0;i<4;i++) await key('Backspace','Backspace',8);
            await read(); await key('Enter','Enter',13); await receipt('10.50',3); await insert('0'); await read();
            await key('Backspace','Backspace',8); await insert('2.50');
            await evaluate(`document.getElementById('field-quantity').focus()`);
            await key('Backspace','Backspace',8); await insert('13');
            assert.equal(await fieldError(),raised ? '' : 'Quantity exceeds the limit');
            assert.equal(await evaluate('r0.value'),raised ? '32.50' : '');
            await key('Enter','Enter',13); await receipt(raised ? '32.50' : '10.50',raised ? 4 : 3);
            await evaluate(`document.querySelector('input[name="shipping"]:checked').focus()`);
            await key('ArrowRight','ArrowRight',39);
            assert.equal(await checked(),'Delivery'); assert.equal(await fieldError(),'');
            assert.equal(await evaluate('document.getElementById("field-quantity").value'),'13');
            assert.equal(await evaluate('r0.value'),'35.50');
            await receipt(raised ? '32.50' : '10.50',raised ? 4 : 3);
            await apply(); await receipt('35.50',raised ? 5 : 4);
            await evaluate(`document.querySelector('input[name="shipping"]:checked').focus()`);
            await key('ArrowLeft','ArrowLeft',37); assert.equal(await checked(),'Pickup');
            assert.equal(await fieldError(),raised ? '' : 'Quantity exceeds the limit');
            assert.equal(await evaluate('r0.value'),raised ? '32.50' : '');
            await receipt('35.50',raised ? 5 : 4);
            return {labels,readings};
        }
        for (const text of ['0','-40','7','-7','2.5','-2.5','7.0']) {
            await cmd('Input.insertText',{text}); readings.push(await evaluate(`Array.from(document.querySelectorAll('output'), o=>o.value).join('/')`));
            for (const ch of text) await key('Backspace','Backspace',8);
            assert.ok(await evaluate(`Array.from(document.querySelectorAll('output')).every(o=>o.value==='')`));
        }
        return {labels,readings};
    });
}

async function main() {
    const dir=fs.mkdtempSync('tmp/gui-temperature-');
    try {
        fs.mkdirSync(`${dir}/imports`);
        const formula=`${dir}/imports/temperature.til`, desktop=`${dir}/desktop.til`;
        const original=fs.readFileSync('test/imports/temperature.til','utf8');
        fs.writeFileSync(desktop,fs.readFileSync('test/gui_temperature.til','utf8')
            .replaceAll('link_c("templeos/', 'link_c("../../test/templeos/'));
        const changed=original.replace('c * 9 / 5 + 32','(c + 10) * 2'); assert.notEqual(changed,original);
        const relabeled=original.replace('"Celsius"','"Temperature (\u00b0C)"')
            .replace(/(    form\.integer\([^\n]+)\n(    form\.decimal\("Decimal half"[^\n]+)/,'$2\n$1')
            .replace(/(    form\.input\("quantity"[^\n]+)\n(    form\.input\("price"[^\n]+)/,'$2\n$1');
        const labels=['Celsius','Fahrenheit','Integer half','Decimal half'];
        const raised=original.replace('return n <= 12','return n <= 20'); assert.notEqual(raised,original);
        for (const [source, expected, expectedLabels] of [
            [original,['32/0/0','-40/-20/-20','44.6/3/3.5','19.4/-3/-3.5','36.5//1.25','27.5//-1.25','44.6/3/3.5'],labels],
            [raised,['32/0/0','-40/-20/-20','44.6/3/3.5','19.4/-3/-3.5','36.5//1.25','27.5//-1.25','44.6/3/3.5'],labels],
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
                assert.match(log,/^field error:quantity:Enter a whole number$/m);
                const totals=[...log.matchAll(/^total:(.*)$/gm)].map(m=>m[1]);
                assert.deepEqual(totals,['','7.50','10.50','7.50','','10.00','','0.00']);
                const relaxed=source===raised;
                assert.equal(log.includes('field error:quantity:Quantity exceeds the limit'),!relaxed);
                assert.equal(log.match(/^limit total:(.*)$/m)[1],relaxed ? '32.50' : '');
                assert.equal(log.match(/^limit receipt:(.*)$/m)[1],relaxed ? '32.50/4' : '10.50/3');
                assert.equal(log.match(/^pickup again:(.*)$/m)[1],relaxed ? '32.50' : '');
                const order=source===relabeled ? ['price','quantity'] : ['quantity','price'];
                const saleLabels=[...order.map(name=>({quantity:'Quantity',price:'Unit price'})[name]),'Fulfillment','Pickup','Delivery'];
                assert.deepEqual([...log.matchAll(/^sale label:(.*)$/gm)].map(m=>m[1]),saleLabels);
                fs.writeFileSync(`${dir}/temperature.html`,page(formula,'price_form'));
                assert.deepEqual(await browserReadings(`${dir}/temperature.html`,`${dir}/profile`,order,relaxed),
                    {labels:[...saleLabels,'Total','Order note','Last applied'],readings:totals});
                console.log('Desktop and Chromium totals:', JSON.stringify(totals));
            }
        }
    } finally { fs.rmSync(dir,{recursive:true,force:true}); }
}
module.exports = {formDefinition, markup, page, browserReadings, withBrowser};
if (require.main === module) main().catch(err=>{console.error(err);process.exitCode=1;});
