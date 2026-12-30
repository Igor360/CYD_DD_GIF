#pragma once
static const char clockPage[] PROGMEM=R"CLOCK(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Clock control</title>
<style>
[hidden]{display:none!important}*{box-sizing:border-box}body{margin:0;background:#0b1119;color:#eef4ff;font:16px/1.45 system-ui,sans-serif}main{max-width:780px;margin:auto;padding:28px 16px}header{display:flex;align-items:center;gap:12px;margin:8px 0 26px}svg{color:#65efd0}h1,h2,p{margin:0}h1{font-size:26px;letter-spacing:-1px}h2{font-size:20px}small,p{color:#afbed0;font-size:14px}p{margin:6px 0 15px}form{border:1px solid #2a3646;background:#131d29;border-radius:20px;padding:20px;margin-bottom:14px}label{display:block;font-size:14px;color:#c4d2e3;margin-top:14px}select,input,button{display:block;width:100%;border-radius:10px;padding:12px;font:inherit;min-height:46px;margin-top:6px;background:#0a121e;color:white;border:1px solid #3a485e}button{background:#6aeacc;color:#042a24;font-weight:700;border:0;cursor:pointer;margin-top:18px}button:disabled{opacity:.45;cursor:default}input[type=file]{font-size:14px;padding:9px}::file-selector-button{background:#263a52;color:white;border:0;padding:7px;border-radius:6px}output{display:block;color:#8cf6da;font-size:14px}output:not(:empty){margin-top:12px}.error{color:#ffac97}.cols{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}.cols>*{min-width:0}.preview{height:140px;background:#080f18;border:1px dashed #40546a;border-radius:12px;display:grid;place-items:center;color:#8499ad;font-size:14px}img{max-width:154px;max-height:118px}#login{max-width:420px;margin:10vh auto}#code{letter-spacing:5px;font-size:20px}#panels:not([hidden]){display:grid;grid-template-columns:1.1fr 1fr;gap:14px;align-items:start}#location{color:#75edd2}select{padding:10px 5px;font-size:15px}#tools{font-size:12px;color:#8ba1b9;margin-left:auto}#tools:before{content:"● ";color:#65efd0}
@media(max-width:700px){#panels:not([hidden]){display:block}main{padding-top:15px}form{padding:16px}.cols{gap:6px}.cols label{font-size:13px}}
#rows{max-height:340px;overflow-y:auto;overscroll-behavior:contain}#notes{grid-column:1/-1}.actions{display:flex;align-items:center;flex-wrap:wrap;gap:6px;margin:10px 0}.actions span{flex:1;min-width:60px;overflow-wrap:anywhere}.actions button{margin:0;width:auto;padding:8px;background:#263a52;color:white;min-height:40px}#saveNote{background:#6aeacc;color:#042a24}#rows button:last-child{color:#ffac97}#rows .actions{border-bottom:1px solid #334256;padding-bottom:10px}
#agenda{grid-column:1/-1}.eventFields{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}.eventFields input{min-width:0}#eventSave{background:#6aeacc;color:#042a24}#eventRows .actions{padding:10px 0;border-top:1px solid #334256}#eventRows button:last-child{color:#ffac97}
.eventVisibility{display:flex;align-items:center;gap:10px;font-size:16px;min-height:44px;margin-top:6px}.eventVisibility input{width:22px;height:22px;min-height:0;margin:0;padding:0;accent-color:#6aeacc}
:root{color-scheme:dark;--ink:#f6f5f4;--accent:#ff872b;--surface:#121315;--field:#222326;--green:#ffac66}
body{background:#070708;color:var(--ink);font-family:system-ui,sans-serif}
header{gap:14px}header svg,#location{color:var(--accent)}
h1,h2{letter-spacing:-.025em;font-weight:600}h2{font-size:19px}
label{color:#dedde0}small,p,#tools{color:#aaaab0}
form{background:var(--surface);border:0;border-radius:22px;padding:clamp(16px,3vw,24px)}
input,select,.preview{background:var(--field);border:1px solid transparent;border-radius:13px;color:var(--ink)}
input::placeholder{color:#a6a6ab}
button,.actions button,#eventSave,#saveNote,::file-selector-button{
 position:relative;overflow:hidden;background:var(--accent);color:#20120f;border:1px solid transparent;
 border-radius:13px;font-weight:600;transition:background-color .16s,border-color .16s,transform .16s}
.actions button[type=button],#rows button,#eventRows button,::file-selector-button{background:var(--field);color:var(--ink)}
#listen,#generateKey,#rows button:last-child,#eventRows button:last-child{background:transparent;border-color:var(--accent);color:var(--accent)}
#rows .actions,#eventRows .actions{border:0;background:var(--field);border-radius:14px;padding:12px;margin-block:9px}
#rows .actions button,#eventRows .actions button{background:#161719}
#emoji button{background:var(--field);border-radius:12px}
.eventVisibility input{accent-color:var(--accent)}
output{color:var(--green)}output.error{color:#ff977f}
@media(hover:hover){button:enabled:hover{filter:brightness(1.13)}select:hover,input:hover{border-color:#59595e}}
:is(button,input,select):focus-visible{outline:2px solid var(--accent);outline-offset:3px}
button:active{transform:scale(.98)}
button::after{content:"";position:absolute;inset:0;pointer-events:none;background:radial-gradient(circle at var(--px,50%) var(--py,50%),#ffffff24 0 34%,transparent 35%);opacity:0;transition:opacity .26s}
button:active::after{opacity:1;transition:none}
.preview.dragging{border-color:var(--accent);background:#2c2220}
@media(prefers-reduced-motion:reduce){button,button::after{transition:none}button:active{transform:none}}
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
<small>Smaller GIFs are welcome. Maximum 320 × 240 pixels. Uploads replace the previous custom GIF. All 18 built-ins stay available.</small>
<button disabled>Upload to clock</button><output></output></form>
<form id="soundForm" style="grid-column:1/-1">
<h2>Alarm sound</h2>
<p id="soundHardware"></p>
<label>Daily alarm sound<select id="soundChoice"></select></label>
<div class="actions"><button>Save sound</button><button type="button" id="listen">Preview in browser</button></div>
<output aria-live="polite"></output>
</form>
<form id="notifyKeys" style="grid-column:1/-1">
<h2>Notification API</h2>
<p>Use X-Notify-Token for POST /api/notify. The token survives restarts and can only send notifications. Use trusted Wi-Fi only.</p>
<div class="actions"><button type="button" id="generateKey">Generate token</button>
<button type="button" id="revokeKey">Revoke token</button></div>
<input hidden readonly id="notifySecret" aria-label="New notification token" autocomplete="off" spellcheck="false">
<output aria-live="polite"></output></form>
<form id="agenda"><h2>Calendar events</h2>
<p>Use the clock’s local time. Leave the time blank for an all-day event.</p>
<div class="eventFields"><label>Date<input id="eventDate" type="date" min="0001-01-01" max="9999-12-31" required></label>
<label>Time (optional)<input id="eventTime" type="time"></label></div>
<label>Title<input id="eventTitle" maxlength="80" placeholder="Birthday dinner" required></label>
<small id="eventSize">80 UTF-8 bytes maximum</small>
<label class="eventVisibility"><input id="eventOnClock" type="checkbox" checked>Show on clock</label>
<small>Uncheck to keep this event in the calendar only.</small>
<div class="actions"><button id="eventSave">Add event</button><button id="eventCancel" type="button" hidden>Cancel</button><button id="eventRefresh" type="button">Refresh</button></div>
<output aria-live="polite"></output><div id="eventRows"></div></form>
<form id="notes"><h2>To-dos &amp; notes</h2>
<p>Ten slots on your clock. Tap a note on the clock to read its full text.</p>
<div id="rows"></div>
<label>Note<input id="draft" maxlength="120" placeholder="🛒 Buy groceries" required></label>
<div id="emoji" class="actions"></div>
<small id="bytes"></small>
<div class="actions"><button id="saveNote">Add note</button><button type="button" id="cancelNote" hidden>Cancel</button><button type="button" id="reloadNotes">Refresh</button></div>
<output aria-live="polite"></output></form>
</div></main>
<script>
const el=id=>document.getElementById(id), login=el('login'), weather=el('weather'), upload=el('upload'), city=el('city'), country=el('country'), file=el('file');
let token='',limit=0,url='';
function say(form,message,error=false){const o=form.querySelector('output');o.textContent=message;o.className=error?'error':''}
async function api(path,body,extra={}){
 const r=await fetch(path,{method:body?'POST':'GET',headers:{'X-Clock-Code':token,...extra},body,cache:'no-store'});
 const msg=await r.text();
 if(r.status===403){el("notifySecret").value="";el("notifySecret").hidden=true;login.hidden=false;el('panels').hidden=true;say(login,msg,true)}
 if(!r.ok)throw Error(msg);return msg
}
const notes=el('notes'),draft=el('draft'),rows=el('rows');
let items=[],editing=-1,busy=false;
function countBytes(){
 const size=new TextEncoder().encode(draft.value.trim()).length;
 el('bytes').textContent=size+' / 120 UTF-8 bytes';
 draft.setCustomValidity(size>120?'Shorten this note.':size?'':'Enter a note.');
}
draft.oninput=countBytes;
function action(parent,label,fn){
 const b=document.createElement('button');b.type='button';b.textContent=label;
 b.onclick=()=>{if(!busy)fn()};parent.append(b);
}
for(const icon of ['📌','✅','❤️','⭐','🛒','🎁','☕','💡','😊','🇺🇦'])
 action(el('emoji'),icon,()=>{draft.setRangeText(icon,draft.selectionStart,draft.selectionEnd,'end');draft.focus();countBytes()});
const agenda=el('agenda'),ed=el('eventDate'),et=el('eventTime'),titleInput=el('eventTitle');
let appointments=[],clockDate='',eventEdit=-1,savingEvent=false;
function editEvent(i){
 eventEdit=i;
 const e=appointments[i];
 el("eventOnClock").checked=!e || e.showOnClock!==false;
 ed.value=e?e.date:clockDate;et.value=e?e.time:'';titleInput.value=e?e.title:'';
 el('eventSave').textContent=e?'Save changes':'Add event';
 el('eventCancel').hidden=!e;titleInput.oninput();
 if(e)titleInput.focus()
}
titleInput.oninput=()=>{
 const size=new TextEncoder().encode(titleInput.value.trim()).length;
 el('eventSize').textContent=size+' / 80 UTF-8 bytes';
 titleInput.setCustomValidity(size>80?'Shorten the title.':size?'':'Enter a title.')
};
function renderEvents(){
 const box=el('eventRows');box.replaceChildren();
 appointments.map((e,i)=>({...e,i})).filter(e=>e.title)
 .sort((a,b)=>(a.date+a.time).localeCompare(b.date+b.time))
 .forEach(e=>{
  const row=document.createElement('div'),label=document.createElement('span');
  row.className='actions';
  label.textContent=e.date+' · '+(e.time||'All day')+' — '+e.title+(e.showOnClock===false?' · Calendar only':'');
  row.append(label);
  action(row,'Edit',()=>{if(!savingEvent)editEvent(e.i)});
  action(row,'Delete',()=>{if(confirm('Delete this event?'))updateEvents('delete',e.i)});
  box.append(row)
 });
 if(!box.children.length)box.textContent='No events yet.'
}
async function updateEvents(op='',i=-1){
 if(savingEvent)return;
 savingEvent=true;say(agenda,'');
 const controls=Array.from(agenda.elements).filter(x=>x.tagName!=='OUTPUT');
 controls.forEach(x=>x.disabled=true);
 try{
  if(op){
   if(i<0)throw Error('All 12 slots are full. Delete an event first.');
   await api('/events',new URLSearchParams({op,slot:i,version:appointments[i].version,date:ed.value,time:et.value,title:titleInput.value.trim(),showOnClock:el("eventOnClock").checked?"1":"0"}))
  }
  const data=JSON.parse(await api('/events'));
  appointments=data.events;clockDate=data.today;
  editEvent(-1);renderEvents();
  if(op)say(agenda,op==='delete'?'Event deleted.':'Event saved.')
 }catch(e){say(agenda,e.message,true)}
 finally{controls.forEach(x=>x.disabled=false);savingEvent=false}
}
agenda.onsubmit=e=>{e.preventDefault();updateEvents('save',eventEdit<0?appointments.findIndex(a=>!a.title):eventEdit)};
el('eventCancel').onclick=()=>editEvent(-1);
el('eventRefresh').onclick=()=>updateEvents();
function previewBits(text){
 const canvas=document.createElement('canvas');canvas.width=256;canvas.height=16;
 const ctx=canvas.getContext('2d',{willReadFrequently:true});
 const font='14px system-ui,sans-serif',colorFont='14px "Apple Color Emoji","Segoe UI Emoji","Noto Color Emoji",sans-serif';
 ctx.font=font;
 const chars=typeof Intl.Segmenter==='function'?Array.from(new Intl.Segmenter().segment(text),s=>s.segment):
  text.match(/\p{Regional_Indicator}{2}|.\uFE0F?(?:\p{Emoji_Modifier})?(?:\u200D.\uFE0F?\p{Emoji_Modifier}?)*/gu)||[];
 const palette=[0x172033,0xffffff,0xff3333,0xff9020,0xffdf20,0x39c767,0x008868,0x31d9ff,0x2460ef,0x9843de,0xfa63a5,0x844329,0xffc697,0x9199ac,0x505975];
 const hex=n=>n.toString(16).padStart(2,'0');
 function color(r,g,b,a){
  if(a<72)return 0;
  let score=Infinity,index=0;
  palette.forEach((p,i)=>{
   const d=(r-(p>>16))**2+(g-(p>>8&255))**2+(b-(p&255))**2;
   if(d<score){score=d;index=i+1}
  });
  return index;
 }
 let icons='',x=0,run='';
 function flush(){
  ctx.font=font;ctx.fillText(run,x,13);x+=Math.ceil(ctx.measureText(run).width);run='';
 }
 for(let i=0;i<chars.length;i++){
  const ch=chars[i],emoji=/[\p{Extended_Pictographic}\p{Regional_Indicator}\u20e3]/u.test(ch);
  const tile=emoji&&icons.length<4*258;
  ctx.font=font;
  const end=x+Math.ceil(ctx.measureText(run+(tile?'':ch)).width)+(tile?17:0);
  if(end>(i===chars.length-1?255:241)){run+='…';break}
  if(!tile){run+=ch;continue}
  flush();
  const icon=document.createElement('canvas');icon.width=icon.height=16;
  const g=icon.getContext('2d');
  if(ch.replace(/\uFE0F/g,"")==="🇺🇦"){
   g.fillStyle='#2460ef';g.fillRect(0,2,16,6);g.fillStyle='#ffdf20';g.fillRect(0,8,16,6);
  }else{
   g.fillStyle="#9199ac";g.font=colorFont;g.textAlign='center';g.textBaseline='middle';
   g.fillText(ch,8,8,16);
  }
  const data=g.getImageData(0,0,16,16).data;
  icons+=hex(x);
  for(let j=0;j<data.length;j+=4)icons+=color(data[j],data[j+1],data[j+2],data[j+3]).toString(16);
  x+=17;
 }
 flush();
 const data=ctx.getImageData(0,0,256,16).data;
 let bits='',n=0;
 for(let i=0;i<data.length;i+=4){
  n=n*2+Number(data[i+3]>=96);
  if(i%16===12){bits+=n.toString(16);n=0}
 }
 return {bits,icons};
}
function edit(i){
 editing=i;draft.value=i<0?'':items[i].text;
 el('saveNote').textContent=i<0?'Add note':'Save changes';
 el('cancelNote').hidden=i<0;countBytes();if(i>=0)draft.focus();
}
function renderNotes(){
 rows.replaceChildren();
 items.forEach((item,i)=>{
  if(!item.text)return;
  const row=document.createElement('div'),label=document.createElement('span');
  row.className='actions';label.textContent=item.text;
  if(item.done)label.style.textDecoration='line-through';
  action(row,item.done?'Undo':'Done',()=>change(i,'toggle'));
  row.append(label);
  action(row,'Edit',()=>edit(i));
  action(row,'Delete',()=>{if(confirm('Delete this note?'))change(i,'delete')});
  rows.append(row);
 });
 if(!rows.children.length)rows.textContent='No notes yet.';
}
async function change(i,op,extra={}){
 if(busy)return;
 busy=true;draft.disabled=true;say(notes,'');
 try{
  if(op){
   if(i<0)throw Error('All ten slots are full. Delete a note first.');
   await api('/notes',new URLSearchParams({slot:i,version:items[i].version,op,...extra}));
   if(op==='save'||(op==='delete'&&editing===i))edit(-1);
  }
  items=JSON.parse(await api('/notes'));renderNotes();
  if(op)say(notes,'Saved on clock.');
 }catch(e){say(notes,e.message,true)}
 finally{busy=false;draft.disabled=false}
}
el('cancelNote').onclick=()=>{if(!busy)edit(-1)};
el('reloadNotes').onclick=()=>{if(!busy){edit(-1);change()}};
notes.onsubmit=e=>{
 e.preventDefault();const text=draft.value.trim();
 if(text)change(editing<0?items.findIndex(r=>!r.text):editing,'save',{text,...previewBits(text)});
};
let patterns=[],previewContext;
const soundForm=el('soundForm'),soundChoice=el('soundChoice');
el('listen').onclick=async()=>{
 try{
  const pattern=patterns[soundChoice.selectedIndex];
  if(previewContext && previewContext.state!=='closed')await previewContext.close();
  if(!pattern || !pattern.pulses){say(soundForm,'Silent keeps the on-screen alert.');return}
  const ctx=previewContext=new AudioContext();
  await ctx.resume();
  for(let cycle=0;cycle<2;cycle++)for(let i=0;i<pattern.pulses;i++){
   const osc=ctx.createOscillator(),gain=ctx.createGain();
   const t=ctx.currentTime+(cycle*pattern.period+i*pattern.spacing)/1000,end=t+pattern.duration/1000;
   osc.type='square';osc.frequency.value=pattern.hz;
   gain.gain.setValueAtTime(0,t);gain.gain.linearRampToValueAtTime(.035,t+.005);
   gain.gain.setValueAtTime(.035,end-.005);gain.gain.linearRampToValueAtTime(0,end);
   osc.connect(gain);gain.connect(ctx.destination);osc.start(t);osc.stop(end);
  }
  setTimeout(()=>{if(ctx.state!=='closed')ctx.close()},2*pattern.period+100);
  say(soundForm,'Previewing '+pattern.name+' on this device.');
 }catch(e){say(soundForm,'Audio preview unavailable in this browser.',true)}
};
async function load(){
 const s=JSON.parse(await api('/state'));
 patterns=s.sounds||[];
 soundForm.hidden=!patterns.length;
 soundChoice.replaceChildren(...patterns.map((p,i)=>new Option(p.name,i)));
 soundChoice.value=String(s.alarmSound??0);
 el('soundHardware').textContent=s.buzzer?'Applies to all three daily alarms. Timer sound stays unchanged.':'No buzzer pin configured. The clock displays visual alerts only. You can preview and save a sound here.';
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
let clip=null;
function crc32(bytes){
 let n=0xffffffff;
 for(const b of bytes){
  n^=b;
  for(let i=0;i<8;i++)n=(n>>>1)^((n&1)?0xedb88320:0);
 }
 return ((~n)>>>0).toString(16).padStart(8,'0')
}
file.onchange=async()=>{
 const f=file.files[0];clip=null;upload.querySelector('button').disabled=true;
 if(url)URL.revokeObjectURL(url);el('preview').hidden=true;el('empty').hidden=false;say(upload,'');
 if(!f)return;
 if(f.size>limit)return say(upload,f.size.toLocaleString()+' bytes exceeds the '+limit.toLocaleString()+' byte limit. Choose an optimized GIF.',true);
 try{
  const buffer=await f.arrayBuffer();
  if(file.files[0]!==f)return;
  const h=new DataView(buffer),bytes=new Uint8Array(buffer);
  if(h.byteLength<14||!['GIF89a','GIF87a'].includes(String.fromCharCode(...bytes.slice(0,6))))throw Error('Choose a GIF file. PNG and WebP are not supported.');
  const w=h.getUint16(6,true),height=h.getUint16(8,true);
  if(!w||!height||w>320||height>240)throw Error('Selected '+w+' × '+height+'. Maximum 320 × 240 pixels.');
  url=URL.createObjectURL(f);el('preview').src=url;el('preview').hidden=false;el('empty').hidden=true;
  clip=bytes;upload.querySelector('button').disabled=false;
  say(upload,w+' × '+height+' px · '+f.size.toLocaleString()+' bytes');
 }catch(e){say(upload,e.message,true)}
};
function submit(form,fn){form.onsubmit=async e=>{e.preventDefault();const b=form.querySelector('button');b.disabled=true;say(form,'Working…');
 try{await fn()}catch(e){say(form,e.message,true)}finally{b.disabled=form===upload&&!clip}}}
const keyPanel=el('notifyKeys'),secret=el('notifySecret'),generate=el('generateKey'),revoke=el('revokeKey');
secret.onclick=()=>secret.select();
async function keyAction(action){
 if(action==='generate'&&!confirm('Generate a new token? This replaces any existing notification token.'))return;
 if(action==='revoke'&&!confirm('Revoke the notification token? Existing automations will stop working.'))return;
 generate.disabled=revoke.disabled=true;
 secret.hidden=true;secret.value='';
 try{
   const result=await api('/api/notify/token',new URLSearchParams({action}));
   const enabled=action==='generate'||result==='enabled';
   generate.textContent=enabled?'Replace token':'Generate token';
   revoke.hidden=!enabled;
   if(action==='generate'){
     secret.value=result;secret.hidden=false;secret.select();
     say(keyPanel,'Copy this token now. It will not be shown again after reload.');
   }else say(keyPanel,enabled?'Token enabled':'No active token');
 }catch(e){say(keyPanel,e.message,true)}
 finally{generate.disabled=revoke.disabled=false}
}
generate.onclick=()=>keyAction('generate');
revoke.onclick=()=>keyAction('revoke');
submit(login,async()=>{token=el('code').value;await load();edit(-1);await change();await updateEvents();login.hidden=true;el('panels').hidden=false;el('code').value='';say(login,'');await keyAction('status')});
submit(soundForm,async()=>{
 const msg=await api('/alarm-sound',new URLSearchParams({sound:soundChoice.value}));
 say(soundForm,msg);
});
submit(weather,async()=>{const msg=await api('/weather',new URLSearchParams(new FormData(weather)));await load();say(weather,msg)});
submit(upload,async()=>{
 if(!clip)throw Error('Select a valid GIF first.');
 file.disabled=true;
 try{
  const msg=await api('/gif',clip,{'Content-Type':'application/octet-stream','X-Gif-Length':String(clip.length),'X-Gif-CRC':crc32(clip)});
  el('info').textContent='Saved '+clip.length.toLocaleString()+' bytes';say(upload,msg)
 }finally{file.disabled=false}
});
document.addEventListener('pointerdown',e=>{
 const b=e.target.closest('button');if(!b)return;
 const r=b.getBoundingClientRect();
 b.style.setProperty('--px',(e.clientX-r.left)+'px');
 b.style.setProperty('--py',(e.clientY-r.top)+'px');
});
document.querySelectorAll('input[type=file]').forEach(input=>{
 const preview=input.closest('form').querySelector('.preview');
 if(preview)for(const type of ['dragenter','dragleave','drop','change'])
   input.addEventListener(type,()=>preview.classList.toggle('dragging',type==='dragenter'));
});
</script></body></html>)CLOCK";
