// Exercise the embedded web form with a local mock of the ESP32 API.
const assert=require('node:assert/strict'),fs=require('node:fs');
const html=fs.readFileSync('src/net/web_page.h','utf8');
const elements={};
function element(){return {value:'',elements:[],children:[],append(v){this.children.push(v)},replaceChildren(){this.children=[]},focus(){},setCustomValidity(){}}}
const el=id=>elements[id]??=element();
const document={createElement:element};
const rows=Array.from({length:12},()=>({version:'0',title:'',date:'',time:''}));
async function api(path,body){
 assert.equal(path,'/events');
 if(!body)return JSON.stringify({today:'2026-12-26',events:rows});
 const params=Object.fromEntries(body),row=rows[params.slot];
 assert.equal(row.version,params.version);
 Object.assign(row,params.op==='delete'?{title:'',version:'0'}:{...params,showOnClock:params.showOnClock==='1',version:'42'});
}
const form=new Function('document','el','api','say','action',html.slice(html.indexOf('const agenda='),html.indexOf('function previewBits'))+';return {updateEvents,editEvent}');
const {updateEvents,editEvent}=form(document,el,api,(_,msg,error)=>{if(error)throw Error(msg)},()=>{});
(async()=>{
 await updateEvents();assert.equal(el('eventDate').value,'2026-12-26');
 assert.equal(el('eventOnClock').checked,true);
 el('eventOnClock').checked=false;
 el('eventTitle').value='Київ';await updateEvents('save',0);assert.equal(rows[0].title,'Київ');
 assert.equal(rows[0].showOnClock,false);
 assert.equal(el('eventOnClock').checked,true);
 editEvent(0);assert.equal(el('eventOnClock').checked,false);
 el('eventOnClock').checked=true;el('eventTime').value='11:30';await updateEvents('save',0);assert.equal(rows[0].time,'11:30');
 assert.equal(rows[0].showOnClock,true);
 await updateEvents('delete',0);assert.equal(rows[0].title,'');
 console.log('Event form passed');
})();
