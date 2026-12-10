// Optional #507 browser picker probe: node test/gui_open_file.js
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {withBrowser}=require('./gui_temperature');

const page=`<!doctype html><meta charset="utf-8"><title>Open file</title>
<label>Open file <input id="picker" type="file"></label>
<output id="name"></output><textarea id="documentText" data-dirty="false"></textarea><output id="status"></output>
<script>
const picker=document.getElementById('picker'), text=document.getElementById('documentText');
const statusLine=document.getElementById('status');
text.addEventListener('input',()=>{ text.dataset.dirty='true'; statusLine.value='Edited'; });
picker.addEventListener('click',()=>{ picker.value=''; });
picker.addEventListener('cancel',()=>{ statusLine.value='Cancelled'; });
picker.addEventListener('change',async()=>{
    const file=picker.files[0];
    if (!file) { statusLine.value='Cancelled'; return; }
    picker.disabled=true;
    try {
        const contents=await file.text();
        document.getElementById('name').value=file.name;
        text.value=contents; text.dataset.dirty='false'; statusLine.value='Opened';
    } catch (error) { statusLine.value='Read failed: '+error.name; }
    finally { picker.disabled=false; }
});
</script>`;

async function main() {
    const dir=fs.mkdtempSync('tmp/gui-open-');
    try {
        const html=path.join(dir,'open.html'), file=path.resolve(dir,'note.txt'), note='T\u00e9';
        fs.writeFileSync(html,page); fs.writeFileSync(file,note);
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
        });
        console.log('Chromium Open, Cancel and read failure passed');
    } finally { fs.rmSync(dir,{recursive:true,force:true}); }
}
main().catch(err=>{console.error(err);process.exitCode=1;});
