// SPDX-License-Identifier: MIT
// Exercise the compiled editor adapter, including its real 3D picker.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const root=path.resolve(process.argv[2]);
const {default:create}=await import(pathToFileURL(path.join(root,'editor.js')));
let layout;const writes=[],states=[];
const editor=await create({wasmBinary:fs.readFileSync(path.join(root,'editor.wasm')),onLayout:x=>layout=x,onParameter:(...x)=>writes.push(x),onState:(...x)=>states.push(x),onPiano(){},onMidi(){}});
const act=(id,value=0,other=0)=>{editor._pulso_ui_action(id,value,other);editor._pulso_ui_layout(0);};
const previews=()=>states.filter(s=>s[0]==='executionPreview');
editor._pulso_ui_init(1120,800,48000);editor._pulso_ui_layout(1);
assert.deepEqual(layout.slots,[{name:'Hembra',code:'LRG'},{name:'Macho',code:'LRG'}]);
assert.equal(layout.slots.length,layout.count);
for(const [preset,code]of ['MINI','COMP','STD','LRG','DEEP','SALSA'].entries()){
 act(2,preset);assert.deepEqual(layout.slots,[{name:'Hembra',code},{name:'Macho',code}]);
 act(0,1);assert.equal(layout.slot,1);assert.equal(layout.slots[layout.slot].name,'Macho');
 act(0,0);assert.equal(layout.slots[layout.slot].name,'Hembra');
}
act(2,3);
for(const [action,field]of [[10,'vibration'],[11,'hands']]){
 const enabled=layout.camera[field];assert.equal(typeof enabled,'boolean');
 act(action);assert.equal(layout.camera[field],!enabled);
 act(action);assert.equal(layout.camera[field],enabled);
}
assert.deepEqual(layout.aim.surfaces.map(s=>s.shape),[1,2,0]);
assert.deepEqual(layout.aim.surfaces.map(s=>s.id),[1,2,3]);
act(20,36);
assert.deepEqual(layout.key.position.surfaces.map(s=>s.shape),[1,2,0]);
assert.deepEqual(layout.key.position.surfaces.map(s=>s.id),[0,1,2]);
const rim=layout.key.position.surfaces[1];
assert(Math.abs(rim.innerRadius-(1-.038)/(1+.048))<1e-6);
assert.equal(rim.angleOffset,Math.PI/2);
assert.equal(rim.radialDirection,-1);
const baseline=writes.length,stored=layout.key.values.slice();
act(24,10,42);act(24,2,0);act(24,3,0);act(31,1);editor._pulso_ui_frame();
const before=previews().length;let hit;
for(let y=166;y<390&&!hit;y+=12)for(let x=40;x<625&&!hit;x+=12){
 editor._pulso_ui_mouse(x,y,1,1,0);editor._pulso_ui_mouse(x,y,1,0,0);
 if(previews().length>before)hit=[x,y];
}
assert(hit,'Clicking the assigned 3D timbale auditions its edited draft');
editor._pulso_ui_layout(0);
let preview=previews().at(-1)[1].split(' ').map(Number);
assert.deepEqual(preview.slice(2),layout.key.values);assert.equal(preview[12],42);
assert.equal(writes.length,baseline);
let count=previews().length;
editor._pulso_ui_mouse(...hit,2,1,0);editor._pulso_ui_mouse(...hit,2,0,0);
assert.equal(previews().length,count+1);
count=previews().length;const camera={...layout.camera};
editor._pulso_ui_mouse(...hit,3,1,0);editor._pulso_ui_motion(hit[0]+32,hit[1]+12,0);editor._pulso_ui_mouse(hit[0]+32,hit[1]+12,3,0,0);editor._pulso_ui_layout(0);
assert.notEqual(layout.camera.yaw,camera.yaw);assert.equal(previews().length,count);
const zoom=layout.camera.zoom;editor._pulso_ui_scroll(...hit,0,1,0);editor._pulso_ui_layout(0);
assert.notEqual(layout.camera.zoom,zoom);assert.equal(previews().length,count);assert.equal(writes.length,baseline);
act(20,-1);act(20,36);assert.deepEqual(layout.key.values,stored);act(20,-1);
act(15,23,45);act(16,61);act(17,1);act(6,3);act(4,31,92);act(7);
assert.equal(layout.aim.spreadX,23);assert.equal(layout.aim.spreadY,45);assert.equal(layout.aim.rotation,61);assert.equal(layout.aim.variationShape,1);
preview=previews().at(-1)[1].split(' ').map(Number);
assert.deepEqual(preview.slice(2,9),[31,92,23,45,61,1,2]);assert.equal(writes.length,baseline);
act(0,1);assert.equal(layout.aim.spreadX,0);assert.equal(layout.aim.spreadY,0);
act(20,36);assert.deepEqual(layout.key.values,stored);
editor._pulso_ui_destroy();
console.log('Chispa slot labels/toggles, surface descriptors, 3D draft playback, camera navigation and transient map isolation passed');
