// =======================================================================================================
// PB600 SOUND: Einstellseite für das WLAN des Moduls (wird nur ausgeliefert, solange das WLAN an ist)
// =======================================================================================================
#pragma once
static const char PB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>PB600 Sound</title>
<style>
*{box-sizing:border-box}body{margin:0;font:15px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;background:#0b0c12;color:#fff;-webkit-text-size-adjust:100%}
main{max-width:560px;margin:0 auto;padding:18px 14px 40px}
h1{font-size:26px;margin:4px 0 2px;letter-spacing:-.01em}.sub{color:#9aa0b4;font-size:13.5px;margin:0 0 16px}
.card{background:#151722;border:1px solid #262a3a;border-radius:16px;padding:16px;margin:0 0 14px}
h2{font-size:12px;letter-spacing:.12em;text-transform:uppercase;color:#8b91a7;margin:0 0 12px}
.row{display:grid;grid-template-columns:1fr auto;gap:2px 12px;align-items:center;margin:0 0 14px}
.row label{font-weight:600}.row small{grid-column:1/3;color:#8b91a7;font-size:12px;margin-top:-2px}
.val{font:600 14px ui-monospace,Menlo,monospace;min-width:58px;text-align:right}
input[type=range]{grid-column:1/3;width:100%;height:34px;accent-color:#ff2d78;margin:0}
.btns{display:flex;flex-wrap:wrap;gap:8px}
button{font:inherit;font-weight:600;border:1px solid #33384c;background:#1f2231;color:#fff;border-radius:999px;padding:10px 16px;cursor:pointer}
button.pri{background:#fff;color:#000;border-color:#fff}button.red{border-color:#ff453a;color:#ff8a80}
button:active{transform:scale(.97)}
.bar{height:10px;border-radius:6px;background:#23263a;overflow:hidden;margin:4px 0 10px}.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,#ff2d78,#7a5cff,#00c2ff)}
.live{display:grid;grid-template-columns:90px 1fr 70px;gap:0 10px;align-items:center;font-size:13.5px}
.live span:last-child{font:13px ui-monospace,Menlo,monospace;text-align:right;color:#c8cbe0}
.cal{display:grid;grid-template-columns:1fr auto auto;gap:8px 10px;align-items:center}
#msg{min-height:22px;font-size:14px;margin:10px 0 0;color:#6ee38f}#msg.err{color:#ff8a80}
.dirty{display:inline-block;font-size:12px;padding:3px 10px;border-radius:999px;background:#3a2a12;color:#ffcc66;margin-left:6px;vertical-align:middle}
.tst{display:grid;grid-template-columns:1fr auto;gap:2px 12px;align-items:center}.tst input{grid-column:1/3}
button.on{background:#ff2d78;border-color:#ff2d78}
.lang{float:right;font-size:13px}.lang a{color:#9aa0b4;margin-left:8px;text-decoration:none}.lang a.on{color:#fff;font-weight:700}
</style></head><body><main>
<div class="lang"><a href="#" data-l="de">DE</a><a href="#" data-l="en">EN</a></div>
<h1>PB600 Sound</h1><p class="sub" id="sub"></p>
<div class="card"><h2 data-t="live"></h2>
<div class="live"><span data-t="thr"></span><div class="bar"><i id="bThr"></i></div><span id="vThr">–</span>
<span data-t="lrpm"></span><div class="bar"><i id="bRpm"></i></div><span id="vRpm">–</span></div>
<div style="font-size:13.5px;color:#9aa0b4"><span data-t="eng"></span> <b id="vRun" style="color:#fff">–</b></div></div>
<div class="card"><h2 data-t="test"></h2><p class="sub" data-t="testt" style="margin-top:-6px"></p>
<div class="tst"><label data-t="tgas" style="font-weight:600"></label><span class="val" id="vtg">0 %</span><input type="range" id="tg" min="-100" max="100" value="0"></div>
<div class="btns"><button id="teng" data-t="teng"></button><button id="thorn" data-t="thorn"></button><button onclick="tzero()" data-t="tzero"></button><button class="red" onclick="tstop()" data-t="tend"></button></div></div>
<div class="card"><h2 data-t="vol"></h2><div id="vols"></div></div>
<div class="card"><h2 data-t="motor"></h2><div id="mot"></div></div>
<div class="card"><h2 data-t="calh"></h2><p class="sub" data-t="calt" style="margin-top:-6px"></p>
<div class="cal"><span data-t="fwd"></span><b class="val" id="vfwd">–</b><button onclick="q('C F')" data-t="take"></button>
<span data-t="rev"></span><b class="val" id="vrev">–</b><button onclick="q('C R')" data-t="take"></button></div></div>
<div class="card"><div class="btns"><button class="pri" onclick="save()" data-t="save"></button><button onclick="q('R')" data-t="load"></button><button onclick="q('D')" data-t="def"></button></div>
<p id="msg"></p></div>
<div class="card"><h2 data-t="wifi"></h2><p class="sub" data-t="wifit" style="margin-top:-6px"></p><button class="red" onclick="off()" data-t="off"></button></div>
<p class="sub" style="text-align:center" id="fw"></p>
</main><script>
var T={de:{sub:'Einstellungen über das WLAN des Moduls. Jede Änderung ist sofort zu hören.',live:'Live vom Empfänger',thr:'Gas',lrpm:'Drehzahl',eng:'Motor:',on:'läuft',offs:'aus',vol:'Lautstärke',motor:'Motor',calh:'Gas-Endpunkte',calt:'RT bzw. LT ganz durchziehen, halten und „Übernehmen“ tippen.',fwd:'Vollgas vorwärts',rev:'Vollgas rückwärts',take:'Übernehmen',save:'Im Modul speichern',load:'Gespeichertes laden',def:'Werkseinstellungen',saved:'Im Modul gespeichert.',savefail:'Speichern hat nicht geklappt.',unsaved:'nicht gespeichert',wifi:'WLAN',wifit:'Schaltet sich nach 10 Minuten ohne Zugriff selbst ab. Wieder einschalten: 5× hupen (LB + linker Stick hoch). Ohne Empfänger geht es 8 s nach dem Einschalten von selbst an.',off:'WLAN ausschalten',test:'Test ohne Empfänger',testt:'Für die Werkbank: Gas, Motor und Hupe von hier aus steuern. Der Test endet von selbst, sobald diese Seite zu ist.',tgas:'Gas',teng:'Motor an / aus',thorn:'Hupe (halten)',tzero:'Gas 0',tend:'Test beenden',offd:'WLAN ist aus. Du kannst diese Seite schließen.',calerr:'Kein gültiges Gassignal. Menu gedrückt?',lost:'Keine Verbindung zum Modul.',
master:['Gesamt','über 100 % wird es lauter, kann aber verzerren'],idle:['Motor im Leerlauf'],full:['Motor bei Vollgas'],start:['Anlassen'],stop:['Abstellen'],horn:['Hupe'],beep:['Rückfahrpieper'],rpm:['Höchste Drehzahl','100 % = Tonhöhe bleibt gleich'],rise:['Hochdrehen','1 = träge, 10 = sofort'],fall:['Drehzahl abfallen','1 = langsam, 20 = sofort']},
en:{sub:'Settings over the module\'s Wi-Fi. Every change can be heard right away.',live:'Live from the receiver',thr:'Throttle',lrpm:'rpm',eng:'Engine:',on:'running',offs:'off',vol:'Volume',motor:'Engine',calh:'Throttle end points',calt:'Pull RT or LT fully, hold and tap "Take".',fwd:'Full throttle forward',rev:'Full throttle reverse',take:'Take',save:'Save to module',load:'Load saved',def:'Factory settings',saved:'Saved to the module.',savefail:'Saving failed.',unsaved:'not saved',wifi:'Wi-Fi',wifit:'Switches itself off after 10 minutes without access. To switch on again: sound the horn 5 times (LB + left stick up). Without a receiver it switches on by itself 8 s after power-up.',off:'Switch Wi-Fi off',test:'Test without receiver',testt:'For the workbench: control throttle, engine and horn from here. The test ends by itself as soon as this page is closed.',tgas:'Throttle',teng:'Engine on / off',thorn:'Horn (hold)',tzero:'Throttle 0',tend:'End test',offd:'Wi-Fi is off. You can close this page.',calerr:'No valid throttle signal. Menu pressed?',lost:'No connection to the module.',
master:['Master','above 100 % gets louder but may distort'],idle:['Engine at idle'],full:['Engine at full throttle'],start:['Start'],stop:['Shutdown'],horn:['Horn'],beep:['Reversing beep'],rpm:['Maximum rpm','100 % = pitch stays the same'],rise:['Rev up','1 = sluggish, 10 = instant'],fall:['Rev down','1 = slow, 20 = instant']}};
var L=(localStorage.pbl||navigator.language||'de').slice(0,2)=='de'?'de':'en',t=function(k){return T[L][k]},C=null,dirty=false,tm={};
function $(i){return document.getElementById(i)}
function msg(s,e){var m=$('msg');m.textContent=s||'';m.className=e?'err':''}
function setDirty(d){dirty=d;var h=document.querySelector('[data-t=save]');h.innerHTML=t('save')+(d?' <span class="dirty">'+t('unsaved')+'</span>':'')}
function q(c){return fetch('/c?q='+encodeURIComponent(c)).then(function(r){return r.text()}).then(function(x){handle(x,c);return x}).catch(function(){msg(t('lost'),1)})}
function handle(x,c){x.split('\n').forEach(function(l){
 if(l.indexOf('PB:CFG ')==0){C=JSON.parse(l.slice(7));build();if(c=='R'||c=='?')setDirty(false);else if(c!='live')setDirty(true)}
 else if(l.indexOf('PB:SAVED')==0){setDirty(false);msg(t('saved'))}
 else if(l.indexOf('PB:ERR save')==0)msg(t('savefail'),1)
 else if(l.indexOf('PB:ERR cal')==0)msg(t('calerr'),1)})}
function unit(k){return k=='rise'||k=='fall'?'':(k=='fwd'||k=='rev'?' µs':' %')}
function slider(k){var v=C[k],d=document.createElement('div');d.className='row';var n=T[L][k];
 d.innerHTML='<label>'+n[0]+'</label><span class="val" id="v_'+k+'">'+v[0]+unit(k)+'</span><input type="range" min="'+v[1]+'" max="'+v[2]+'" value="'+v[0]+'" id="s_'+k+'">'+(n[1]?'<small>'+n[1]+'</small>':'');
 var s=d.querySelector('input');s.oninput=function(){$('v_'+k).textContent=s.value+unit(k);setDirty(true);clearTimeout(tm[k]);tm[k]=setTimeout(function(){fetch('/c?q='+encodeURIComponent('S '+k+' '+s.value))},120)};return d}
function build(){var a=$('vols'),b=$('mot');a.innerHTML='';b.innerHTML='';
 ['master','idle','full','start','stop','horn','beep'].forEach(function(k){a.appendChild(slider(k))});
 ['rpm','rise','fall'].forEach(function(k){b.appendChild(slider(k))});
 $('vfwd').textContent=C.fwd[0]+' µs';$('vrev').textContent=C.rev[0]+' µs';$('fw').textContent='Firmware '+C.fw}
function save(){msg('…');q('W')}
function off(){fetch('/c?q=off').then(function(){document.querySelector('main').innerHTML='<h1>PB600 Sound</h1><p class="sub">'+t('offd')+'</p>'})}
function live(){fetch('/c?q=live').then(function(r){return r.json()}).then(function(j){
 $('bThr').style.width=Math.min(100,j.t/5)+'%';$('vThr').textContent=j.thr+' µs';
 $('bRpm').style.width=Math.min(100,j.rpm/5)+'%';$('vRpm').textContent=Math.round(j.rpm/5)+' %';$('vRun').textContent=j.run?t('on'):t('offs')
}).catch(function(){}).then(function(){setTimeout(live,400)})}
function lang(){document.querySelectorAll('[data-t]').forEach(function(e){e.textContent=t(e.dataset.t)});$('sub').textContent=t('sub');
 document.querySelectorAll('.lang a').forEach(function(a){a.className=a.dataset.l==L?'on':'';a.onclick=function(ev){ev.preventDefault();L=a.dataset.l;try{localStorage.pbl=L}catch(e){}lang();if(C)build();setDirty(dirty)}});document.documentElement.lang=L}

var TS=null,tThr=1500,tFn=1500,tFnT=null;
function tsend(){fetch('/c?q='+encodeURIComponent('T '+tThr+' '+tFn)).catch(function(){})}
function tstart(){if(!TS){TS=setInterval(tsend,400)}tsend()}
function tstop(){clearInterval(TS);TS=null;clearTimeout(tFnT);tThr=tFn=1500;$('tg').value=0;$('vtg').textContent='0 %';fetch('/c?q=T0')}
function tus(v){if(!C)return 1500;return Math.round(v>=0?1500+v/100*(C.fwd[0]-1500):1500+(-v)/100*(C.rev[0]-1500))}
function tzero(){$('tg').value=0;$('vtg').textContent='0 %';tThr=1500;tstart()}
$('tg').oninput=function(){var v=+$('tg').value;$('vtg').textContent=v+' %';tThr=tus(v);tstart()};
$('teng').onclick=function(){clearTimeout(tFnT);tFn=1000;tstart();tFnT=setTimeout(function(){tFn=1500;tsend()},1300)};
var hb=$('thorn');function hon(e){e.preventDefault();clearTimeout(tFnT);tFn=2000;hb.className='on';tstart()}function hoff(){if(tFn==2000){tFn=1500;hb.className='';tsend()}}
hb.addEventListener('pointerdown',hon);hb.addEventListener('pointerup',hoff);hb.addEventListener('pointerleave',hoff);hb.addEventListener('pointercancel',hoff);
lang();q('?');live();
</script></body></html>)HTML";
