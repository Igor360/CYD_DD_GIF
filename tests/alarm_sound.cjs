const {chromium}=require('playwright'),assert=require('assert');
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM_PATH});
 try{
 const p=await browser.newPage({viewport:{width:375,height:780}});
 p.setDefaultTimeout(4000);
 let choice=0;
 const errors=[];p.on('pageerror',e=>errors.push(e));
 await p.route('http://clock/**',r=>{
  const req=r.request(),path=new URL(req.url()).pathname;
  if(path==='/')return r.fulfill({contentType:'text/html',body:require('fs').readFileSync('src/net/web_page.h','utf8').split('R"CLOCK(')[1].split(')CLOCK"')[0]});
  if(path==='/state')return r.fulfill({json:{limit:1000,countries:[],buzzer:false,alarmSound:choice,sounds:[{name:'Classic',hz:1100,duration:160,spacing:0,period:1000,pulses:1},{name:'Silent',pulses:0}]}});
  if(path==='/events')return r.fulfill({json:{today:'2026-12-28',events:[]}});
  if(path==='/notes')return r.fulfill({json:[]});
  if(path==='/alarm-sound'){
   assert.equal(req.headers()['x-clock-code'],'12345678');
   choice=Number(new URLSearchParams(req.postData()).get('sound'));
   return r.fulfill({body:'Saved'});
  }
  return r.fulfill({body:'disabled'});
 });
 async function login(){
  await p.goto('http://clock/');
  await p.fill('#code','12345678');await p.click('#login button');await p.waitForSelector('#soundChoice');
 }
 await login();
 await p.click('#listen');
 assert.match(await p.textContent('#soundForm output'),/Previewing/);
 await p.selectOption('#soundChoice','1');await p.click('#listen');
 assert.match(await p.textContent('#soundForm output'),/Silent/);
 await p.click('#soundForm button:first-child');
 await p.waitForFunction(()=>document.querySelector('#soundForm output').textContent==='Saved');
 await login();assert.equal(await p.inputValue('#soundChoice'),'1');
 assert.deepEqual(errors,[]);
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
