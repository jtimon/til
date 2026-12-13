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
    const names=['prepare','bytes','size_bytes','begin_open','pick_name','picked','cancelled','failed','edit',
        'read_name','read_content','read_status','is_dirty','delivery_count'].map(s=>'til_openfile__'+s);
    const runtime=emccRuntime(cwd,names,'openfile','createEditor');
    return `<!doctype html><meta charset="utf-8"><title>Open file</title><main inert>
<button id="open" type="button">Open file</button>
<a id="save" href="#" download>Save a copy</a>
<output id="name"></output><textarea id="documentText"></textarea><output id="status"></output></main>
<script>${runtime.replace(/<\/script/gi,'<\\/script')}</script>
<script>createEditor().then(wasm=>{
const openButton=document.getElementById('open'), text=document.getElementById('documentText');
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
    document.getElementById('status').dataset.deliveries=wasm._til_openfile__delivery_count();
    const contents=get(wasm._til_openfile__read_content);
    if(text.value!==contents) text.value=contents;
    text.dataset.dirty=String(!!wasm._til_openfile__is_dirty());
}
text.addEventListener('input',()=>{ put(encoder.encode(text.value)); wasm._til_openfile__edit(); render(); });
const save=document.getElementById('save');
let downloadUrl;
save.addEventListener('click',()=>{
    save.download=get(wasm._til_openfile__read_name) || 'document.txt';
    wasm._til_openfile__read_content();
    const ptr=wasm._til_openfile__bytes()>>>0, len=wasm._til_openfile__size_bytes();
    const copy=new Blob([wasm.HEAPU8.subarray(ptr,ptr+len)],{type:'text/plain;charset=utf-8'});
    if (downloadUrl) URL.revokeObjectURL(downloadUrl);
    downloadUrl=URL.createObjectURL(copy); save.href=downloadUrl;
});
window.addEventListener('pagehide',()=>{ if (downloadUrl) URL.revokeObjectURL(downloadUrl); });
async function selectFile() {
    // Each activation owns its input, so it cannot receive a previous
    // request's events. Resolve the choice once before reading its bytes.
    const picker=document.createElement('input'); picker.type='file'; picker.hidden=true;
    document.body.append(picker);
    try {
        const file=await new Promise(resolve=>{
            picker.oncancel=()=>resolve(null);
            picker.onchange=()=>resolve(picker.files[0] ?? null);
            picker.click();
        });
        return file && {name:file.name,bytes:new Uint8Array(await file.arrayBuffer())};
    } finally { picker.remove(); }
}
openButton.addEventListener('click',async()=>{
    openButton.disabled=true;
    wasm._til_openfile__begin_open();
    try {
        let file;
        try { file=await selectFile(); }
        catch(error) { put(encoder.encode(error.name)); wasm._til_openfile__failed(); return; }
        if (!file) { wasm._til_openfile__cancelled(); return; }
        put(encoder.encode(file.name)); wasm._til_openfile__pick_name();
        put(file.bytes); wasm._til_openfile__picked();
    } finally { render(); openButton.disabled=false; }
});
render(); document.querySelector('main').inert=false;
});</script>`;
}

async function main() {
    const dir=fs.mkdtempSync('tmp/gui-open-');
    try {
        const html=path.join(dir,'open.html'), file=path.resolve(dir,'note.txt'), note='T\u00e9';
        fs.writeFileSync(html,page(dir)); fs.writeFileSync(file,note);
        const downloads=path.resolve(dir,'downloads'); fs.mkdirSync(downloads);
        await withBrowser(html,path.join(dir,'profile'),async({cmd,evaluate})=>{
            await cmd('Page.enable');
            await cmd('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:downloads});
            async function click(id) {
                const pos=JSON.parse(await evaluate(`JSON.stringify((()=>{const r=document.getElementById('${id}').getBoundingClientRect();return {x:r.x+r.width/2,y:r.y+r.height/2}})())`));
                for (const type of ['mousePressed','mouseReleased']) await cmd('Input.dispatchMouseEvent',{type,button:'left',clickCount:1,...pos});
            }
            async function clickPicker(cancel) {
                await cmd('Page.setInterceptFileChooserDialog',{enabled:true,cancel});
                await click('open');
            }
            async function select(path) {
                await clickPicker(false);
                const {root}=await cmd('DOM.getDocument');
                const {nodeId}=await cmd('DOM.querySelector',{nodeId:root.nodeId,selector:'input[type=file]'});
                assert.ok(nodeId, 'no picker: '+await evaluate(`document.querySelector('main').outerHTML`));
                await cmd('DOM.setFileInputFiles',{nodeId,files:[path]});
            }
            async function outcome(count, expected, contents, dirty=true, name='note.txt') {
                const deadline=Date.now()+3000;
                while (true) {
                    const state=JSON.parse(await evaluate(`JSON.stringify([document.getElementById('status').value,document.getElementById('name').value,documentText.value,documentText.dataset.dirty,Number(document.getElementById('status').dataset.deliveries)])`));
                    if (expected.test(state[0])) { assert.deepEqual(state.slice(1),[name,contents,String(dirty),count]); return; }
                    if (Date.now()>=deadline) assert.match(state[0],expected);
                    await new Promise(resolve=>setTimeout(resolve,20));
                }
            }
            await select(file); await outcome(1,/^Opened$/,note,false);
            await evaluate('documentText.focus();documentText.setSelectionRange(documentText.value.length,documentText.value.length)');
            await cmd('Input.insertText',{text:' unsaved'}); await outcome(1,/^Edited$/,note+' unsaved');
            await click('save');
            const copy=path.join(downloads,'note.txt'), deadline=Date.now()+5000;
            while (!fs.existsSync(copy) && Date.now()<deadline) await new Promise(resolve=>setTimeout(resolve,20));
            assert.deepEqual(fs.readFileSync(copy),Buffer.from(note+' unsaved','utf8'));
            assert.deepEqual(fs.readFileSync(file),Buffer.from(note,'utf8'));
            await outcome(1,/^Edited$/,note+' unsaved');
            await clickPicker(true); await outcome(2,/^Cancelled$/,note+' unsaved');
            await select(path.resolve(dir,'missing.txt')); await outcome(3,/^Read failed: /,note+' unsaved');
            fs.writeFileSync(file,Buffer.from([255])); await select(file);
            await outcome(4,/^Read failed: invalid UTF-8$/,note+' unsaved');
            // Hold one real File read until the next edit reaches Til.
            const slow=path.resolve(dir,'slow.txt'); fs.writeFileSync(slow,'replacement');
            await evaluate(`File.prototype.arrayBuffer=async function(){
                delete File.prototype.arrayBuffer;
                await new Promise(resolve=>window.resumeRead=resolve);
                return this.arrayBuffer();
            }`);
            await select(slow);
            assert.equal(await evaluate(`typeof window.resumeRead==='function' && document.getElementById('open').disabled`),true);
            await evaluate('documentText.focus();documentText.setSelectionRange(documentText.value.length,documentText.value.length)');
            await cmd('Input.insertText',{text:' later'});
            await outcome(4,/^Edited$/,note+' unsaved later');
            await evaluate('window.resumeRead()');
            await outcome(5,/^Open skipped: document edited$/,note+' unsaved later');
            await select(slow); await outcome(6,/^Opened$/,'replacement',false,'slow.txt');
        });
        console.log('Chromium Open, Save a copy, Cancel, read failure and editing during Open passed');
    } finally { fs.rmSync(dir,{recursive:true,force:true}); }
}
main().catch(err=>{console.error(err);process.exitCode=1;});
