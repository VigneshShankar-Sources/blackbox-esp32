#pragma once
const char ROOM_PAGE[] PROGMEM=R"TWIN(<!doctype html>
<html lang="en"><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1">
<title>BLACKBOX · Room replay</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0e1118;color:#f4f6fc;font:15px system-ui;font-variant-numeric:tabular-nums}
main{max-width:1120px;margin:auto;padding:22px 4%}header,nav,.row{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:10px}
header{margin-bottom:22px}strong{letter-spacing:3px}a,button{color:inherit;font:inherit;text-decoration:none;border:1px solid #41485d;padding:10px 15px;border-radius:12px;background:#1b2030;cursor:pointer}button:hover,a:hover{border-color:#aafb86}
#go{background:#b6fc79;color:#122218;font-weight:700}small,p{color:#b1bed4}p{line-height:1.55;font-size:14px}
section{border:1px solid #30394d;border-radius:24px;overflow:hidden;background:#171d29}
.scene{display:grid;grid-template-columns:minmax(0,1.85fr) minmax(245px,1fr);align-items:center;background:radial-gradient(ellipse at 30% 70%,#283958,#101725 69%)}
aside{padding:20px 25px}canvas{width:100%;display:block;touch-action:pan-y;cursor:ew-resize}
h1{font-size:clamp(26px,4vw,40px);margin:12px 0 4px;letter-spacing:-1px}b{font-size:25px;letter-spacing:-1px}
#mode{color:#b6fc79;letter-spacing:2px;font-size:12px;font-weight:bold}
.row{border-top:1px solid #ffffff21;padding:13px 0}article{padding:20px 25px}input{width:100%;accent-color:#b6fc79;margin:16px 0}button:disabled{opacity:.45}
#t{color:#ffbd89}#h{color:#8ed3ff}#s{font-size:17px;letter-spacing:0}#link{font-size:12px;color:#acc1dc}
@media(max-width:700px){.scene{display:block}aside{padding:0 18px 10px}article{padding:15px}canvas{max-height:330px;object-fit:contain}h1{margin:3px 0}.row{padding:6px 0}button{font-size:14px;padding:9px}header{margin-bottom:10px}}
</style><main><header><strong>BLACKBOX</strong><a href="/">‹ Overview</a></header>
<section><div class="scene"><canvas id="c" width="1100" height="810" aria-label="Illustrated bedroom. Drag horizontally to orbit the sensor."></canvas>
<aside><div id="mode">CONNECTING</div><h1>Room replay</h1><p id="when">Loading readings…</p>
<div class="row">Temperature<b id="t">—</b></div><div class="row">Humidity<b id="h">—</b></div><div class="row">Sound<b id="s">—</b></div>
<p id="note">Drag the room to rotate it.</p></aside></div>
<article><nav><button id="filter" onclick="cmd('M')">All readings</button><span id="link">Connecting</span><button id="go" onclick="cmd('L')">Go live</button></nav>
<input id="seek" aria-label="Travel through readings" type="range" min="0" max="1" value="1" oninput="selectAt(+this.value)">
<nav><button onclick="cmd('&lt;')">← Earlier</button><small id="counter"></small><button onclick="cmd('&gt;')">Later →</button></nav>
</article></section>
<p>Turn the dial to step through saved readings. Press to switch between all readings and sound events. Hold for one second to return live.</p>
<p>Drag the room to change the viewing angle. The light shifts from cool to warm with temperature. Rings mark a sound at the sensor. The room is illustrative. Each step is a saved record, so time gaps vary.</p></main>
<script>
const $=id=>document.getElementById(id),put=(id,v)=>$(id).textContent=v;
let rows=[],list=[],selected=null,soundOnly=false,live=[],boot='',seq=0,rev='',offline=true,ping=0,angle=.72,heat='#ffb68b',seen='';
function syncList(){
 list=rows.filter(r=>!soundOnly||r[1]=='sound');
 if(selected&&!list.includes(selected))selected=list.filter(r=>r[0]<=selected[0]).at(-1)||list[0]||null;
}
function selectAt(i){selected=i>=list.length?null:list[Math.max(0,i)]||null;display()}
function cmd(k){
 if(k=='L'){selected=null;display();return}
 if(k=='M'){soundOnly=!soundOnly;syncList();display();return}
 selectAt((selected?list.indexOf(selected):list.length)+(k=='<'?-1:1))
}
function display(){
 const r=selected||[live[0],live[6],live[1],live[2]],sound=r[1]=='sound'||r[1]=='Detected';
 const tag=selected?r[0]+'event':'live'+live[7];
 if(sound&&tag!==seen)ping=performance.now()+2200;else if(!sound)ping=0;
 seen=tag;
 put('mode',selected?'REPLAY':offline?'OFFLINE':'● LIVE');
 put('when',r[0]||'Waiting for data');put('t',r[2]?r[2]+' °C':'—');put('h',r[3]?r[3]+' %':'—');
 put('s',sound?'Detected':selected?'Sample':live[11]=='Busy'?'Busy':live[6]||'—');
 put('filter',soundOnly?'Sound events':'All readings');
 put('counter',list.length?(selected?list.indexOf(selected)+1+' / '+list.length:list.length+' saved'):'No records');
 put('note',selected?'Historical snapshot · '+(sound?'Sound trigger':'Scheduled reading'):'Sensor on the desk · '+(live[7]||0)+' events since restart');
 $('seek').max=list.length;$('seek').value=selected?list.indexOf(selected):list.length;
 heat=r[2]?'hsl('+Math.max(16,Math.min(210,210-(+r[2]-21)*14))+',85%,72%)':'#b7bdd1';draw();
}
async function get(path){const res=await fetch(path,{cache:'no-store',signal:AbortSignal.timeout(6000)});if(!res.ok)throw Error();return res.text()}
async function poll(){
 try{
 let [id,n,keys]=(await get('/dial')).trim().split(',');n=+n;
 if(id!==boot){boot=id;seq=n;rev='';selected=null}
 if(!live.length||Date.now()-last>1600||!rev){
 live=(await get('/live')).trim().split(',');
 if(rev!==live[4]){
 let old=selected;
 rows=(await get('/history.csv')).trim().split('\n').slice(1).map(s=>s.split(',')).filter(r=>r.length==4&&/^20/.test(r[0]));
 selected=old?rows.find(r=>r.join()==old.join())||old:null;syncList();rev=live[4]
 }
 last=Date.now()
 }
 offline=false;
 if(n>seq)for(const ch of keys.slice(seq-n))cmd(ch);
 seq=n;put('link','Dial · '+seq+' inputs');display()
 }catch{offline=true;put('link','Offline · last readings');display()}
 setTimeout(poll,document.hidden?2000:350)
}
let last=0;
const c=$('c'),g=c.getContext('2d');g.scale(2,2);
let start;
c.onpointerdown=e=>{start=[e.clientX,angle];c.setPointerCapture(e.pointerId)};
c.onpointermove=e=>{if(start){angle=Math.max(.37,Math.min(1.14,start[1]+(e.clientX-start[0])*.004));draw()}};
c.onpointerup=c.onpointercancel=()=>start=null;
function draw(){
 const co=Math.cos(angle),si=Math.sin(angle),P=(x,y,z)=>[275+48*((x-3.5)*co-(y-3)*si),257+23*((x-3.5)*si+(y-3)*co)-43*z];
 g.clearRect(0,0,550,405);
 function poly(v,col){g.beginPath();v.forEach((p,i)=>g[i?'lineTo':'moveTo'](...P(...p)));g.closePath();g.fillStyle=col;g.fill()}
 function box(x,y,z,w,d,h,col){
 const X=x+w,Y=y+d,Z=z+h;
 for(let [v,shade] of [[[[x,Y,z],[X,Y,z],[X,Y,Z],[x,Y,Z]],.27],[[[X,y,z],[X,Y,z],[X,Y,Z],[X,y,Z]],.44],[[[x,y,Z],[X,y,Z],[X,Y,Z],[x,Y,Z]],0]]){
 poly(v,col);if(shade)poly(v,'rgba(5,10,38,'+shade+')')
 }}
 box(0,0,-.3,7,6,.3,'#475574');
 for(let i=0;i<12;i++)box(0,i*.5,0,7,.485,.02,i%2?'#71819c':'#7788a3');
 box(-.12,0,0,.12,6,3.5,'#788fbc');box(0,-.12,0,7,.12,3.5,'#5b6e94');
 box(.03,1,1.35,.07,3.35,1.83,'#ccedff');
 for(let i=0;i<3;i++)box(.11,1.1+i*1.07,1.46,.04,.97,1.57,'#6bc7f0');
 box(.18,1,1.35,.05,3.35,.09,'#dbf4ff');
 box(4,.02,1.68,2.2,.08,1.42,'#d4dcff');box(4.1,.11,1.78,2,.07,1.22,'#262951');
 box(4.42,.19,1.95,.48,.03,.65,heat);box(5.1,.19,2.22,.7,.03,.54,'#8492fc');
 box(2.25,2,.03,3.8,3.5,.035,'#354768');box(2.4,2.15,.07,3.5,3.2,.02,'#475b81');
 box(.35,.45,.03,2.4,4.4,.39,'#393854');box(.35,.45,.42,2.4,4.4,.3,'#dce7fd');
 box(.45,.55,.72,2.2,.88,.22,'#ffffff');box(.34,1.63,.72,2.42,3.23,.18,'#7b8fe9');box(.32,1.63,.9,2.46,.44,.09,'#acc5ff');
 for(let x of [3.84,6.55])for(let y of [.4,1.56])box(x,y,.02,.13,.13,1.1,'#222d48');
 box(3.65,.28,1.12,3.15,1.6,.14,'#eaba94');box(5.45,.63,1.26,.19,.2,.57,'#24283d');
 box(4.65,.52,1.56,1.86,.14,1.06,'#131d32');box(4.73,.67,1.63,1.7,.04,.9,heat);
 box(4.93,1.16,1.26,1.24,.44,.07,'#475269');box(3.93,1.14,1.26,.53,.43,.32,'#142139');
 box(4,1.2,1.58,.38,.3,.04,'#b6fc79');
 box(5.1,2.35,.1,.2,.2,.6,'#172642');box(4.65,2,.7,1.15,1,.22,'#303c59');box(4.65,2.9,.9,1.15,.18,1,'#434f79');
 box(5.83,4.55,.03,.78,.78,.75,'#ffd5aa');
 for(let j=0;j<6;j++)box(6+.22*Math.sin(j*2),4.85+.23*Math.cos(j*2),.78,.32,.32,.8+.4*Math.sin(j*5),'#69cfaa');
 const [x,y]=P(4.2,1.35,1.68),glow=g.createRadialGradient(x,y,1,x,y,66);glow.addColorStop(0,heat);glow.addColorStop(1,'transparent');g.globalAlpha=.35;g.fillStyle=glow;g.fillRect(x-66,y-66,132,132);g.globalAlpha=1;
 if(ping>performance.now())for(let i=0;i<3;i++){let q=((ping-performance.now()+i*400)%1200)/1200;g.strokeStyle='rgba(190,255,135,'+q+')';g.lineWidth=2;g.beginPath();g.ellipse(x,y,8+65*(1-q),5+31*(1-q),0,0,Math.PI*2);g.stroke()}
}
setInterval(()=>{if(ping){if(ping<performance.now())ping=0;draw()}},50);draw();poll()
</script></html>)TWIN";
