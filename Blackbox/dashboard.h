#pragma once
const char PAGE[] PROGMEM = R"ROOM(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Blackbox • Room monitor</title>
<style>
*{box-sizing:border-box}body{margin:auto;max-width:1160px;padding:0 4% 30px;background:#0e1118;color:#f4f6fc;font:15px system-ui;font-variant-numeric:tabular-nums}
header,footer,.bar,nav,.line{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}
header{padding:24px 0;border-bottom:1px solid #303540}strong{letter-spacing:3px;font-size:17px}
i{display:inline-block;background:#b6fc79;width:6px;height:17px;box-shadow:9px -4px #b6fc79,18px 2px #b6fc79;margin-right:28px;transform:skew(-13deg)}
a,button{font:inherit;font-size:13px;color:#e8edf6;border:1px solid #39404d;background:transparent;padding:9px 14px;border-radius:9px;text-decoration:none;cursor:pointer}
button.active,a:hover{background:#b6fc79;color:#152310;border-color:transparent}
h1{font-size:clamp(30px,4vw,44px);letter-spacing:-1.8px;margin:24px 0}small,footer,.sub{font-size:13px;color:#a9b4c7}
#state{color:#b6fc79}section,main{display:grid;grid-template-columns:repeat(3,1fr);gap:16px}
article{background:#191e29;border:1px solid #2c3341;padding:22px;border-radius:19px;min-width:0}
label{font-weight:600;color:#c8d1e1}b{display:block;font-size:clamp(32px,4vw,48px);letter-spacing:-2px;margin:10px 0}
#t{color:#ffbf8c}#h{color:#8acaff}#m{color:#b6fc79}main{grid-template-columns:1.9fr 1fr;margin:16px 0}
h2{font-size:18px;margin:0}svg{width:100%;display:block;margin:14px 0 5px}
.line{padding:12px 0;border-bottom:1px solid #303744;font-size:14px}.line span{color:#b6fc79}
#events{max-height:232px;overflow:auto;margin:10px 0}footer{padding:8px 0}nav{gap:5px}
@media(max-width:760px){main{grid-template-columns:1fr}section{grid-template-columns:1fr 1fr}section article:last-child{grid-column:span 2}article{padding:15px}main,section{gap:10px}.bar{margin-bottom:12px}h1{margin:12px 0 0}header{padding:16px 0}button{padding:7px 10px}}
</style>
<header><strong><i></i>BLACKBOX</strong><nav><span id="state">Connecting</span> &nbsp; <a href="/room">3D replay ↗</a><a href="/history.csv" download>↓ Export CSV</a></nav></header>
<div class="bar"><h1>Room overview</h1><div class="sub" id="clock"></div></div>
<section>
<article><label>Temperature</label><b id="t">—</b><small id="r2">Waiting for data</small></article>
<article><label>Humidity</label><b id="h">—</b><small id="r3">Waiting for data</small></article>
<article><label>Sound activity</label><b id="m">—</b><small id="session"></small></article>
</section>
<style>
.dna{display:grid;grid-template-columns:1.35fr 1fr;gap:16px;margin-top:16px}
.dna article:first-child{background:linear-gradient(122deg,#1c2b32,#181f2d);border-color:#354853}
.dna p{font-size:14px;color:#c5d1df;line-height:1.55;margin:10px 0}
#profile{display:flex;gap:5px;margin:16px 0}
#profile span{height:6px;flex:1;background:#364455;border-radius:5px}
#profile .done{background:#b6fc79}
#flags{color:#ffbe89}#timer{color:#b6fc79}#recent{max-height:150px;overflow:auto}
#recent div{padding:8px 0;border-bottom:1px solid #394450;font-size:13px}
summary{cursor:pointer;color:#c4e8ff;font-size:14px;margin-top:12px}
@media(max-width:760px){.dna{grid-template-columns:1fr}}
</style>
<div class="dna">
<article><div class="bar"><h2>Room DNA</h2><small id="learn">Learning</small></div>
<div id="profile"><span></span><span></span><span></span></div>
<p id="normal">Checking hourly history…</p>
<small>Automatic alerts · 2 °C or 10 humidity points in 5 min · 4 sounds in 60 s</small>
<p id="flags" aria-live="polite"></p>
<details><summary>Alert history &amp; rules</summary><div id="recent"></div>
<p>Each hour learns separately. At least three samples make a day count for that hour. After three qualifying days, the previous week's hourly average becomes a reference. Differences of 3 °C or 12 humidity points raise an alert. Each rule pauses for 10 minutes after firing. The last 10 alerts are stored here.</p></details>
</article>
<article><div class="bar"><h2>Focus session</h2><small id="origin"></small></div>
<b id="timer">25:00</b>
<nav><button class="active" id="run" disabled onclick="control(this.dataset.action)">Start focus</button><button id="clap" disabled onclick="control(this.dataset.action)">Clap control</button></nav>
<p id="hint"></p><small id="feedback" role="status"></small></article></div>
<script>
(()=>{
const elem=id=>document.getElementById(id),set=(id,t)=>elem(id).textContent=t;
let pending=false,gen=0;
function showDNA(text){
 const [line,...alerts]=text.trim().split('\n'),[days,t,h,hr,enabled,left,source,disk,armed]=line.split(',');
 if(!disk)throw Error();
 const ready=+days>=3,slot=String(hr).padStart(2,'0')+':00';
 set('learn',+hr<0?'Syncing clock':ready?days+' days · '+slot:days+' / 3 days · '+slot);
 [...elem('profile').children].forEach((s,i)=>s.className=i<+days?'done':'');
 set('normal',+hr<0?'Waiting for network time':ready?'Usual at '+slot+' · '+t+' °C  /  '+h+'% RH':'Learning this hour from new readings. Rapid changes and sound clusters are monitored now.');
 set('flags',disk!='OK'?disk:alerts.length?'Latest · '+alerts[0]:'No alerts recorded');
 const log=elem('recent');log.replaceChildren();
 for(const a of alerts){const d=document.createElement('div');d.textContent=a;log.append(d)}
 const on=+left>0,secs=on?+left:source=='Session complete'?0:1500;
 set('timer',String(Math.floor(secs/60)).padStart(2,'0')+':'+String(secs%60).padStart(2,'0'));
 set('origin',source);set('run',on?'Stop focus':'Start focus');set('clap',+enabled?'Claps on':'Claps off');
 elem('run').dataset.action=on?'stop':'start';elem('clap').dataset.action=+enabled?'disable':'enable';
 set('hint',on?'Running on the ESP32. You can close this page.':+enabled?'Clap twice, 3–5 seconds apart, to start. Similar sounds can also trigger it.':'Use Start focus or enable clap control.');
 set('feedback',+armed?'One sound heard · waiting for a second':'');
 elem('run').disabled=elem('clap').disabled=false
}
async function refresh(action){
 if(pending&&!action)return;
 const id=++gen;
 if(action){pending=true;elem('run').disabled=elem('clap').disabled=true}
 try{
 const r=await fetch(action?'/control':'/dna',{cache:'no-store',signal:AbortSignal.timeout(6000),...(action?{method:'POST',headers:{'Content-Type':'text/plain','X-Blackbox':'focus'},body:action}:{})});
 if(!r.ok)throw Error();const text=await r.text();if(id===gen)showDNA(text)
 }catch{if(id===gen)set('feedback','Connection interrupted · retrying')}
 finally{if(action)pending=false}
}
window.control=refresh;
async function pollDNA(){await refresh();setTimeout(pollDNA,document.hidden?6000:1200)}
pollDNA()
})();
</script>

<main><article><div class="bar"><h2>Room trends</h2><nav><button id="temp" class="active" onclick="show(2)">Temp °C</button><button id="humid" onclick="show(3)">Humidity %</button></nav></div>
<svg id="chart" viewBox="0 0 540 230" role="img" aria-label="Sensor readings over time"></svg>
<small id="caption"></small></article>
<article><div class="bar"><h2>Sound log</h2><small>Newest first</small></div><div id="events"></div><small id="counts"></small></article></main>
<footer><span id="meta"></span><span>Short burst filter · GPIO 27</span></footer>
<script>
const el=id=>document.getElementById(id),put=(id,v)=>el(id).textContent=v;
let rows=[],date='',metric=2,key='',last=0;
function show(k){
 metric=k;el('temp').className=k==2?'active':'';el('humid').className=k==3?'active':'';
 const data=rows.filter(r=>r[1]=='sample'&&r[k]&&Number.isFinite(+r[k])&&/^20/.test(r[0])).slice(-288);
 if(!data.length){put('chart','');put('caption','Waiting for a timestamped sample');return}
 const values=data.map(r=>+r[k]),lo=Math.floor(Math.min(...values)-.3),hi=Math.ceil(Math.max(...values)+.3);
 const times=data.map(r=>Date.parse(r[0].replace(' ','T')+'Z')),a=times[0],end=times.at(-1),color=k==2?'#ffbf8c':'#8acaff';
 let s='<defs><linearGradient id="shade" x2="0" y2="1"><stop stop-color="'+color+'" stop-opacity=".30"/><stop offset="1" stop-color="'+color+'" stop-opacity="0"/></linearGradient></defs>';
 for(let j=0;j<=4;j++){
 let y=15+j*44;
 s+='<path d="M48 '+y+'H526" stroke="#333b49" stroke-dasharray="4 4"/><text x="1" y="'+(y+5)+'" fill="#a9b4c7" font-size="13">'+(hi-(hi-lo)*j/4).toFixed(1)+'</text>';
 }
 const pts=values.map((v,i)=>[48+478*(times[i]-a)/Math.max(1,end-a),15+176*(hi-v)/(hi-lo)]),p=pts.map(x=>x.join(',')).join(' ');
 if(pts.length>1)s+='<polygon points="48,191 '+p+' 526,191" fill="url(#shade)"/><polyline points="'+p+'" stroke="'+color+'" stroke-width="3" fill="none"/>';
 s+='<circle cx="'+pts.at(-1)[0]+'" cy="'+pts.at(-1)[1]+'" r="5" fill="'+color+'"/>';
 for(let j=0;j<=(a==end?0:3);j++)s+='<text x="'+(48+478*j/3)+'" y="218" fill="#bbc5d6" font-size="14" text-anchor="'+(j==3?'end':j?'middle':'start')+'">'+new Date(a+(end-a)*j/3).toISOString().slice(11,16)+'</text>';
 el('chart').innerHTML=s;put('caption',data.length+' readings · Every 5 minutes and on startup');
}
function render(csv){
 rows=csv.trim().split('\n').slice(1).map(s=>s.split(',')).filter(r=>r.length==4);
 for(let k of [2,3]){
 const v=rows.filter(r=>r[0].startsWith(date)&&r[1]=='sample'&&r[k]).map(r=>+r[k]);
 put('r'+k,v.length?'Today  '+Math.min(...v).toFixed(1)+' – '+Math.max(...v).toFixed(1):'Waiting for samples')
 }
 let events=rows.filter(r=>r[1]=='sound').map(r=>r[0]),today=events.filter(x=>x.startsWith(date));
 put('counts',today.length+' today · '+today.filter(x=>+x.slice(11,13)<6||+x.slice(11,13)>=23).length+' in night hours');
 let log=el('events');log.replaceChildren();
 for(const x of events.slice(-30).reverse()){
 let d=document.createElement('div'),t=document.createElement('span');d.className='line';t.textContent='●  Sound';d.append(t,x.startsWith(date)?x.slice(11):x);log.append(d)
 }
 if(!events.length)put('events','No events recorded');show(metric)
}
async function get(path){
 let r=await fetch(path,{cache:'no-store',signal:AbortSignal.timeout(7000)});if(!r.ok)throw Error();return r.text()
}
async function tick(){
 try{
 const [time,t,h,up,rev,disk,m,num,peak,limit,edges,ready]= (await get('/live')).trim().split(',');
 put('t',t?t+' °C':'—');put('h',h?h+' %':'—');put('m',up<8?'Learning':m=='Detected'?m:ready=='Busy'?'Busy':'Quiet');
 put('session',(num||0)+' events since restart'+(ready=='Busy'&&m!='Detected'?' · Waiting for quiet':''));put('clock',time.replace(' ','  ·  '));
 put('meta','Uptime '+Math.floor(up/3600)+'h '+Math.floor(up/60%60)+'m  ·  Storage '+disk);
 date=time.split(' ')[0];let next=date+'-'+rev;
 if(next!=key||+up<last){render(await get('/history.csv'));key=next}
 last=+up;put('state','● Live')
 }catch{put('state','Offline · last readings');key=''}
 setTimeout(tick,1800)
}
tick()
</script></html>)ROOM";




