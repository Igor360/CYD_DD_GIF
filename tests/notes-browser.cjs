const {chromium}=require('playwright'),assert=require('assert');
(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROMIUM_PATH});
 try{
 const p=await b.newPage({viewport:{width:375,height:800}});
 let rows=Array.from({length:6},()=>({text:'',version:'0',done:false}));
 p.on('pageerror',console.error);
 await p.route('http://clock/**',async r=>{
 let url=new URL(r.request().url()).pathname;
 if(url==='/')return r.fulfill({contentType:'text/html',body:require('fs').readFileSync('src/net/web_page.h','utf8').split('R"CLOCK(')[1].split(')CLOCK"')[0]});
 if(url==='/state')return r.fulfill({json:{countries:[],limit:32000}});
 if(r.request().method()==='POST'){
 let a=Object.fromEntries(new URLSearchParams(r.request().postData())),row=rows[a.slot];assert.equal(a.version,row.version);
 if(a.op==='save'){assert.match(a.bits,/^[0-9a-f]{1024}$/);assert.match(a.bits,/[1-9a-f]/);row.text=a.text}
 if(a.op==='toggle')row.done=!row.done;
 if(a.op==='delete')row.text='';
 row.version=String(+row.version+1);
 }
 return r.fulfill({json:rows})
 });
 p.setDefaultTimeout(3500);await p.goto('http://clock/');
 await p.fill('#code','12345678');await p.click('#login button');
 await p.fill('#draft','Привіт 🇺🇦');await p.click('#saveNote');await p.getByText('Привіт 🇺🇦').waitFor();
 await p.click('text=Edit');await p.fill('#draft','😊 <b>test</b>');await p.click('#saveNote');await p.getByText('😊 <b>test</b>').waitFor();
 await p.click('text=Done');await p.getByText('Undo').waitFor();
 p.on('dialog',d=>d.accept());await p.click('text=Delete');await p.getByText('No notes yet.').waitFor();
 console.log('browser passed')
 }finally{await b.close()}
})();
