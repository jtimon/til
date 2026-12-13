// Optional #507 browser picker probe: node test/gui_open_file.js
// Requires bin/til, the vendored emsdk and Chromium.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {withBrowser}=require('./gui_temperature');
const {execFileSync}=require('node:child_process');
const {emccRuntime}=require('./gui_price_wasm');

function page(dir) {
    const cwd=path.resolve(dir);
    fs.copyFileSync('examples/lib/editor_document.til',path.join(cwd,'editor_document.til'));
    fs.writeFileSync(path.join(cwd,'openfile.til'),fs.readFileSync('test/gui_open_document.til','utf8')
        .replace('import("../examples/lib/editor_document")','import("editor_document")'));
    execFileSync(path.resolve('bin/til'),['translate','--target=wasm32','-c','openfile.c','openfile.til'],{cwd,encoding:'utf8'});
    const names=['prepare','bytes','size_bytes','pick_name','picked','cancelled','failed','edit',
        'read_name','read_content','read_status','is_dirty'].map(s=>'til_openfile__'+s);
    const runtime=emccRuntime(cwd,names,'openfile','createEditor');
    return `<!doctype html><meta charset="utf-8"><title>Open file</title><main inert>
<label>Open file <input id="picker" type="file"></label>
<output id="name"></output><textarea id="documentText"></textarea><output id="status"></output></main>
<script>${runtime.replace(/<\/script/gi,'<\\/script')}</script>
<script>createEditor().then(wasm=>{
const picker=document.getElementById('picker'), text=document.getElementById('documentText');
const encoder=new TextEncoder(), decoder=new TextDecoder('utf-8',{fatal:true});
function put(bytes) {
    wasm._til_openfile__prepare(bytes.length);
    wasm.HEAPU8.set(bytes,wasm._til_openfile__bytes()>>>0);
}
function get(select) {
    select(); const ptr=wasm._til_openfile__bytes()>>>0, len=wasm._til_openfile__size_bytes();
    return decoder.decode(wasm.HEAPU8.subarray(ptr,ptr+len));
}
function render() {
    document.getElementById('name').value=get(wasm._til_openfile__read_name);
    document.getElementById('status').value=get(wasm._til_openfile__read_status);
    const contents=get(wasm._til_openfile__read_content);
    if(text.value!==contents) text.value=contents;
    text.dataset.dirty=String(!!wasm._til_openfile__is_dirty());
}
text.addEventListener('input',()=>{ put(encoder.encode(text.value)); wasm._til_openfile__edit(); render(); });
picker.addEventListener('click',()=>{ picker.value=''; });
function cancel() { wasm._til_openfile__cancelled(); render(); }
picker.addEventListener('cancel',cancel);
picker.addEventListener('change',async()=>{
    const file=picker.files[0];
    if (!file) { cancel(); return; }
    picker.disabled=true;
    let bytes;
    try {
        bytes=new Uint8Array(await file.arrayBuffer());
    } catch (error) { put(encoder.encode(error.name)); wasm._til_openfile__failed(); render(); return; }
    finally { picker.disabled=false; }
    put(encoder.encode(file.name)); wasm._til_openfile__pick_name();
    put(bytes); wasm._til_openfile__picked(); render();
});
render(); document.querySelector('main').inert=false;
});</script>`;
}

async function main() {
    const dir=fs.mkdtempSync('tmp/gui-open-');
    try {
        const html=path.join(dir,'open.html'), file=path.resolve(dir,'note.txt'), note='T\u00e9';
        fs.writeFileSync(html,page(dir)); fs.writeFileSync(file,note);
        await withBrowser(html,path.join(dir,'profile'),async({cmd,evaluate})=>{
            const {root}=await cmd('DOM.getDocument');
            const {nodeId}=await cmd('DOM.querySelector',{nodeId:root.nodeId,selector:'#picker'});
            async function clickPicker(cancel) {
                await cmd('Page.setInterceptFileChooserDialog',{enabled:true,cancel});
                const pos=JSON.parse(await evaluate(`JSON.stringify((()=>{const r=picker.getBoundingClientRect();return {x:r.x+12,y:r.y+10}})())`));
                for (const type of ['mousePressed','mouseReleased']) await cmd('Input.dispatchMouseEvent',{type,button:'left',clickCount:1,...pos});
            }
            async function outcome(expected, contents, dirty=true) {
                const deadline=Date.now()+3000;
                while (true) {
                    const state=JSON.parse(await evaluate(`JSON.stringify([document.getElementById('status').value,document.getElementById('name').value,documentText.value,documentText.dataset.dirty])`));
                    if (expected.test(state[0])) { assert.deepEqual(state.slice(1),['note.txt',contents,String(dirty)]); return; }
                    if (Date.now()>=deadline) assert.match(state[0],expected);
                    await new Promise(resolve=>setTimeout(resolve,20));
                }
            }
            await clickPicker(false); await cmd('DOM.setFileInputFiles',{nodeId,files:[file]});
            await outcome(/^Opened$/,note,false);
            await evaluate('documentText.focus();documentText.setSelectionRange(documentText.value.length,documentText.value.length)');
            await cmd('Input.insertText',{text:' unsaved'}); await outcome(/^Edited$/,note+' unsaved');
            await clickPicker(true); await outcome(/^Cancelled$/,note+' unsaved');
            await clickPicker(false);
            await cmd('DOM.setFileInputFiles',{nodeId,files:[path.resolve(dir,'missing.txt')]});
            await outcome(/^Read failed: /,note+' unsaved');
            fs.writeFileSync(file,Buffer.from([255])); await clickPicker(false);
            await cmd('DOM.setFileInputFiles',{nodeId,files:[file]});
            await outcome(/^Read failed: invalid UTF-8$/,note+' unsaved');
        });
        console.log('Chromium Open, Cancel and read failure passed');
    } finally { fs.rmSync(dir,{recursive:true,force:true}); }
}
main().catch(err=>{console.error(err);process.exitCode=1;});
