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
  await dialog.getByRole('button',{name:'Audition draft',exact:true}).click();
  assert.deepEqual(await state(),before,'Draft edits and audition do not change host state');
  await dialog.getByRole('button',{name:'Cancel',exact:true}).click();await dialog.waitFor({state:'hidden'});
  await page.locator('.piano [data-midi="36"]').click({modifiers:['Control']});await dialog.waitFor({state:'visible'});
  assert.equal(await dialog.locator('input[data-parameter="10"]').inputValue(),'0');
  await dialog.getByRole('button',{name:'Copy for key',exact:true}).click();await dialog.getByLabel('New profile name').fill('Test physical');
  const surface=dialog.locator('[data-field="6"] .dial');await surface.focus();await surface.press('End');
  await dialog.getByRole('button',{name:'Create profile',exact:true}).click();await dialog.waitFor({state:'hidden'});
  const saved=await state();assert.notDeepEqual(saved,before);
  await page.locator('.piano [data-midi="36"]').click({modifiers:['Control']});await dialog.waitFor({state:'visible'});assert.equal(await dialog.locator('[data-field="6"] .dial').getAttribute('aria-valuenow'),'2');
  await dialog.getByRole('button',{name:'Cancel',exact:true}).click();
  for(const category of ['Studio','Microphones','FX','Room','Compare','Inspect','Library','MIDI']){await page.locator('.instrument-tabs').getByRole('button',{name:category,exact:true}).click();await page.waitForTimeout(50);assert.equal(await page.locator('.controls-heading h2').textContent(),category);}
  await page.locator('.instrument-tabs').getByRole('button',{name:'All',exact:true}).click();
  const search=page.getByRole('searchbox',{name:'Find a parameter'});await search.fill('Body');assert(await page.locator('.controls-panel .knob').count()>0);
  await search.fill('Open position');assert.equal(await page.locator('.controls-panel .knob').count(),0);await search.press('Escape');
  await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');await page.selectOption('#view','html');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');assert.deepEqual(await state(),saved);
  assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));assert.deepEqual(errors,[]);
  if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,`chispa-${viewport.width}.png`),fullPage:true});}
  await page.close();
 }
 console.log('Chispa desktop/mobile profiles, isolation, save/recall, hidden fields and native-backed panels passed');
}finally{await browser.close();server.close();}})().catch(e=>{console.error(e);process.exitCode=1;server.close();});
