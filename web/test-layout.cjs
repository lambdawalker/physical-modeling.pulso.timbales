// SPDX-License-Identifier: MIT
// Exercise the real native-backed HTML state machine at desktop and phone sizes.
const {chromium}=require('playwright'),http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{const file=path.resolve(root,'.'+req.url.split('?')[0]);if(!file.startsWith(root+path.sep))return res.writeHead(403).end();fs.readFile(file,(e,data)=>{if(e)return res.writeHead(404).end();res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':'text/html');res.end(data);});});
(async()=>{await new Promise(r=>server.listen(0,'127.0.0.1',r));const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
try{
 for(const viewport of [{width:1360,height:960},{width:390,height:844},{width:844,height:390}]){
  const page=await browser.newPage({viewport,hasTouch:viewport.width<900}),errors=[];page.on('pageerror',e=>errors.push(e.message));
  await page.addInitScript(()=>{const Node=AudioWorkletNode;window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;}};});
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html?view=html`);await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status')?.textContent==='Ready',null,{timeout:60000});
  await page.locator('.pulso-product').waitFor();
  for(const id of [9,10,11,13])assert.equal(await page.locator(`.controls-panel .knob[data-base="${id}"]`).count(),0,'Retired fields are not ordinary controls');
  const state=()=>page.evaluate(()=>testNode.getState());
  const before=await state();
  await page.locator('.piano [data-midi="36"]').click({modifiers:['Control']});
  const dialog=page.getByRole('dialog',{name:'Execution profile'});await dialog.waitFor({state:'visible'});
  for(const name of ['Strike position','Stick contact','Stick motion','Hand / closing','Release'])assert.equal(await dialog.locator('legend').filter({hasText:name}).count(),1);
  await dialog.getByLabel('Velocity source',{exact:true}).selectOption('1');
  const angle=dialog.locator('input[data-parameter="10"]');await angle.fill('42');await angle.press('Enter');
  const curve=dialog.locator('.envelope-line'),flatCurve=await curve.getAttribute('d');
  for(const [field,value]of [[19,'80'],[30,'250']]){const input=dialog.locator(`input[data-parameter="${field}"]`);await input.fill(value);await input.press('Enter');}
  const pressureCurve=await curve.getAttribute('d');assert(pressureCurve&&pressureCurve!==flatCurve&&!/NaN|Infinity/.test(pressureCurve),'The native hand envelope updates from physical settings');
  await dialog.getByRole('button',{name:'Audition draft',exact:true}).click();
  await dialog.locator('.map').click({button:'right'});
  if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,`chispa-profile-${viewport.width}.png`),fullPage:true});}
  assert.deepEqual(await state(),before,'Draft edits and audition do not change host state');
  await dialog.getByRole('button',{name:'Cancel',exact:true}).click();await dialog.waitFor({state:'hidden'});
  await page.locator('.piano [data-midi="36"]').click({modifiers:['Control']});await dialog.waitFor({state:'visible'});
  assert.equal(await dialog.locator('input[data-parameter="10"]').inputValue(),'0');
  await dialog.getByRole('button',{name:'Copy for key',exact:true}).click();await dialog.getByLabel('New profile name').fill('Test physical');
  const surface=dialog.locator('[data-field="6"] .dial');await surface.focus();await surface.press('End');
  await dialog.getByRole('button',{name:'Create profile',exact:true}).click();await dialog.waitFor({state:'hidden'});
  const saved=await state();assert.notDeepEqual(saved,before);
  await page.locator('.piano [data-midi="36"]').click({modifiers:['Control']});await dialog.waitFor({state:'visible'});assert.equal(await dialog.locator('[data-field="6"] .dial').getAttribute('aria-valuenow'),'2');
  await dialog.getByRole('button',{name:'Edit on 3D instrument',exact:true}).click();await dialog.waitFor({state:'hidden'});
  const camera=()=>page.evaluate(()=>{const s=JSON.parse(localStorage.getItem('chispa-camera-v1'));return s.portrait||s.landscape;});
  const oldCamera=await camera();
  await page.getByRole('button',{name:'Zoom in',exact:true}).click();await page.getByRole('button',{name:'Orbit right',exact:true}).click();
  await page.waitForFunction(before=>{const s=JSON.parse(localStorage.getItem('chispa-camera-v1')),c=s.portrait||s.landscape;return c.zoom!==before.zoom&&c.yaw!==before.yaw;},oldCamera);
  await page.getByRole('button',{name:'Return to profile editor',exact:true}).click();await dialog.waitFor({state:'visible'});
  assert.equal(await dialog.locator('[data-field="6"] .dial').getAttribute('aria-valuenow'),'2');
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
   await page.getByRole('button',{name:'Reset camera',exact:true}).click();await page.getByRole('button',{name:'Orbit right',exact:true}).click();await page.getByRole('button',{name:'Zoom in',exact:true}).click();
   await page.waitForFunction(()=>{const c=JSON.parse(localStorage.getItem('chispa-camera-v1'))?.landscape;return c&&!c.focus&&c.zoom>1;});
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
