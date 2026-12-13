// Optional #507 comparison. From the checkout root with bin/til:
//   node test/gui_price_wasm.js          (vendored emsdk)
//   node test/gui_price_wasm.js SYSROOT  (system clang + wasm-ld, wasi-libc)
'use strict';
const assert = require('node:assert/strict');
const {execFileSync} = require('node:child_process');
const fs = require('node:fs');
const path = require('node:path');
const {gzipSync} = require('node:zlib');
const {formDefinition,markup,page,browserReadings} = require('./gui_temperature');

// Specialize the fixture's named bindings into scalar calls in Til. No
// JS borrows linear-memory byte ranges; Til owns the draft and receipt.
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
priv mut draft := ""
note_prepare := func(size: USize) {
    draft = Str.with_capacity(size)
    if size > 0 { draft.count = size; memset(ptr_add(draft.c_str, size), 0, 1) }
}
note_buffer := func() returns ref I8 { return draft.c_str }
receipt_text := func() returns ref I8 { return wasm_receipt.note.c_str }
receipt_size := func() returns USize { return wasm_receipt.note.len() }
form_event := func(${params.join(', ')}, bad: I32, submit: I32) returns I32 {
    ${checks.join('\n    ')}
    live = ${out.calc}(${args.join(', ')})
    if submit != 0 { ${submit.handler}(wasm_receipt, live, draft) }
    return 0
}
live_amount := func() returns F64 { return live }
receipt_amount := func() returns F64 { return wasm_receipt.amount }
receipt_count := func() returns I32 { return wasm_receipt.count }
`};
}

// This same host runs the checked-cast test in Node and the embedded
// reactor in Chromium. Only stdout/stderr are open; neither is seekable.
async function loadReactor(bytes, write=(fd,text)=>console[fd===2?'error':'log'](text)) {
    let memory;
    const streams=new Set([1,2]);
    const wasi={
        fd_close(fd) { return streams.delete(fd) ? 0 : 8; }, // BADF
        fd_seek(fd) { return streams.has(fd) ? 70 : 8; }, // SPIPE
        fd_fdstat_get(fd,out) {
            if (!streams.has(fd)) return 8;
            new Uint8Array(memory.buffer,out,24).fill(0);
            const v=new DataView(memory.buffer);
            v.setUint8(out,2); v.setBigUint64(out+8,64n,true); // character device; FD_WRITE
            return 0;
        },
        fd_write(fd,iovs,n,written) {
            if (!streams.has(fd)) return 8;
            const v=new DataView(memory.buffer), decode=new TextDecoder(); let size=0,text='';
            for (let i=0;i<n;i++) {
                const ptr=v.getUint32(iovs+i*8,true), len=v.getUint32(iovs+i*8+4,true);
                text+=decode.decode(new Uint8Array(memory.buffer,ptr,len),{stream:true}); size+=len;
            }
            write(fd,text+decode.decode()); v.setUint32(written,size,true); return 0;
        },
        proc_exit(status) { throw Object.assign(new Error(`Til exit ${status}`),{status}); }
    };
    const {instance}=await WebAssembly.instantiate(bytes,{wasi_snapshot_preview1:wasi});
    memory=instance.exports.memory; instance.exports._initialize(); return instance.exports;
}

async function clangRuntime(cwd,sysroot,names,castLocation) {
    const lib=path.join(sysroot,'lib/wasm32-wasi');
    execFileSync('clang',['--target=wasm32-wasi','--sysroot='+sysroot,'-Oz','-flto',
        '-I'+path.resolve('src/self/codegen'),'-c','price.c','-o','price.o'],{cwd});
    function link(exports) {
        execFileSync('wasm-ld',['--no-entry','--strip-all','--export=_initialize',...exports.map(s=>'--export='+s),
            path.join(lib,'crt1-reactor.o'),'price.o',path.join(lib,'libc.a'),'-o','price.wasm'],{cwd});
        return fs.readFileSync(path.join(cwd,'price.wasm'));
    }
    // Export only the deliberately invoked cast for the failure check; the
    // linker drops it from the separately linked, measured form module.
    let diagnostic='';
    const cast=await loadReactor(link(['til_price__probe_cast']),(fd,text)=>{assert.equal(fd,1);diagnostic+=text;});
    assert.equal(cast.til_price__probe_cast(7.5),7);
    assert.throws(()=>cast.til_price__probe_cast(2147483648),{status:1});
    assert.equal(diagnostic.trimEnd(),`${castLocation}: panic: invalid numeric cast`);
    console.log(`Checked cast: ${diagnostic.trimEnd()} (exit 1)`);
    const bytes=link(names);
    return `${loadReactor.toString()}\nasync function createPrice() {
        const e=await loadReactor(Uint8Array.from(atob('${bytes.toString('base64')}'),c=>c.charCodeAt(0)));
        return {get HEAPU8(){return new Uint8Array(e.memory.buffer)},${names.map(n=>`_${n}:e.${n}`).join(',')}};
    }`;
}

function emccRuntime(cwd,names,stem='price',factory='createPrice') {
    const emcc=path.resolve('vendor/emscripten/upstream/emscripten/emcc');
    const ext=path.resolve('src/self/codegen');
    execFileSync(emcc,['-Oz','-flto','-DTIL_LIBRARY_BUILD','-include',stem+'_forward.h','-I'+ext,
        '-c',path.join(ext,'ext.c'),'-o','ext.o'],{cwd});
    execFileSync(emcc,['-Oz','-flto','--no-entry','-I'+ext,stem+'.c','ext.o','-sEXPORTED_RUNTIME_METHODS=HEAPU8',
        '-sEXPORTED_FUNCTIONS='+JSON.stringify(names.map(n=>'_'+n)),'-sMODULARIZE','-sEXPORT_NAME='+factory,
        '-sENVIRONMENT=web','-sSINGLE_FILE','-sSINGLE_FILE_BINARY_ENCODE=0','-o',stem+'.js'],{cwd});
    return fs.readFileSync(path.join(cwd,stem+'.js'),'utf8');
}

async function wasmPage(dir,source,sysroot) {
    const form=formDefinition(source,'price_form'), {rules,code}=adapter(form);
    const cwd=path.resolve(dir);
    const til=fs.readFileSync(source,'utf8')+code;
    const cast='probe_cast := func(n: F64) returns I32 { return n.cast(I32) }';
    fs.writeFileSync(path.join(cwd,'price.til'),til+cast+'\n');
    execFileSync(path.resolve('bin/til'),['translate','--target=wasm32','-c','price.c','price.til'],{cwd,encoding:'utf8'});
    const names=['form_event','live_amount','receipt_amount','receipt_count','note_prepare','note_buffer','receipt_text','receipt_size'].map(s=>'til_price__'+s);
    const runtime=sysroot ? await clangRuntime(cwd,sysroot,names,
        `price.til:${til.split('\n').length}:${cast.indexOf('.cast')+2}`) : emccRuntime(cwd,names);

    const json=data=>JSON.stringify(data).replaceAll('<','\\u003c');
    return markup(form).replace('<form>','<form inert>')+`\n<script>${runtime.replace(/<\/script/gi,'<\\/script')}</script>
<script>
createPrice().then(wasm => {
    const form=document.querySelector('form'), output=document.getElementById('r0'), receipt=document.getElementById('receipt');
    const names=${json(form.inputs.map(f=>f.name))}, rules=${json(rules.map(r=>({name:r.field,message:r.message})))};
    const encoder=new TextEncoder(), decoder=new TextDecoder('utf-8',{fatal:true});
    function render(submit) {
        let bad=0;
        const numbers=names.map((name,i)=>{
            const field=form.elements.namedItem(name);
            if(field instanceof RadioNodeList) return Number(field.value);
            if(field.validity.badInput) bad |= 1 << i;
            return field.valueAsNumber;
        });
        const note=encoder.encode(document.getElementById('note').value);
        wasm._til_price__note_prepare(note.length);
        const dest=wasm._til_price__note_buffer()>>>0;
        wasm.HEAPU8.set(note,dest);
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
        const ptr=wasm._til_price__receipt_text()>>>0, len=wasm._til_price__receipt_size();
        document.getElementById('saved-note').textContent=decoder.decode(wasm.HEAPU8.subarray(ptr,ptr+len));
    }
    form.addEventListener('input',()=>render(0));
    form.addEventListener('submit',event=>{event.preventDefault();render(1)});
    render(0); form.inert=false;
});</script>`;
}

async function main() {
    assert.ok(process.argv.length<=3,'usage: node test/gui_price_wasm.js [wasi-libc-sysroot]');
    const sysroot=process.argv.length===3 ? fs.realpathSync(process.argv[2]) : null;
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
        const wasm=await run(await wasmPage(dir,source,sysroot),sysroot?'clang':'emcc');
        assert.deepEqual(wasm,js);
        assert.deepEqual(wasm.readings,['','7.50','10.50','7.50','','10.00','','0.00']);
        console.log('JS and WASM price forms passed');
    } finally { fs.rmSync(dir,{recursive:true,force:true}); }
}
module.exports={emccRuntime};
if (require.main===module) main().catch(err=>{console.error(err);process.exitCode=1;});
