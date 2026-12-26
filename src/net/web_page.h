#pragma once
static const char clockPage[] PROGMEM=R"CLOCK(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Clock control</title>
<style>
[hidden]{display:none!important}*{box-sizing:border-box}body{margin:0;background:#0b1119;color:#eef4ff;font:16px/1.45 system-ui,sans-serif}main{max-width:780px;margin:auto;padding:28px 16px}header{display:flex;align-items:center;gap:12px;margin:8px 0 26px}svg{color:#65efd0}h1,h2,p{margin:0}h1{font-size:26px;letter-spacing:-1px}h2{font-size:20px}small,p{color:#afbed0;font-size:14px}p{margin:6px 0 15px}form{border:1px solid #2a3646;background:#131d29;border-radius:20px;padding:20px;margin-bottom:14px}label{display:block;font-size:14px;color:#c4d2e3;margin-top:14px}select,input,button{display:block;width:100%;border-radius:10px;padding:12px;font:inherit;min-height:46px;margin-top:6px;background:#0a121e;color:white;border:1px solid #3a485e}button{background:#6aeacc;color:#042a24;font-weight:700;border:0;cursor:pointer;margin-top:18px}button:disabled{opacity:.45;cursor:default}input[type=file]{font-size:14px;padding:9px}::file-selector-button{background:#263a52;color:white;border:0;padding:7px;border-radius:6px}output{display:block;color:#8cf6da;font-size:14px}output:not(:empty){margin-top:12px}.error{color:#ffac97}.cols{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}.cols>*{min-width:0}.preview{height:140px;background:#080f18;border:1px dashed #40546a;border-radius:12px;display:grid;place-items:center;color:#8499ad;font-size:14px}img{max-width:154px;max-height:118px}#login{max-width:420px;margin:10vh auto}#code{letter-spacing:5px;font-size:20px}#panels:not([hidden]){display:grid;grid-template-columns:1.1fr 1fr;gap:14px;align-items:start}#location{color:#75edd2}select{padding:10px 5px;font-size:15px}#tools{font-size:12px;color:#8ba1b9;margin-left:auto}#tools:before{content:"● ";color:#65efd0}
@media(max-width:700px){#panels:not([hidden]){display:block}main{padding-top:15px}form{padding:16px}.cols{gap:6px}.cols label{font-size:13px}}
</style></head><body><main>
<header><svg width="36" height="36" viewBox="0 0 36 36" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round"><circle cx="18" cy="18" r="15"/><path d="M18 8v11l7 4"/></svg><h1>Clock control</h1><span id="tools">Local Wi-Fi</span></header>
<form id="login"><h2>Connect to your clock</h2><p>On the clock, open Settings → Weather to find the code.</p>
<label>Access code<input id="code" type="password" inputmode="numeric" maxlength="8" pattern="[0-9]{8}" required autocomplete="off"></label><button>Connect</button><output></output></form>
<div id="panels" hidden>
<form id="weather"><h2>Weather</h2><p id="location"></p>
<label>Country<select name="country" id="country"></select></label>
<label id="choose" hidden>City<select name="city" id="city"></select></label>
<small id="hint" hidden>Choosing a city sets the clock’s local time zone and turns off automatic location.</small>
<div class="cols">
<label>Temperature<select name="temp"><option value="0">°C</option><option value="1">°F</option></select></label>
<label>Wind<select name="wind"><option value="0">km/h</option><option value="1">mph</option></select></label>
<label>Pressure<select name="press"><option value="0">hPa</option><option value="1">inHg</option></select></label></div>
<button>Save weather</button><output></output></form>
<form id="upload"><h2>Clock animation</h2><p id="info"></p>
<div class="preview"><span id="empty">154 × 118 preview</span><img id="preview" hidden alt="Selected animation"></div>
<label>Choose a GIF<input type="file" id="file" name="gif" required accept=".gif,image/gif"></label>
<small>Up to 320 × 240 pixels. Uploads replace the previous custom GIF. All 19 built-ins stay available.</small>
<button disabled>Upload to clock</button><output></output></form>
</div></main>
<script>
const el=id=>document.getElementById(id), login=el('login'), weather=el('weather'), upload=el('upload'), city=el('city'), country=el('country'), file=el('file');
let token='',limit=0,url='';
function say(form,message,error=false){const o=form.querySelector('output');o.textContent=message;o.className=error?'error':''}
async function api(path,body){
 const r=await fetch(path,{method:body?'POST':'GET',headers:{'X-Clock-Code':token},body,cache:'no-store'});
 const msg=await r.text();
 if(r.status===403){login.hidden=false;el('panels').hidden=true;say(login,msg,true)}
 if(!r.ok)throw Error(msg);return msg
}
async function load(){
 const s=JSON.parse(await api('/state'));
 el('location').textContent=s.city||'Location not set';
 for(const k of ['temp','wind','press'])weather.elements[k].value=s[k];
 country.replaceChildren(new Option('Keep current location',''));
 s.countries.forEach((n,i)=>country.add(new Option(n,i)));
 city.replaceChildren();city.required=false;el('choose').hidden=el('hint').hidden=true;
 limit=s.limit;el('info').textContent=limit?'Max '+limit.toLocaleString()+' bytes'+(s.size?' · Saved '+s.size.toLocaleString()+' bytes':''):'USB partition update required';
 file.disabled=!limit;
}
country.onchange=async()=>{
 const id=country.value;city.replaceChildren(new Option('Select a city',''));city.required=id!=='';
 el('choose').hidden=el('hint').hidden=!city.required;
 if(!city.required)return;
 try{const names=(await api('/cities?country='+id)).trim().split('\n');if(country.value!==id)return;
 names.map((label,i)=>({label,i})).sort((a,b)=>a.label.localeCompare(b.label)).forEach(c=>city.add(new Option(c.label,c.i)))}
 catch(e){say(weather,e.message,true)}
};
file.onchange=async()=>{
 const f=file.files[0];upload.querySelector('button').disabled=true;
 if(url)URL.revokeObjectURL(url);el('preview').hidden=true;el('empty').hidden=false;say(upload,'');
 if(!f)return;
 if(f.size>limit)return say(upload,'Too large. Choose a smaller GIF.',true);
 const h=new DataView(await f.slice(0,10).arrayBuffer());
 if(file.files[0]!==f)return;
 if(h.byteLength<10||h.getUint32(0)!==0x47494638||h.getUint16(6,true)>320||h.getUint16(8,true)>240)return say(upload,'Choose a GIF up to 320 × 240.',true);
 url=URL.createObjectURL(f);el('preview').src=url;el('preview').hidden=false;el('empty').hidden=true;
 upload.querySelector('button').disabled=false;say(upload,f.size.toLocaleString()+' bytes');
};
function submit(form,fn){form.onsubmit=async e=>{e.preventDefault();const b=form.querySelector('button');b.disabled=true;say(form,'Working…');
 try{await fn()}catch(e){say(form,e.message,true)}finally{b.disabled=form===upload&&!file.files.length}}}
submit(login,async()=>{token=el('code').value;await load();login.hidden=true;el('panels').hidden=false;el('code').value='';say(login,'')});
submit(weather,async()=>{const msg=await api('/weather',new URLSearchParams(new FormData(weather)));await load();say(weather,msg)});
submit(upload,async()=>{const msg=await api('/gif',new FormData(upload));el('info').textContent='Saved '+file.files[0].size.toLocaleString()+' bytes';say(upload,msg)});
</script></body></html>)CLOCK";
