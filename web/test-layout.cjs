// SPDX-License-Identifier: MIT
// Exercise the real native-backed HTML state machine at desktop and phone sizes.
const {chromium}=require('playwright'),http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{const file=path.resolve(root,'.'+req.url.split('?')[0]);if(!file.startsWith(root+path.sep))return res.writeHead(403).end();fs.readFile(file,(e,data)=>{if(e)return res.writeHead(404).end();res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':'text/html');res.end(data);});});
(async()=>{await new Promise(r=>server.listen(0,'127.0.0.1',r));const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
try{
 for(const viewport of [{width:1360,height:960},{width:390,height:844},{width:844,height:390}]){
  const page=await browser.newPage({viewport,hasTouch:viewport.width<900}),errors=[];page.on('pageerror',e=>errors.push(e.message));
  await page.addInitScript(()=>{window.audioPeak=0;const Node=AudioWorkletNode;window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;const meter=args[0].createAnalyser();this.connect(meter);const samples=new Float32Array(meter.fftSize);setInterval(()=>{meter.getFloatTimeDomainData(samples);for(const value of samples)window.audioPeak=Math.max(window.audioPeak,Math.abs(value));},10);}};});
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html?view=html`);await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status')?.textContent==='Ready',null,{timeout:60000});
  await page.locator('.pulso-product').waitFor();
  const pickup=await page.evaluate(async()=>{const info=await testNode.getParameterInfo();const entry=Object.entries(info).find(([,p])=>p.label==='Pickup 1 Elevation');return entry&&{initial:entry[1].defaultValue,value:(await testNode.getParameterValues(false,entry[0]))[entry[0]].value};});
  assert.deepEqual(pickup,{initial:65,value:65},'Fresh primary pair pickup starts above the heads in metadata and audio');
  for(const id of [9,10,11,13])assert.equal(await page.locator(`.controls-panel .knob[data-base="${id}"]`).count(),0,'Retired fields are not ordinary controls');
  const state=()=>page.evaluate(()=>testNode.getState());
  const showCamera=async()=>{const controls=page.locator('details.camera-settings');if(!await controls.evaluate(e=>e.open))await controls.locator('summary').click();};
  const slots=page.locator('.slot-strip .slot-card[data-slot]');assert.equal(await slots.count(),2);
  assert.equal(await page.locator('.add-drum').isVisible(),false);assert.equal(await page.locator('.remove-drum').isVisible(),false);
  for(const [index,name]of ['Hembra','Macho'].entries()){
   assert((await slots.nth(index).getAttribute('aria-label')).includes(name),'Slot cards expose the native part name');
   await slots.nth(index).click();assert.equal(await slots.nth(index).getAttribute('aria-pressed'),'true');
  }
  await slots.first().click();
  for(const [preset,code]of [['0','MINI'],['5','SALSA'],['3','LRG']]){
   await page.locator('.drum-preset').selectOption(preset);
   await page.waitForFunction(code=>[...document.querySelectorAll('.slot-strip .slot-card[data-slot]')].every(b=>b.textContent.includes(code)),code);
  }
  const before=await state();
  for(const command of ['vibration','hands']){
   const toggle=page.locator(`.stage-panel [data-command="${command}"]`),enabled=await toggle.getAttribute('aria-pressed');
   assert(['true','false'].includes(enabled),'Scene toggle reflects native state');
   await toggle.click();await page.waitForFunction(({command,enabled})=>document.querySelector(`.stage-panel [data-command="${command}"]`).getAttribute('aria-pressed')!==enabled,{command,enabled});
   await toggle.click();await page.waitForFunction(({command,enabled})=>document.querySelector(`.stage-panel [data-command="${command}"]`).getAttribute('aria-pressed')===enabled,{command,enabled});
  }
  assert.deepEqual(await state(),before,'Scene visibility toggles do not change audio parameters');
  const aim=page.locator('.aim-panel');
  assert.deepEqual(await aim.locator('[data-surface]').allTextContents(),['S1','S2','S3']);
  await aim.getByRole('button',{name:'Surface 2: Rim',exact:true}).click();
  const rimOutline=await aim.locator('.surface-outline').getAttribute('d');assert.equal((rimOutline.match(/A/g)||[]).length,4);
  await aim.getByRole('button',{name:'Rectangle variation',exact:true}).click();
  await aim.getByRole('button',{name:'Show actual hitting surface',exact:true}).click();
  assert(!(await aim.locator('.surface-outline').getAttribute('d')).includes('A'));
  assert.equal(await aim.getByRole('button',{name:'Rectangle variation',exact:true}).getAttribute('aria-pressed'),'true');
  await aim.getByRole('button',{name:'Show actual hitting surface',exact:true}).click();assert.equal(await aim.locator('.surface-outline').getAttribute('d'),rimOutline);
  await aim.getByRole('button',{name:'Surface 1: Head',exact:true}).click();
  assert.deepEqual(await state(),before,'Main map presentation and variation stay local');
  await page.locator('.piano [data-midi="36"]').click({modifiers:['Control']});
  const dialog=page.getByRole('dialog',{name:'Execution profile'});await dialog.waitFor({state:'visible'});
  const outline=dialog.locator('.surface-outline'),shape=dialog.getByRole('button',{name:'Show actual hitting surface',exact:true});
  assert.deepEqual(await dialog.locator('.surface-selectors [data-surface]').allTextContents(),['S1','S2','S3']);
  const paths=[];
  for(const face of ['Surface 1: Head','Surface 2: Rim','Surface 3: Shell']){await dialog.getByRole('button',{name:face,exact:true}).click();paths.push(await outline.getAttribute('d'));}
  assert.equal(new Set(paths).size,3,'Head, annulus and unwrapped shell have distinct physical outlines');
  assert.equal((paths[0].match(/A/g)||[]).length,2);assert.equal((paths[1].match(/A/g)||[]).length,4);assert(!paths[2].includes('A'));
  await dialog.getByRole('button',{name:'Surface 2: Rim',exact:true}).click();
  const variationMode=await dialog.locator('[data-field="5"] .dial').getAttribute('aria-valuenow');
  await shape.click();assert.equal(await outline.getAttribute('d'),paths[2]);
  await shape.click();assert.equal(await outline.getAttribute('d'),paths[1]);
  assert.equal(await dialog.locator('[data-field="5"] .dial').getAttribute('aria-valuenow'),variationMode,'Surface outline is independent of variation shape');
  await dialog.getByRole('button',{name:'Surface 1: Head',exact:true}).click();
  for(const name of ['Strike position','Stick contact','Stick motion','Hand / closing','Release'])assert.equal(await dialog.locator('legend').filter({hasText:name}).count(),1);
  await dialog.getByLabel('Velocity source',{exact:true}).selectOption('1');
  const angle=dialog.locator('input[data-parameter="10"]');await angle.fill('42');await angle.press('Enter');
  const curve=dialog.locator('.envelope-line'),flatCurve=await curve.getAttribute('d');
  for(const [field,value]of [[19,'80'],[30,'250']]){const input=dialog.locator(`input[data-parameter="${field}"]`);await input.fill(value);await input.press('Enter');}
  const pressureCurve=await curve.getAttribute('d');assert(pressureCurve&&pressureCurve!==flatCurve&&!/NaN|Infinity/.test(pressureCurve),'The native hand envelope updates from physical settings');
  await dialog.getByRole('button',{name:'Audition draft',exact:true}).click();
  await dialog.locator('.surface-map').click({button:'right'});
  if(viewport.width===1360){
   await dialog.getByRole('button',{name:'Edit on 3D instrument',exact:true}).click();await dialog.waitFor({state:'hidden'});
   await page.getByRole('button',{name:'Reset camera',exact:true}).click();
   const stage=page.locator('.stage-canvas');await stage.scrollIntoViewIfNeeded();await page.waitForTimeout(150);
   await page.evaluate(()=>testNode.scheduleEvents({type:'wam-midi',data:{bytes:[0xb0,120,0]}}));
   await page.waitForTimeout(150);await page.evaluate(()=>window.audioPeak=0);
   const box=await stage.boundingBox();let heard=false;
   for(const y of [.45,.6,.75]){for(const x of [.2,.35,.5]){
    await page.mouse.click(box.x+box.width*x,box.y+box.height*y);await page.waitForTimeout(100);
    heard=await page.evaluate(()=>window.audioPeak>1e-6);if(heard)break;
   }if(heard)break;}
   if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,'chispa-scene-1360.png'),fullPage:true});}
   assert(heard,'Clicking the visible assigned timbale plays the edited draft under the responsive canvas crop');
   assert.deepEqual(await state(),before,'Clicking the native-backed execution scene plays without saving');
   await page.getByRole('button',{name:'Return to profile editor',exact:true}).click();await dialog.waitFor({state:'visible'});
   assert.equal(await angle.inputValue(),'42','Scene placement preserves the edited physical strike');
  }
  if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,`chispa-profile-${viewport.width}.png`),fullPage:true});}
  assert.deepEqual(await state(),before,'Draft edits and audition do not change host state');
  await dialog.getByRole('button',{name:'Cancel',exact:true}).click();await dialog.waitFor({state:'hidden'});
  await page.locator('.piano [data-midi="36"]').click({modifiers:['Control']});await dialog.waitFor({state:'visible'});
  assert.equal(await dialog.locator('input[data-parameter="10"]').inputValue(),'0');
  await dialog.getByRole('button',{name:'Copy for key',exact:true}).click();await dialog.getByLabel('New profile name').fill('Test physical');
  await dialog.getByRole('button',{name:'Surface 3: Shell',exact:true}).click();
  await dialog.getByRole('button',{name:'Create profile',exact:true}).click();await dialog.waitFor({state:'hidden'});
  const saved=await state();assert.notDeepEqual(saved,before);
  await page.locator('.piano [data-midi="36"]').click({modifiers:['Control']});await dialog.waitFor({state:'visible'});assert.equal(await dialog.getByRole('button',{name:'Surface 3: Shell',exact:true}).getAttribute('aria-pressed'),'true');
  await dialog.getByRole('button',{name:'Edit on 3D instrument',exact:true}).click();await dialog.waitFor({state:'hidden'});
  const camera=()=>page.evaluate(()=>{const s=JSON.parse(localStorage.getItem('chispa-camera-v1'));return s.portrait||s.landscape;});
  const oldCamera=await camera();
  await showCamera();
  await page.getByRole('button',{name:'Zoom in',exact:true}).click();await page.getByRole('button',{name:'Orbit right',exact:true}).click();
  await page.waitForFunction(before=>{const s=JSON.parse(localStorage.getItem('chispa-camera-v1')),c=s.portrait||s.landscape;return c.zoom!==before.zoom&&c.yaw!==before.yaw;},oldCamera);
  await page.getByRole('button',{name:'Return to profile editor',exact:true}).click();await dialog.waitFor({state:'visible'});
  assert.equal(await dialog.getByRole('button',{name:'Surface 3: Shell',exact:true}).getAttribute('aria-pressed'),'true');
  await dialog.getByRole('button',{name:'Cancel',exact:true}).click();
  if(viewport.width<900){
   const key=page.locator('.piano [data-midi="36"]');await key.scrollIntoViewIfNeeded();const box=await key.boundingBox();
   const session=await page.context().newCDPSession(page),touchPoints=[{x:box.x+box.width/2,y:box.y+box.height/2}];
   await session.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints});await page.waitForTimeout(650);await session.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});await session.detach();
   await dialog.waitFor({state:'visible'});await dialog.getByRole('button',{name:'Cancel',exact:true}).click();
  }
  for(const category of ['Studio','Microphones','FX','Room','Compare','Inspect','Library','MIDI']){await page.locator('.instrument-tabs').getByRole('button',{name:category,exact:true}).click();await page.waitForTimeout(50);assert.equal(await page.locator('.controls-heading h2').textContent(),category);}
  await page.locator('.instrument-tabs').getByRole('button',{name:'Inspect',exact:true}).click();
  const spectrumToggle=page.getByRole('button',{name:'Spectrum',exact:true});
  const analyzed=await spectrumToggle.getAttribute('aria-pressed');if(analyzed!=='true')await spectrumToggle.click();
  await page.evaluate(()=>{testNode.scheduleEvents({type:'wam-midi',data:{bytes:[0xb0,120,0]}});testNode.scheduleEvents({type:'wam-midi',time:testNode.context.currentTime+.05,data:{bytes:[0x90,37,120]}});});
  await page.waitForFunction(()=>Number(document.querySelector('.studio-spectrum')?.dataset.level)>.01);
  assert(await page.locator('.spectrum-bars rect').evaluateAll(bars=>bars.some(b=>Number(b.getAttribute('height'))>1)&&bars.every(b=>Number.isFinite(Number(b.getAttribute('height'))))),'Spectrum uses live native meter values');
  if(analyzed!=='true')await spectrumToggle.click();
  await page.locator('.instrument-tabs').getByRole('button',{name:'All',exact:true}).click();
  const search=page.getByRole('searchbox',{name:'Find a parameter'});await search.fill('Body');assert(await page.locator('.controls-panel .knob').count()>0);
  await search.fill('Open position');assert.equal(await page.locator('.controls-panel .knob').count(),0);await search.press('Escape');
  await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');await page.selectOption('#view','html');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');assert.deepEqual(await state(),saved);
  if(viewport.width===1360){
   await page.getByRole('button',{name:'Reset camera',exact:true}).click();
   // Camera storage is debounced. Wait for this reset, then both subsequent
   // commands; a previous positive-yaw snapshot can also satisfy the old gate.
   await page.waitForFunction(()=>{const c=JSON.parse(localStorage.getItem('chispa-camera-v1'))?.landscape;return c&&!c.focus&&Math.abs(c.yaw+.09)<1e-6&&Math.abs(c.pitch-.53)<1e-6&&Number.isFinite(c.x)&&Number.isFinite(c.y);});
   const resetCamera=await camera(); // Native reset fits the kit and can use nonzero pan.
   await showCamera();
   await page.getByRole('button',{name:'Orbit right',exact:true}).click();await page.getByRole('button',{name:'Zoom in',exact:true}).click();
   await page.waitForFunction(before=>{const c=JSON.parse(localStorage.getItem('chispa-camera-v1'))?.landscape;return c&&!c.focus&&c.zoom>before.zoom&&c.yaw>before.yaw;},resetCamera);
   const landscape=await camera();await page.setViewportSize({width:390,height:844});
   await page.waitForFunction(before=>{const c=JSON.parse(localStorage.getItem('chispa-camera-v1'))?.portrait;return c?.focus&&c.zoom>before.zoom&&c.x!==before.x;},landscape);
   const portrait=await camera();assert(Math.abs(portrait.zoom-1.45)<1e-6&&portrait.x===130,'Portrait applies the native focus zoom and pan');
   await page.setViewportSize(viewport);
   await page.waitForFunction(before=>{const s=JSON.parse(localStorage.getItem('chispa-camera-v1'));return s&&!s.portrait&&JSON.stringify(s.landscape)===JSON.stringify(before);},landscape);
   assert.deepEqual(await camera(),landscape,'Returning to landscape restores the exact prior camera');
  }
  assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));assert.deepEqual(errors,[]);
  if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,`chispa-${viewport.width}.png`),fullPage:true});}
  await page.close();
 }
 console.log('Chispa desktop/mobile profiles, isolation, save/recall, hidden fields and native-backed panels passed');
}finally{await browser.close();server.close();}})().catch(e=>{console.error(e);process.exitCode=1;server.close();});
