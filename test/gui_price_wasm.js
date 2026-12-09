// Optional #507 comparison. From the checkout root with bin/til and the
// vendored emsdk installed: node test/gui_price_wasm.js
'use strict';
const assert = require('node:assert/strict');
const {execFileSync} = require('node:child_process');
const fs = require('node:fs');
const path = require('node:path');
const {gzipSync} = require('node:zlib');
const {formDefinition,markup,page,browserReadings} = require('./gui_temperature');

// Specialize the fixture's named bindings into scalar calls in Til. No
// strings, callbacks, owned pointers or struct layouts cross the JS ABI.
// A negative result means incomplete, zero valid, positive the failed rule.
function adapter({inputs,outputs,submit}) {
    assert.equal(outputs.length,1); assert.ok(outputs[0].amount); assert.equal(submit.index,0);
    assert.ok(inputs.length<=31); // One browser badInput bit per field in the I32 ABI.
    const ref=name=>'v_'+name;
    const params=inputs.map(f=>`${ref(f.name)}: F64`);
    const rules=inputs.flatMap(f=>f.rules.map(r=>({...r,field:f.name})));
    const checks=rules.map((r,i)=>{
        const n=ref(r.field), args=r.names.map(ref);
        // NaN means empty. A browser reports a partial number (e.g. '-')
        // separately as badInput even though its valueAsNumber is also NaN.
        const absent=args.slice(1).map(a=>`${a} != ${a} || `).join('');
        return `if bad.band(${2 ** inputs.findIndex(f=>f.name===r.field)}) != 0 { return ${i+1} }
            if ${n} == ${n} { if ${absent}!${r.calc}(${args.join(', ')}) { return ${i+1} } }`;
    });
    const out=outputs[0]; const args=out.names.map((name,i)=>{
        const n=ref(name);
        checks.push(`if ${n} != ${n} { return -1 }`);
        if(out.params[i]==='F64') return n;
        assert.equal(out.params[i],'I32');
        checks.push(`if !whole_quantity(${n}) { return -1 }`);
        return `${n}.cast(I32)`;
    });
    return {rules,code:`
priv mut wasm_receipt := Applied()
priv mut live: F64 = 0
form_event := func(${params.join(', ')}, bad: I32, submit: I32) returns I32 {
    ${checks.join('\n    ')}
    live = ${out.calc}(${args.join(', ')})
    if submit != 0 { ${submit.handler}(wasm_receipt, live) }
    return 0
}
live_amount := func() returns F64 { return live }
receipt_amount := func() returns F64 { return wasm_receipt.amount }
receipt_count := func() returns I32 { return wasm_receipt.count }
`};
}

function wasmPage(dir,source) {
    const form=formDefinition(source,'price_form'), {rules,code}=adapter(form);
    const cwd=path.resolve(dir);
    fs.writeFileSync(path.join(cwd,'price.til'),fs.readFileSync(source,'utf8')+code);
    execFileSync(path.resolve('bin/til'),['translate','--target=wasm32','-c','price.c','price.til'],{cwd,encoding:'utf8'});
    const exports=['form_event','live_amount','receipt_amount','receipt_count'].map(s=>'_til_price__'+s);
    const emcc=path.resolve('vendor/emscripten/upstream/emscripten/emcc');
    execFileSync(emcc,['-Oz','-flto','--no-entry','-I'+path.resolve('src/self/codegen'),'price.c',
        '-sEXPORTED_FUNCTIONS='+JSON.stringify(exports),'-sMODULARIZE','-sEXPORT_NAME=createPrice',
        '-sENVIRONMENT=web','-sSINGLE_FILE','-sSINGLE_FILE_BINARY_ENCODE=0','-o','price.js'],{cwd});

    const json=data=>JSON.stringify(data).replaceAll('<','\\u003c');
    const runtime=fs.readFileSync(path.join(cwd,'price.js'),'utf8').replace(/<\/script/gi,'<\\/script');
    return markup(form).replace('<form>','<form inert>')+`\n<script>${runtime}</script>
<script>
createPrice().then(wasm => {
    const form=document.querySelector('form'), output=document.getElementById('r0'), receipt=document.getElementById('receipt');
    const names=${json(form.inputs.map(f=>f.name))}, rules=${json(rules.map(r=>({name:r.field,message:r.message})))};
    function render(submit) {
        let bad=0;
        const numbers=names.map((name,i)=>{
            const field=form.elements.namedItem(name);
            if(field instanceof RadioNodeList) return Number(field.value);
            if(field.validity.badInput) bad |= 1 << i;
            return field.valueAsNumber;
        });
        const status=wasm._til_price__form_event(...numbers,bad,submit);
        for(const name of new Set(rules.map(r=>r.name))) {
            const error=document.getElementById('error-'+name), field=form.elements.namedItem(name);
            const rule=status>0 ? rules[status-1] : null, message=rule && rule.name===name ? rule.message : '';
            error.textContent=message; error.hidden=!message;
            field.setAttribute('aria-invalid',String(!!message)); field.setCustomValidity(message);
        }
        output.value=status===0 ? wasm._til_price__live_amount().toFixed(2) : '';
        const count=wasm._til_price__receipt_count(); receipt.dataset.count=count;
        receipt.value=count ? wasm._til_price__receipt_amount().toFixed(2) : '';
    }
    form.addEventListener('input',()=>render(0));
    form.addEventListener('submit',event=>{event.preventDefault();render(1)});
    render(0); form.inert=false;
});</script>`;
}

async function main() {
    const dir=fs.mkdtempSync('tmp/gui-price-wasm-');
    try {
        const source='test/imports/temperature.til';
        const run=async(html,name)=>{
            const file=path.join(dir,`${name}.html`); fs.writeFileSync(file,html);
            const result=await browserReadings(file,path.join(dir,'profile'),['quantity','price']);
            console.log(`${name}: ${Buffer.byteLength(html)} bytes; ${gzipSync(html).length} gzip`);
            return result;
        };
        const js=await run(page(source,'price_form'),'js');
        const wasm=await run(wasmPage(dir,source),'wasm');
        assert.deepEqual(wasm,js);
        assert.deepEqual(wasm.readings,['','7.50','10.50','7.50','','10.00','','0.00']);
        console.log('JS and WASM price forms passed');
    } finally { fs.rmSync(dir,{recursive:true,force:true}); }
}
main().catch(err=>{console.error(err);process.exitCode=1;});
