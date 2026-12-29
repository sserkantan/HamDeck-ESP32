// =====================================================================================================
// MODÜL: Web yönetim paneli ve Web OTA (HOME > SETTINGS > WIFI > WEB)
// Sayfanın kendisi (WEB_PAGE), HTTP sunucusu, ayar okuma / yazma, yedek, ADIF, SSTV ve röle yüklemeleri,
// yazılım güncelleme. Ana dosyadan ayrıldı (5.21); kod değişmedi.
// =====================================================================================================

static const char WEB_PAGE[] PROGMEM =
  "<!doctype html><html lang=en><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>HamDeck ESP32</title>\n"
  "<style>\n"
  "body{background:#000;color:#3f6;font:15px monospace;padding:12px;max-width:760px;margin:auto}\n"
  "h1{font-size:18px;border-bottom:1px solid #063;padding-bottom:6px}\n"
  "h2{font-size:15px;color:#ff0;margin:20px 0 4px}\n"
  "input,select{background:#010;color:#ff0;border:1px solid #063;font:15px monospace;padding:6px;box-sizing:border-box;width:100%}\n"
  "label{display:block;color:#3a5;font-size:12px;margin-top:6px}\n"
  ".r{display:flex;gap:6px}.r>div{flex:1;min-width:0}.w{flex-wrap:wrap}.w>div{min-width:80px}\n"
  "button{background:#010;color:#3f6;border:1px solid #3f6;font:15px monospace;padding:10px 14px;margin:10px 6px 0 0}\n"
  "#m{color:#ff0;min-height:20px;margin:12px 0}\n"
  "small{color:#285}\n"
  "table{border-collapse:collapse;width:100%;font-size:13px;margin-top:10px}td{border-bottom:1px solid #032;padding:3px 4px}\n"
  "pre{background:#010;border:1px solid #042;padding:8px;overflow:auto;font-size:12px;color:#9fc}\n"
  "</style></head><body>\n"
  "<h1>HamDeck ESP32 - web setup</h1>\n"
  "<div id=L><label>PIN shown on the device screen</label><input id=pin inputmode=numeric maxlength=6 autocomplete=off><button onclick='login()'>SIGN IN</button></div>\n"
  "<div id=A style='display:none'></div><div id=m></div>\n"
  "<script>\n"
  "var T='',C=null,D=null;\n"
  "function tk(k){if(D[k]!=null)return D[k];var n=[],i=0,a,b,q=k.replace(/\\d+(\\.\\d+)?/g,function(x){n.push(x);return '#'});if(n.length&&D[q]!=null)return D[q].replace(/#/g,function(){return n[i++]});i=k.indexOf(': ');if(i<1)return null;a=tk(k.slice(0,i));b=tk(k.slice(i+2));return a==null&&b==null?null:(a==null?k.slice(0,i):a)+': '+(b==null?k.slice(i+2):b)}\n"
  "function tt(s){if(!D||!s)return s;var k=s.trim(),r=k?tk(k):null;return r==null?s:s.replace(k,function(){return r})}\n"
  "function trAll(e){if(e.nodeType==3){var p=e.parentNode,r;if(p&&!/^(TD|PRE|SCRIPT|STYLE)$/.test(p.nodeName)&&p.className!='d'){r=tt(e.data);if(r!=e.data)e.data=r}}else for(var c=e.firstChild;c;c=c.nextSibling)trAll(c)}\n"
  "function lang(d){D=d;document.documentElement.lang='tr';document.title='HamDeck ESP32';trAll(document.body);new MutationObserver(function(l){l.forEach(function(m){if(m.type=='characterData')trAll(m.target);else m.addedNodes.forEach(trAll)})}).observe(document.body,{childList:true,subtree:true,characterData:true})}\n"
  "function ask(s){return confirm(tt(s))}\n"
  "var TZP=[['UTC+3 (Turkey)','<+03>-3'],['UTC (GMT)','UTC0'],['CET/CEST (Europe)','CET-1CEST,M3.5.0,M10.5.0/3'],['GMT/BST (UK)','GMT0BST,M3.5.0/1,M10.5.0'],['EST/EDT (US East)','EST5EDT,M3.2.0,M11.1.0'],['CST/CDT (US Central)','CST6CDT,M3.2.0,M11.1.0'],['MST/MDT (US Mountain)','MST7MDT,M3.2.0,M11.1.0'],['PST/PDT (US Pacific)','PST8PDT,M3.2.0,M11.1.0'],['JST (Japan)','JST-9'],['AEST/AEDT (Australia)','AEST-10AEDT,M10.1.0,M4.1.0/3']];\n"
  "function $(i){return document.getElementById(i)}\n"
  "function msg(s){$('m').textContent=s}\n"
  "function gone(){msg('Device not reachable. Is the WEB SETUP page still open on its screen?')}\n"
  "function api(p,o){o=o||{};o.headers=Object.assign({'X-Token':T},o.headers||{});return fetch(p,o).then(function(r){return r.json()})}\n"
  "function login(){fetch('/api/login',{method:'POST',body:$('pin').value}).then(function(r){return r.json()}).then(function(j){if(!j.ok){msg(j.error);return}T=j.token;msg('');load()}).catch(gone)}\n"
  "function load(){api('/api/config').then(function(j){if(j.ok===false){msg(j.error);return}C=j;draw()}).catch(gone)}\n"
  "function esc(s){return String(s==null?'':s).replace(/&/g,'&amp;').replace(/'/g,'&#39;').replace(/</g,'&lt;')}\n"
  "function inp(id,label,val,max){return '<label>'+label+'</label><input id='+id+' maxlength='+max+\" value='\"+esc(val)+\"'>\"}\n"
  "function sel(id,label,opts,val){var s='<label>'+label+'</label><select id='+id+'>',i;for(i=0;i<opts.length;i++)s+='<option value='+i+(i==val?' selected':'')+'>'+opts[i]+'</option>';return s+'</select>'}\n"
  "function tzPick(){var idx=+$('tzp').value;if(idx>=0&&idx<TZP.length)$('tz').value=TZP[idx][1]}\n"
  "function draw(){var h='',i,S=C.sound,G=C.log,TN=['off','double','single','triple'],OO=['off','on'];\n"
  "h+='<h2>LOCATION</h2>'+inp('ln','name',C.location.name,16)+'<div class=r><div>'+inp('la','latitude (south is negative)',C.location.lat,12)+'</div><div>'+inp('lo','longitude (west is negative)',C.location.lon,12)+'</div></div>';\n"
  "h+='<h2>TIMEZONE / DST</h2><div class=r><div><label>preset</label><select id=tzp onchange=tzPick()><option value=-1>(custom)</option>';\n"
  "for(i=0;i<TZP.length;i++)h+='<option value='+i+(C.timezone===TZP[i][1]?' selected':'')+'>'+TZP[i][0]+'</option>';\n"
  "h+='</select></div><div>'+inp('tz','POSIX TZ string',C.timezone||'<+03>-3',39)+'</div></div>';\n"
  "h+='<h2>CALLSIGN</h2>'+inp('cs','your own callsign, e.g. TA1ABC or TA1ABC-7',C.callsign,9);\n"
  "h+='<h2>RADAR (ADS-B)</h2>'+inp('alu','local dump1090 / readsb URL (optional, e.g. http://192.168.1.50/data/aircraft.json)',C.radar?C.radar.localUrl||'':'',95);\n"
  "h+='<h2>SATELLITES</h2>'+sel('sdop','Doppler table step',['5 kHz','2.5 kHz','1 kHz','LINEAR (100 Hz)'],C.sat&&C.sat.dopStepIdx!=null?C.sat.dopStepIdx:0)+'<small>Up to 2 custom NORAD CATNR slots (leave CATNR empty to disable; frequencies in kHz).</small>';\n"
  "for(i=0;i<2;i++){var cs=(C.sat&&C.sat.custom&&C.sat.custom[i])||{};h+='<div class=r><div>'+inp('sc'+i,'custom '+(i+1)+' NORAD CATNR',cs.catnr||'',6)+'</div><div>'+inp('sn'+i,'name (7 ch)',cs.name||'',7)+'</div><div>'+inp('sd'+i,'down kHz',cs.downKHz||'',7)+'</div><div>'+inp('su'+i,'up kHz',cs.upKHz||'',7)+'</div><div>'+inp('st'+i,'CTCSS Hz',cs.toneHz||'',5)+'</div></div>'}\n"
  "h+='<h2>APRS SERVER &amp; BEACON</h2><div class=r><div>'+inp('asrv','APRS-IS server',C.aprs?C.aprs.server:'rotate.aprs2.net',47)+'</div><div>'+inp('aprt','port',C.aprs?C.aprs.port:14580,5)+'</div></div>'+inp('bc','beacon comment',C.beacon.comment,36)+inp('bs','beacon status (empty: not sent)',C.beacon.status,40);\n"
  "h+='<h2>APRS QUICK RECIPIENTS</h2><small>The prefix is put in front of every message to that station; keep its trailing space.</small>';\n"
  "for(i=0;i<C.quickTo.length;i++)h+='<div class=r><div>'+inp('qc'+i,'callsign '+(i+1),C.quickTo[i].call,9)+'</div><div>'+inp('qp'+i,'prefix',C.quickTo[i].prefix,21)+'</div></div>';\n"
  "h+='<h2>APRS QUICK TEXTS</h2>';\n"
  "for(i=0;i<C.quickText.length;i++)h+=inp('qt'+i,'text '+(i+1),C.quickText[i],43);\n"
  "var F=C.friends||{alert:1,calls:[]};h+='<h2>APRS FRIEND ALERT</h2><small>A sound when one of these call signs is heard after 30 minutes of silence. TA1ABC = every SSID, TA1ABC-9 = only that one.</small>'+sel('fra','alert',['off','sound','silent (screen only)'],F.alert)+'<div class=\"r w\">';\n"
  "for(i=0;i<8;i++)h+='<div>'+inp('fr'+i,'call sign '+(i+1),F.calls[i]||'',9)+'</div>';\n"
  "h+='</div>';\n"
  "h+=\"<h2>DMR TALKGROUPS</h2><label><input type=checkbox id=dt style='width:auto'\"+(C.dmr.turkey?' checked':'')+'> all groups starting with 286 (Turkey)</label><div class=r>';\n"
  "for(i=0;i<C.dmr.groups.length;i++)h+='<div>'+inp('dg'+i,'group '+(i+1),C.dmr.groups[i]||'',8)+'</div>';\n"
  "h+='</div><h2>YOUR OWN REPEATERS</h2><small>Listen frequency in MHz (144-146 or 430-440), tone in Hz or empty. An empty name removes the row.</small>';\n"
  "for(i=0;i<C.repeaterSlots;i++){var r=C.repeaters[i]||{};h+='<div class=r><div>'+inp('rn'+i,'name '+(i+1),r.name,19)+'</div><div>'+inp('rf'+i,'MHz',r.rx,9)+'</div><div>'+inp('rt'+i,'tone',r.tone||'',5)+'</div></div>'}\n"
  "h+='<h2>CUSTOM REPEATER CSV</h2><small>Active list: '+(C.rptCustom?'custom uploaded CSV':'default list')+'. Upload a CSV (max 256 KB) with header starting with city,... and ,rx, column.</small><input type=file id=rptf accept=\".csv,text/csv\"><button onclick=rptUp()>UPLOAD CSV</button><button onclick=rptRst()>RESET DEFAULT</button>';\n"
  "h+='<h2>MESH (MQTT)</h2><div class=r><div>'+inp('mh','server',C.mesh.host,39)+'</div><div>'+inp('mport','port',C.mesh.port||1883,5)+'</div></div><label><input type=checkbox id=mtls style=width:auto onchange=\"if(this.checked&&v(\\'mport\\')==\\'1883\\')$(\\'mport\\').value=\\'8883\\';else if(!this.checked&&v(\\'mport\\')==\\'8883\\')$(\\'mport\\').value=\\'1883\\'\"'+(C.mesh.tls?' checked':'')+'> use TLS (usually port 8883)</label>'+inp('mu','user name (empty: anonymous broker)',C.mesh.user,31)+'<div class=r><div>'+inp('mr','root topic',C.mesh.root,23)+'</div><div>'+inp('mc','channel',C.mesh.channel,13)+'</div></div>'+'<p><small>Channel key (PSK) is set only on the device (HOME &gt; SETTINGS &gt; MESH): it is never shown, changed or exported here.</small></p>';\n"
  "h+='<h2>SOUND</h2><div class=r><div>'+sel('sv','volume',['muted',1,2,3,4,5,6],S.volume)+'</div><div>'+sel('sa','APRS message',TN,S.aprs)+'</div><div>'+sel('sm','MESH message',TN,S.mesh)+'</div></div><div class=r><div>'+sel('satalm','satellite alarm',OO,S.satellite?1:0)+'</div><div>'+sel('se','emergency alarm',['off','on','on, also in quiet hours'],S.emergency)+'</div></div><div class=r><div>'+sel('sk','key click',OO,S.click?1:0)+'</div><div>'+sel('sq','quiet hours',['off','22:00 - 07:00','23:00 - 07:00','00:00 - 08:00'],S.quiet)+'</div></div>';\n"
  "h+='<p><small>Saved WiFi networks: '+(C.wifi.length?'<span class=d>'+esc(C.wifi.join(', '))+'</span>':'<span>none</span>')+'<span>. Passwords (WiFi, MQTT, DMR) and the MESH channel key are never shown here, cannot be changed here and are not part of the backup (schema 2).</span></small></p>';\n"
  "h+=\"<button onclick='save()'>SAVE TO DEVICE</button><button onclick='bk()'>DOWNLOAD BACKUP</button><button onclick=\\\"$('f').click()\\\">RESTORE BACKUP</button><input type=file id=f style='display:none' onchange='rs(this)'>\";\n"
  "h+='<h2>LOGBOOK</h2><small>'+G.count+' of '+G.max+' contacts on the device. Times are UTC; a new contact gets the current time. These buttons act at once, without SAVE.</small><div class=r><div>'+inp('gc','callsign worked','',11)+'</div><div>'+inp('gf','MHz',G.lastFreq,10)+'</div><div>'+sel('gm','mode',G.modes,G.lastMode)+'</div></div><div class=r><div>'+inp('gs','RST sent','59',3)+'</div><div>'+inp('gr','RST received','59',3)+'</div><div>'+inp('gn','note','',24)+'</div></div>';\n"
  "h+=\"<button onclick='addq()'>ADD CONTACT</button><button onclick='adif()'>DOWNLOAD ADIF</button><button onclick='sstv()'>LAST SSTV PICTURE</button><button onclick='clr()'>CLEAR LOGBOOK</button>\";\n"
  "if(G.recent.length){h+='<table>';for(i=0;i<G.recent.length;i++){var q=G.recent[i];h+='<tr><td>'+esc(q.time)+'<td>'+esc(q.call)+'<td>'+esc(q.freq)+'<td>'+esc(q.mode)+'<td>'+esc(q.sent)+' / '+esc(q.rcvd)+'<td>'+esc(q.note)}h+='</table><small>The newest '+G.recent.length+'. The ADIF file has them all. Edit or delete a contact on the device.</small>'}\n"
  "h+='<h2>SSTV PICTURES</h2><div id=sstvgal>loading...</div>';\n"
  "h+='<h2>KEYER MEMORIES</h2><div id=kyd>loading...</div>';\n"
  "h+='<h2>RADIO RECORDINGS</h2><div id=rld>loading...</div>';\n"
  "h+='<h2>FIRMWARE UPDATE (OTA)</h2><small>Tap ARM OTA on the device screen first (armed for 120 s), then choose the compiled .bin file and upload.</small><input type=file id=otaf accept=\".bin\"><button onclick=otaUp()>UPLOAD FIRMWARE</button><div id=otap></div>';\n"
  "h+='<h2>SYSTEM DIAGNOSTICS</h2><button onclick=diagLoad()>REFRESH</button><pre id=diag>loading...</pre>';\n"
  "$('A').innerHTML=h;$('A').style.display='';$('L').style.display='none';ssLoad();kyLoad();rlLoad();diagLoad()}\n"
  "function v(i){return $(i).value.trim()}\n"
  "function num(i){var s=v(i).replace(',','.');return s===''?null:parseFloat(s)}\n"
  "function collect(){var i,o={schema:2,location:{name:v('ln'),lat:num('la'),lon:num('lo')},timezone:v('tz'),callsign:v('cs'),radar:{localUrl:v('alu')},sat:{dopStepIdx:+$('sdop').value,custom:[]},aprs:{server:v('asrv'),port:parseInt(v('aprt'))||14580},beacon:{comment:v('bc'),status:v('bs')},quickTo:[],quickText:[],dmr:{turkey:$('dt').checked,groups:[]},repeaters:[],mesh:{host:v('mh'),port:parseInt(v('mport'))||1883,tls:$('mtls').checked,user:v('mu'),root:v('mr'),channel:v('mc')},sound:{volume:+$('sv').value,aprs:+$('sa').value,mesh:+$('sm').value,satellite:$('satalm').value=='1',emergency:+$('se').value,click:$('sk').value=='1',quiet:+$('sq').value}};\n"
  "for(i=0;i<2;i++)o.sat.custom.push({catnr:parseInt(v('sc'+i))||0,name:v('sn'+i),downKHz:parseInt(v('sd'+i))||0,upKHz:parseInt(v('su'+i))||0,toneHz:num('st'+i)||0});\n"
  "for(i=0;i<C.quickTo.length;i++)o.quickTo.push({call:v('qc'+i),prefix:$('qp'+i).value});\n"
  "for(i=0;i<C.quickText.length;i++)o.quickText.push(v('qt'+i));\n"
  "o.friends={alert:+$('fra').value,calls:[]};for(i=0;i<8;i++)o.friends.calls.push(v('fr'+i));\n"
  "for(i=0;i<C.dmr.groups.length;i++)o.dmr.groups.push(parseInt(v('dg'+i))||0);\n"
  "for(i=0;i<C.repeaterSlots;i++){if(!v('rn'+i))continue;var old=C.repeaters[i]||{};o.repeaters.push({name:v('rn'+i),rx:num('rf'+i),tone:num('rt'+i)||0,lat:old.lat,lon:old.lon})}\n"
  "return o}\n"
  "function post(body,okText,ep){msg('saving...');api(ep||'/api/config',{method:'POST',body:body}).then(function(j){if(j.ok){msg(okText);load()}else msg('NOT saved: '+j.error)}).catch(gone)}\n"
  "function save(){post(JSON.stringify(collect()),'Saved to the device.','/api/config')}\n"
  "function act(p,body,okText){msg('working...');api(p,{method:'POST',body:body}).then(function(j){if(j.ok){msg(okText);load()}else msg('NOT done: '+j.error)}).catch(gone)}\n"
  "function addq(){act('/api/log',JSON.stringify({call:v('gc'),freq:num('gf'),mode:+$('gm').value,sent:v('gs'),rcvd:v('gr'),note:v('gn')}),'Contact added.')}\n"
  "function adif(){location='/api/log.adi?t='+T}\n"
  "function sstv(){location='/api/sstv.bmp?t='+T}\n"
  "function clr(){if(ask('Erase ALL contacts on the device? Download the ADIF file first.'))act('/api/log/clear','CLEAR','Logbook cleared.')}\n"
  "function bk(){location='/api/backup?t='+T}\n"
  "function rs(e){if(!e.files.length)return;var r=new FileReader();r.onload=function(){post(r.result,'Backup restored.','/api/restore')};r.readAsText(e.files[0]);e.value=''}\n"
  "function rptUp(){var f=$('rptf').files[0];if(!f){msg('Choose a CSV file first.');return}if(f.size>260000){msg('CSV too large (max 256 KB).');return}msg('uploading repeater CSV...');api('/api/repeaters/up',{method:'POST',body:f}).then(function(j){if(j.ok){msg('Custom repeaters loaded ('+j.count+' entries).');load()}else msg('CSV refused: '+j.error)}).catch(gone)}\n"
  "function rptRst(){if(ask('Remove custom repeater CSV and revert to default?'))act('/api/repeaters/reset','RESET','Reverted to default repeater list.')}\n"
  "function otaUp(){var f=$('otaf').files[0];if(!f){msg('Choose a firmware .bin file first.');return}if(!confirm(tt('Flash this firmware to the device?')+' '+f.name+' ('+f.size+')'))return;var x=new XMLHttpRequest();x.open('POST','/api/ota');x.setRequestHeader('X-Token',T);x.upload.onprogress=function(e){if(e.lengthComputable)$('otap').textContent='Uploading '+Math.round(e.loaded*100/e.total)+'%'};x.onload=function(){try{var j=JSON.parse(x.responseText);if(j.ok){$('otap').textContent='Update OK! Device rebooting...';msg('Firmware updated. Device is rebooting.')}else{$('otap').textContent='Error: '+j.error;msg('OTA failed: '+j.error)}}catch(e){msg('OTA error: '+x.status)}};x.onerror=gone;x.send(f)}\n"
  "function diagLoad(){api('/api/diag').then(function(j){$('diag').textContent=JSON.stringify(j,null,2)}).catch(function(){$('diag').textContent='unavailable'})}\n"
  "var S2=null;\n"
  "function ssLoad(){api('/api/sstv/list').then(function(j){if(j.ok===false){$('sstvgal').textContent=j.error;return}S2=j;ssDraw()}).catch(gone)}\n"
  "function ssDraw(){var j=S2,i,h='<small>Device: <span class=d>'+esc(j.tx)+'</span>. A send request is confirmed on the device: HAM TOOLS &gt; SSTV &gt; SEND &gt; START (the radio sends on VOX). Green: received, yellow: to send.</small>';\n"
  "h+='<div class=r><div>'+sel('ssm','mode for sending',j.modes,j.mode)+'</div><div>'+inp('ssn','name of an uploaded picture','',18)+'</div></div>';\n"
  "h+=\"<input type=file id=ssf accept='image/*'><button onclick='ssUp()'>UPLOAD PICTURE</button><button onclick='ssSend(-1)'>SEND CQ CARD</button><button onclick='ssSend(-2)'>SEND TEST BARS</button><canvas id=ssc width=320 height=256 style='display:none'></canvas><div>\";\n"
  "for(i=0;i<j.items.length;i++){var t=j.items[i];h+=\"<div style='display:inline-block;margin:6px;vertical-align:top;width:172px'><img src='/api/sstv/bmp?t=\"+T+'&id='+t.id+\"&th=1' width=160 height=128 style='image-rendering:pixelated;border:2px solid \"+(t.rx?'#3f6':'#fc0')+\"'><br><small class=d>\"+(t.rx?'RX ':'TX ')+esc(t.time)+' '+esc(t.mode)+'<br>'+esc(t.note)+(t.sent?tt(' - sent')+' '+t.sent:'')+\"</small><br><button onclick='ssSend(\"+t.id+\")'>SEND</button><button onclick='ssBmp(\"+t.id+\")'>BMP</button><button onclick='ssDel(\"+t.id+\")'>DEL</button></div>\"}\n"
  "$('sstvgal').innerHTML=h+'</div>'}\n"
  "function ssBmp(id){location='/api/sstv/bmp?t='+T+'&id='+id}\n"
  "function ssAct(p,b,ok){msg('working...');api(p,{method:'POST',body:b}).then(function(j){if(j.ok){msg(ok);ssLoad()}else msg('NOT done: '+j.error)}).catch(gone)}\n"
  "function ssSend(id){ssAct('/api/sstv/send?id='+id+'&mode='+$('ssm').value,'','Request sent. On the device open HAM TOOLS > SSTV > SEND and tap START.')}\n"
  "function ssDel(id){if(ask('Delete this picture on the device?'))ssAct('/api/sstv/del?id='+id,'','Picture deleted.')}\n"
  "function ssUp(){var f=$('ssf').files[0];if(!f){msg('Choose a picture first.');return}var im=new Image();im.onload=function(){var c=$('ssc'),x=c.getContext('2d'),k=Math.max(320/im.width,256/im.height),w=im.width*k,hh=im.height*k,i;x.fillStyle='#000';x.fillRect(0,0,320,256);x.drawImage(im,(320-w)/2,(256-hh)/2,w,hh);var d=x.getImageData(0,0,320,256).data,b=new Uint8Array(163840);for(i=0;i<81920;i++){var q=((d[4*i]&248)<<8)|((d[4*i+1]&252)<<3)|(d[4*i+2]>>3);b[2*i]=q&255;b[2*i+1]=q>>8}ssPart(b,0)};im.onerror=function(){msg('This picture cannot be read by the browser.')};im.src=URL.createObjectURL(f)}\n"
  "var KY=null;\n"
  "function kyLoad(){api('/api/keyer').then(function(j){if(j.ok===false){$('kyd').textContent=j.error;return}KY=j;kyDraw()}).catch(gone)}\n"
  "function kyDraw(){var j=KY,i,h='<small>HAM RADIO &gt; TOOLS &gt; KEYER on the device sends a memory through the speaker output (the radio sends on VOX). CW: A-Z 0-9 / ? . , = and prosigns in brackets, e.g. [AR]; an empty text restores the default built from your call sign. These buttons act at once, without SAVE.</small>'+inp('kyw','CW speed, WPM (5-40)',j.wpm,2);\n"
  "for(i=0;i<5;i++)h+=inp('kyt'+i,'CW memory '+(i+1)+(j.cw[i].custom?'':' (default)'),j.cw[i].text,60);\n"
  "h+='<button onclick=kySave()>SAVE CW MEMORIES</button><br><small>Voice: any audio file your browser can play; it is converted here to 16 kHz mono 8 bit and cut at '+Math.round(j.max/j.rate)+' s.</small>';\n"
  "for(i=0;i<5;i++)h+='<div class=r><div><label>voice memory '+(i+1)+': '+(j.voice[i]?(j.voice[i]/j.rate).toFixed(1)+' s on the device':'empty')+\"</label><input type=file id=kyf\"+i+\" accept='audio/*'></div><div><button onclick='kyUp(\"+i+\")'>UPLOAD</button>\"+(j.voice[i]?\"<button onclick='kyDel(\"+i+\")'>DELETE</button>\":'')+'</div></div>';\n"
  "$('kyd').innerHTML=h}\n"
  "var RL=null;\n"
  "function rlLoad(){api('/api/radio').then(function(j){if(j.ok===false){$('rld').textContent=j.error;return}RL=j;rlDraw()}).catch(gone)}\n"
  "function rlDraw(){var j=RL,i,h='<small>Conversations heard by the radio on the C6 board (HOME &gt; RADIO), newest first. Only the last ones still have sound; it is lost when the device is switched off, so download what you want to keep.</small><br><button onclick=rlLoad()>REFRESH</button><audio id=rla controls style=\"display:none;width:100%\"></audio>';\n"
  "if(!j.rows.length)h+='<p>nothing heard yet</p>';else{h+='<table>';for(i=0;i<j.rows.length;i++){var r=j.rows[i];h+='<tr><td>'+(r.t?new Date(r.t*1000).toLocaleString():'-')+'<td>'+(r.ch?'CH '+r.ch+' '+esc(r.name):'-')+'<td>'+(r.ds/10).toFixed(1)+' s<td>'+(r.id==null?'':'<button onclick=\"rlGet('+i+',0)\">PLAY</button><button onclick=\"rlGet('+i+',1)\">WAV</button>')}h+='</table>'}\n"
  "$('rld').innerHTML=h}\n"
  "function rlWav(u){var n=u.length-58,b=new ArrayBuffer(44+2*n),d=new DataView(b),i,s='RIFF....WAVEfmt ....................data....';for(i=0;i<44;i++)d.setUint8(i,s.charCodeAt(i));d.setUint32(4,36+2*n,true);d.setUint32(16,16,true);d.setUint16(20,1,true);d.setUint16(22,1,true);d.setUint32(24,8000,true);d.setUint32(28,16000,true);d.setUint16(32,2,true);d.setUint16(34,16,true);d.setUint32(40,2*n,true);for(i=0;i<n;i++){var c=~u[58+i]&255,x=((((c&15)<<3)+132)<<((c>>4)&7))-132;d.setInt16(44+2*i,c&128?-x:x,true)}return new Blob([b],{type:'audio/wav'})}\n"
  "function rlGet(i,save){var r=RL.rows[i];msg('loading...');fetch('/api/radio/wav?id='+r.id,{headers:{'X-Token':T}}).then(function(q){if(!q.ok)throw 0;return q.arrayBuffer()}).then(function(b){msg('');var o=URL.createObjectURL(rlWav(new Uint8Array(b,0,58+r.len)));if(save){var a=document.createElement('a'),t=r.t?new Date(r.t*1000-new Date().getTimezoneOffset()*60000).toISOString().slice(0,19).replace(/[:T]/g,'-'):'unknown';a.href=o;a.download='hamdeck-radio-'+t+(r.ch?'-ch'+r.ch:'')+'.wav';document.body.appendChild(a);a.click();a.remove()}else{var p=$('rla');p.style.display='';p.src=o;p.play()}}).catch(function(){msg('This recording is no longer on the device.');rlLoad()})}\n"
  "function kyPost(p,b){return api(p,{method:'POST',body:b})}\n"
  "function kySave(){msg('working...');var c=kyPost('/api/keyer/wpm?v='+encodeURIComponent(v('kyw')),''),bad='';function nx(i){if(i>=5){msg(bad?'NOT saved: '+bad:'CW memories saved.');kyLoad();return}kyPost('/api/keyer/cw?m='+i,v('kyt'+i)).then(function(j){if(!j.ok)bad='memory '+(i+1)+': '+j.error;nx(i+1)}).catch(gone)}c.then(function(j){if(!j.ok)bad=j.error;nx(0)}).catch(gone)}\n"
  "function kyDel(i){if(ask('Delete voice memory '+(i+1)+' on the device?'))kyPost('/api/keyer/del?m='+i,'').then(function(j){msg(j.ok?'Voice memory deleted.':'NOT deleted: '+j.error);kyLoad()}).catch(gone)}\n"
  "function kyUp(i){var f=$('kyf'+i).files[0];if(!f){msg('Choose an audio file first.');return}var AC=window.AudioContext||window.webkitAudioContext,OC=window.OfflineAudioContext||window.webkitOfflineAudioContext;if(!AC||!OC){msg('This browser cannot convert audio.');return}msg('converting...');var r=new FileReader();r.onload=function(){var ac=new AC();ac.decodeAudioData(r.result,function(buf){var n=Math.min(Math.ceil(buf.duration*KY.rate),KY.max),oc=new OC(1,n,KY.rate),s=oc.createBufferSource();s.buffer=buf;s.connect(oc.destination);s.start(0);oc.oncomplete=function(e){var d=e.renderedBuffer.getChannelData(0),b=new Uint8Array(n),k,pk=0;for(k=0;k<n;k++)if(Math.abs(d[k])>pk)pk=Math.abs(d[k]);var g=pk>0.01?0.95/pk:1;for(k=0;k<n;k++){var q=Math.round(d[k]*g*127)+128;b[k]=q<0?0:q>255?255:q}if(ac.close)ac.close();kyPart(i,b,0)};oc.startRendering()},function(){msg('NOT uploaded: the browser could not read this audio file.')})};r.readAsArrayBuffer(f)}\n"
  "function kyPart(i,b,o){if(o>=b.length){kyPost('/api/keyer/up?m='+i+'&done=1&len='+b.length,'').then(function(j){if(j.ok){msg('Voice memory '+(i+1)+' uploaded ('+(b.length/KY.rate).toFixed(1)+' s).');kyLoad()}else msg('NOT uploaded: '+j.error)}).catch(gone);return}msg('uploading '+Math.round(o*100/b.length)+'%');kyPost('/api/keyer/up?m='+i+'&off='+o,b.slice(o,o+8192)).then(function(j){if(j.ok)kyPart(i,b,o+8192);else msg('NOT uploaded: '+j.error)}).catch(gone)}\n"
  "function ssPart(b,o){if(o>=b.length){api('/api/sstv/up?done=1',{method:'POST',body:v('ssn')||'upload'}).then(function(j){if(j.ok){msg('Picture uploaded.');ssLoad()}else msg('NOT uploaded: '+j.error)}).catch(gone);return}msg('uploading '+Math.round(o*100/b.length)+'%');api('/api/sstv/up?off='+o,{method:'POST',body:b.slice(o,o+8192)}).then(function(j){if(j.ok)ssPart(b,o+8192);else msg('NOT uploaded: '+j.error)}).catch(gone)}\n"
  "</script>\n";
// Arayüz dili Türkçeyse WEB_PAGE'in ardından gönderilir: lang({"English":"Türkçe",...}). Sözlük: src/web_tr.h.
static const char WEB_PAGE_TR[] PROGMEM =
#include "src/web_tr.h"
;
static const char WEB_PAGE_END[] PROGMEM = "</body></html>\n";

// ============================================================================
// Web yönetim paneli (HOME > SETTINGS > WIFI > WEB)
// ============================================================================
// Yalnızca WEB SETUP sayfası açıkken çalışan küçük bir HTTP sunucusu: uzun metinleri telefondan ya da
// bilgisayardan girmek ve ayarları yedeklemek için. Ekranda gösterilen tek kullanımlık PIN ile girilir;
// beş yanlış denemede kilitlenir. Şifreler (WiFi, MQTT, DMR) panelde gösterilmez, değiştirilemez ve
// yedeğe girmez. Bağlantı şifresiz HTTP'dir; kendi ağınız içindir.
static WiFiServer webServer(80);
static uint16_t* sstvUpBuf = nullptr;                   // web yüklemesi: 320x256 RGB565 (PSRAM)
static size_t   sstvUpBytes = 0;
static bool     webOn = false, webLocked = false, webNoteDirty = false;
static char     webPin[8] = "", webToken[20] = "";
static int      webFails = 0;
static uint32_t webRequests = 0, webSaves = 0;
static char     webNote[64] = "";
static char*    webBuf = nullptr;                       // PSRAM: istek ve yanıt gövdesi
const size_t    WEB_BUF = 24576, WEB_BODY_MAX = 16384;

static bool webOtaArmed() {
  return otaArmedUntil != 0 && (int32_t)(otaArmedUntil - millis()) > 0;
}

static void webStop() {
  if (!webOn) return;
  webServer.end();
  webOn = false;
  webToken[0] = webPin[0] = 0;
  otaArmedUntil = 0;
  sstvUpBytes = 0;
  if (sstvUpBuf != nullptr) { free(sstvUpBuf); sstvUpBuf = nullptr; }
  if (webBuf != nullptr)    { free(webBuf);    webBuf = nullptr; }
  Serial.println("Web paneli: kapatildi");
}

static bool webStart() {
  if (webOn) return true;
  if (WiFi.status() != WL_CONNECTED) return false;
  if (webBuf == nullptr) webBuf = (char*)ps_malloc(WEB_BUF);
  if (webBuf == nullptr) return false;
  snprintf(webPin, sizeof(webPin), "%06lu", (unsigned long)(esp_random() % 1000000UL));
  webToken[0] = 0;
  webFails = 0;
  webLocked = false;
  otaArmedUntil = 0;
  webRequests = webSaves = 0;
  snprintf(webNote, sizeof(webNote), "waiting for a browser...");
  webServer.begin();
  webOn = true;
  Serial.printf("Web paneli: acildi, http://%s\n", WiFi.localIP().toString().c_str());      // (PIN seri porta yazılmaz)
  return true;
}

// Sorgu dizesinden bir değer ("id=5&th=1" içinde "id" -> "5"); yoksa ""
static const char* webQ(const char* qs, const char* key) {
  static char out[4][24];
  static int k = 0;
  char* o = out[k = (k + 1) & 3];
  o[0] = 0;
  const size_t kl = strlen(key);
  for (const char* p = qs; p && *p; ) {
    if (strncmp(p, key, kl) == 0 && p[kl] == '=') {
      size_t n = 0;
      for (const char* v = p + kl + 1; *v && *v != '&' && n < 23; v++) o[n++] = *v;
      o[n] = 0;
      return o;
    }
    p = strchr(p, '&');
    if (p) p++;
  }
  return o;
}

static void webSetNote(const char* text) {
  snprintf(webNote, sizeof(webNote), "%s", text);
  webNoteDirty = true;
}

// Kısmi TCP yazımlarını tamamlayarak tüm tamponu güvenle gönderir; GPS'i besler.
static bool webWriteAll(WiFiClient& c, const uint8_t* buf, size_t len) {
  size_t off = 0;
  uint32_t lastProg = millis();
  while (off < len) {
    if (!c.connected()) return false;
    const size_t chunk = (len - off > 1024) ? 1024 : (len - off);
    const size_t w = c.write(buf + off, chunk);
    if (w > 0) {
      off += w;
      lastProg = millis();
    } else {
      if (millis() - lastProg > 1500) return false;
      gpsService(millis());
      yield();
      delay(1);
    }
  }
  return true;
}

static void webSend(WiFiClient& c, int code, const char* ctype, const char* body, size_t len, const char* extra, bool headOnly) {
  char head[256];
  const char* reason = code == 200 ? "OK" : code == 400 ? "Bad Request" : code == 401 ? "Unauthorized" :
                       code == 403 ? "Forbidden" : code == 404 ? "Not Found" : code == 405 ? "Method Not Allowed" :
                       code == 409 ? "Conflict" : code == 413 ? "Payload Too Large" : code == 423 ? "Locked" :
                       code == 431 ? "Request Header Fields Too Large" : code == 507 ? "Insufficient Storage" : "Error";
  const int hn = snprintf(head, sizeof(head), "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\nCache-Control: no-store\r\n%s\r\n",
                          code, reason, ctype, (unsigned)len, extra ? extra : "");
  const size_t hnLen = (hn < 0) ? 0 : ((size_t)hn >= sizeof(head) ? sizeof(head) - 1 : (size_t)hn);
  if (!webWriteAll(c, (const uint8_t*)head, hnLen)) return;
  if (!headOnly && body != nullptr && len > 0) webWriteAll(c, (const uint8_t*)body, len);
}

static void webError(WiFiClient& c, int code, const char* message, bool headOnly) {
  char body[192];
  const int n = snprintf(body, sizeof(body), "{\"ok\":false,\"error\":\"%s\"}", message);
  const size_t bl = (n < 0) ? 0 : ((size_t)n >= sizeof(body) ? sizeof(body) - 1 : (size_t)n);
  webSend(c, code, "application/json", body, bl, nullptr, headOnly);
}

// İstek başlığından bir alanı okur (ad büyük-küçük harfe duyarsız); yoksa boş
static void webHeader(const char* head, const char* name, char* out, size_t cap) {
  out[0] = 0;
  const size_t nl = strlen(name);
  for (const char* p = strstr(head, "\r\n"); p != nullptr; p = strstr(p + 2, "\r\n")) {
    if (strncasecmp(p + 2, name, nl) != 0 || p[2 + nl] != ':') continue;
    const char* v = p + 3 + nl;
    while (*v == ' ') v++;
    size_t k = 0;
    while (v[k] && v[k] != '\r' && k + 1 < cap) { out[k] = v[k]; k++; }
    out[k] = 0;
    return;
  }
}

// LAN DNS rebinding ve CSRF koruması: Host ve (varsa) Origin cihazın yerel IP'siyle eşleşmeli
static bool webHostOriginOk(const char* head) {
  char host[64] = "", origin[96] = "";
  webHeader(head, "Host", host, sizeof(host));
  webHeader(head, "Origin", origin, sizeof(origin));
  const String ipStr = WiFi.localIP().toString();
  const char* ip = ipStr.c_str();
  if (host[0]) {
    char* colon = strchr(host, ':');
    if (colon) *colon = 0;
    if (strcasecmp(host, ip) != 0) return false;
  }
  if (origin[0]) {
    const char* p = strstr(origin, "://");
    if (p == nullptr) return false;
    p += 3;
    char ohost[64] = "";
    size_t k = 0;
    while (p[k] && p[k] != ':' && p[k] != '/' && k + 1 < sizeof(ohost)) { ohost[k] = p[k]; k++; }
    ohost[k] = 0;
    if (strcasecmp(ohost, ip) != 0) return false;
  }
  return true;
}

// Düz ASCII metni sınırıyla kopyalar; fazla uzunsa ya da yazdırılamayan karakter varsa false
static bool webText(const char* s, char* out, size_t cap) {
  if (s == nullptr) return false;
  const size_t n = strlen(s);
  if (n >= cap) return false;
  for (size_t i = 0; i < n; i++) if ((unsigned char)s[i] < 32 || (unsigned char)s[i] > 126) return false;
  memcpy(out, s, n + 1);
  return true;
}

// Sistem teşhis JSON'u (webBuf'a yazar)
static size_t webDiagJson() {
  JsonDocument doc(&psramAllocator);
  doc["ok"] = true;
  doc["version"] = FW_VERSION;
  doc["boardRev"] = boardRev;
  doc["subBoard"] = subBoard;
  doc["uptimeSec"] = millis() / 1000UL;
  doc["resetReason"] = resetReasonName(esp_reset_reason());
  doc["timezone"] = tzInfo;
  doc["wifi"]["connected"] = (WiFi.status() == WL_CONNECTED);
  doc["wifi"]["ssid"] = WiFi.status() == WL_CONNECTED ? WiFi.SSID() : "";
  doc["wifi"]["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "";
  doc["wifi"]["rssi"] = WiFi.status() == WL_CONNECTED ? (int)WiFi.RSSI() : 0;
  doc["wifi"]["drops"] = wifiDrops;
  doc["heap"]["internalFree"] = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  doc["heap"]["internalMin"] = (uint32_t)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
  doc["heap"]["low"] = memLow;                          // 5.51: iç bellek uyarısı
  doc["heap"]["lowCount"] = memLowCount;
  doc["heap"]["dmaLargest"] = (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
  doc["psram"]["free"] = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  doc["psram"]["total"] = (uint32_t)ESP.getPsramSize();
  doc["psram"]["largest"] = (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
  doc["tasks"]["fetchHwm"] = fetchTaskHandle ? (uint32_t)uxTaskGetStackHighWaterMark(fetchTaskHandle) : 0;
  doc["tasks"]["audioHwm"] = audioTaskHandle ? (uint32_t)uxTaskGetStackHighWaterMark(audioTaskHandle) : 0;
  doc["tasks"]["ambeHwm"] = ambeTaskHandle ? (uint32_t)uxTaskGetStackHighWaterMark(ambeTaskHandle) : ambeStackFree;
  size_t fsUsed = 0, fsTot = 0;
  if (fsReady) { FsLockGuard g; if (g.locked) { fsUsed = FFat.usedBytes(); fsTot = FFat.totalBytes(); } }
  doc["ffat"]["ready"] = fsReady;
  doc["ffat"]["broken"] = fsBroken;
  doc["ffat"]["usedBytes"] = (uint32_t)fsUsed;
  doc["ffat"]["totalBytes"] = (uint32_t)fsTot;
  doc["gps"]["on"] = gpsOn;
  doc["gps"]["locked"] = gpsLocked;
  doc["gps"]["baud"] = GPS_BAUD[gpsBaudIdx];
  doc["gps"]["fix"] = gpsHasFix();
  doc["gps"]["sentences"] = gpsSentences;
  doc["gps"]["checksumErrors"] = gpsBad;
  doc["tlsPsramFallbacks"] = (uint32_t)tlsPsramCount;
  doc["otaArmed"] = webOtaArmed();
  doc["rptCustom"] = rptCustom;
  doc["rptCount"] = rptCount;
  return serializeJson(doc, webBuf, WEB_BUF);
}

// Düzenlenebilir ayarları JSON (schema 2) olarak webBuf'a yazar; uzunluğu döner. Şifre içermez.
static size_t webConfigJson(bool pretty) {
  if (!quickLoaded) quickLoad();
  if (!rptUserLoaded) rptUserLoad();
  JsonDocument doc(&psramAllocator);
  doc["app"] = "HamDeck ESP32";
  doc["version"] = FW_VERSION;
  doc["schema"] = 2;
  doc["timezone"] = tzInfo;
  doc["location"]["name"] = homeName;
  doc["location"]["lat"] = homeLat;
  doc["location"]["lon"] = homeLon;
  doc["callsign"] = cfgCall;
  doc["radar"]["rangeIdx"] = rangeIdx;
  doc["radar"]["unitDist"] = unitDist;
  doc["radar"]["unitAlt"] = unitAlt;
  doc["radar"]["unitSpd"] = unitSpd;
  doc["radar"]["labels"] = labelMode;
  doc["radar"]["trails"] = showTrails;
  doc["radar"]["map"] = radarMap;
  doc["radar"]["rain"] = radarRain;
  doc["radar"]["lightning"] = radarLtng;
  doc["radar"]["smooth"] = smoothMotion;
  doc["radar"]["openAlert"] = openAlert;
  doc["radar"]["auroraAlert"] = auroraAlert;
  doc["radar"]["localUrl"] = adsbLocalUrl;
  doc["display"]["rotation"] = displayRotation;
  doc["display"]["sleepIdx"] = sleepIdx;
  doc["display"]["ledStatus"] = ledStatus;
  doc["display"]["ledMsg"] = ledMsg;
  doc["display"]["ledBright"] = ledBright;
  doc["aprs"]["mapZoom"] = mapZoom;
  doc["aprs"]["mapDimIdx"] = mapDimIdx;
  doc["aprs"]["labels"] = aprsLabels;
  doc["aprs"]["keepIdx"] = aprsKeepIdx;
  doc["aprs"]["bg"] = (bgAprs != 0);
  doc["aprs"]["server"] = aprsServer;
  doc["aprs"]["port"] = aprsPort;
  doc["beacon"]["on"] = beaconOn;
  doc["beacon"]["exact"] = beaconExact;
  doc["beacon"]["symIdx"] = beaconSymIdx;
  doc["beacon"]["intIdx"] = beaconIntIdx;
  doc["beacon"]["comment"] = beaconComment;
  doc["beacon"]["status"] = beaconStatus;
  for (int i = 0; i < QK_SLOTS; i++) {
    doc["quickTo"][i]["call"] = quickTo[i].call;
    doc["quickTo"][i]["prefix"] = quickTo[i].prefix;
    doc["quickText"][i] = quickText[i];
  }
  if (!friendLoaded) friendLoad();                      // arkadaş uyarısı (74_arkadas.ino)
  doc["friends"]["alert"] = friendAlert;
  for (int i = 0; i < FR_MAX; i++) doc["friends"]["calls"][i] = i < friendN ? friends[i].call : "";
  if (!kyLoaded) kyLoad();                              // keyer (56_keyer.ino): boş metin = hazır metin
  doc["keyer"]["wpm"] = kyWpm;
  for (int i = 0; i < KY_MEMS; i++) doc["keyer"]["cw"][i] = kyCustom & (1 << i) ? (const char*)kyTextOf(i) : "";
  for (int i = 0; i < KW_OWN; i++) {                    // kendi KiwiSDR alıcıların (85_kiwisdr.ino)
    char t[64];
    kwOwnText(i, t, sizeof(t));
    doc["kiwi"][i] = t;
  }
  doc["dmr"]["turkey"] = dmrTurkey;
  doc["dmr"]["volIdx"] = dmrVolIdx;
  doc["dmr"]["listenTg"] = dmrListenTg;
  doc["dmr"]["master"] = dmrMaster;
  for (int i = 0; i < DMR_TG_SLOTS; i++) doc["dmr"]["groups"][i] = dmrTg[i];
  doc["sat"]["minElIdx"] = satMinElIdx;
  doc["sat"]["alarmIdx"] = satAlarmIdx;
  doc["sat"]["dopStepIdx"] = satDopStepIdx;
  doc["sat"]["precise"] = satPrecise;
  doc["sat"]["enabled"] = satEnabled;
  for (int c = 0; c < SAT_CUSTOM_MAX; c++) {
    doc["sat"]["custom"][c]["catnr"]   = satCustom[c].catnr;
    doc["sat"]["custom"][c]["name"]    = satCustom[c].name;
    doc["sat"]["custom"][c]["downKHz"] = satCustom[c].downKHz;
    doc["sat"]["custom"][c]["upKHz"]   = satCustom[c].upKHz;
    doc["sat"]["custom"][c]["toneHz"]  = satCustom[c].toneDHz / 10.0;
  }
  doc["repeaterSlots"] = RPT_USER_MAX;
  doc["repeaters"].to<JsonArray>();
  for (int i = 0; i < rptUserCount; i++) {
    doc["repeaters"][i]["name"] = rptUser[i].name;
    doc["repeaters"][i]["rx"] = round(rptUser[i].rxHz / 100.0) / 10000.0;
    doc["repeaters"][i]["tone"] = rptUser[i].toneD / 10.0;
    doc["repeaters"][i]["lat"] = rptUser[i].lat;
    doc["repeaters"][i]["lon"] = rptUser[i].lon;
  }
  doc["mesh"]["host"] = meshHost;
  doc["mesh"]["port"] = meshPort;
  doc["mesh"]["tls"] = meshTls;
  doc["mesh"]["user"] = meshUser;
  doc["mesh"]["root"] = meshRoot;
  doc["mesh"]["channel"] = meshChan;
  doc["mesh"]["posMode"] = meshPosMode;
  doc["mesh"]["bg"] = (bgMesh != 0);
  doc["gps"]["on"] = gpsOn;
  doc["gps"]["auto"] = gpsAuto;
  doc["gps"]["baudIdx"] = gpsBaudIdx;
  doc["audio"]["micGainIdx"] = micGainIdx;
  doc["sound"]["volume"] = sndVol;
  doc["sound"]["aprs"] = sndAprs;
  doc["sound"]["mesh"] = sndMesh;
  doc["sound"]["satellite"] = sndSat;
  doc["sound"]["emergency"] = !emgAlarmOn ? 0 : emgInQuiet ? 2 : 1;
  doc["sound"]["click"] = sndClick;
  doc["sound"]["quiet"] = sndQuiet;
  doc["wifi"].to<JsonArray>();
  for (int i = 0; i < wifiNetCount; i++) doc["wifi"][i] = wifiNets[i].ssid;        // yalnızca adlar
  if (!pretty) {                                        // defter özeti: yalnızca sayfa için (yedeğe girmez; ADIF ayrı iner)
    doc["otaArmed"] = webOtaArmed();
    doc["rptCustom"] = rptCustom;
    char t[48];
    qsoLoad();
    doc["log"]["count"] = qsoCount;
    doc["log"]["max"] = QSO_MAX;
    for (int i = 0; i < QSO_MODES; i++) doc["log"]["modes"][i] = QSO_MODE[i];
    snprintf(t, sizeof(t), "%.4f", qsoCount > 0 ? qsoLog[qsoCount - 1].freqHz / 1e6 : 145.5);
    doc["log"]["lastFreq"] = t;
    doc["log"]["lastMode"] = qsoCount > 0 ? qsoLog[qsoCount - 1].mode : 0;
    doc["log"]["recent"].to<JsonArray>();
    for (int k = 0; k < QSO_RECENT && k < qsoCount; k++) {
      const Qso& q = qsoLog[qsoCount - 1 - k];
      JsonObject o = doc["log"]["recent"].add<JsonObject>();
      qsoTimeText(q.utc, true, t, sizeof(t));
      o["time"] = t;
      o["call"] = q.call;
      snprintf(t, sizeof(t), "%.4f", q.freqHz / 1e6);
      o["freq"] = t;
      o["mode"] = QSO_MODE[q.mode];
      o["sent"] = q.rstS;
      o["rcvd"] = q.rstR;
      o["note"] = q.note;
      if (q.mySrc && q.myGrid[0]) { o["myGrid"] = q.myGrid; o["mySrc"] = q.mySrc == 2 ? "GPS" : "setting"; }
    }
  }
  return pretty ? serializeJsonPretty(doc, webBuf, WEB_BUF) : serializeJson(doc, webBuf, WEB_BUF);
}

// Gelen JSON'u (schema 1 veya 2) denetler ve uygular. Önce her alan geçici kopyalara doğrulanır; bir hata varsa
// hiçbir şey değişmez. Verilmeyen bölümler olduğu gibi kalır. Hata metni err'e yazılır.
static RptUser* mt12_nRpt = nullptr;   // 5.52: aşağıdaki işlevin nRpt[RPT_USER_MAX] tamponu, PSRAM'de
static bool webApply(const char* body, size_t len, char* err, size_t en) {
  static QuickTo  nTo[QK_SLOTS];
  static char     nText[QK_SLOTS][44];
  RptUser* const nRpt = mt12_nRpt;   // 5.52: PSRAM (memInit)
  char   nName[17], nCall[12], nCmt[37], nStat[41], nHost[40], nUser[32], nRoot[24], nChan[14], nPsk[48], nTz[40], nAprsSrv[48], nDmrMaster[48], nAdsbUrl[96];
  SatCustomCfg nSatCust[SAT_CUSTOM_MAX];
  memcpy(nSatCust, satCustom, sizeof(nSatCust));
  snprintf(nAdsbUrl, sizeof(nAdsbUrl), "%s", adsbLocalUrl);
  double nLat = homeLat, nLon = homeLon;
  uint32_t nTg[DMR_TG_SLOTS];
  bool   nTurkey = dmrTurkey;
  int    nRptCount = 0;
  uint16_t nAprsPort = aprsPort;
  uint16_t nMeshPort = meshPort;
  bool     nMeshTls  = meshTls;
  if (!quickLoaded) quickLoad();
  if (!rptUserLoaded) rptUserLoad();

  JsonDocument doc(&psramAllocator);
  if (deserializeJson(doc, body, len)) { snprintf(err, en, "not valid JSON"); return false; }
  const bool hLoc  = doc["location"].is<JsonObject>(),  hCall = doc["callsign"].is<const char*>(), hBcn = doc["beacon"].is<JsonObject>();
  const bool hTo   = doc["quickTo"].is<JsonArray>(),    hText = doc["quickText"].is<JsonArray>(),  hDmr = doc["dmr"].is<JsonObject>();
  const bool hRpt  = doc["repeaters"].is<JsonArray>(),  hMesh = doc["mesh"].is<JsonObject>(),      hSnd = doc["sound"].is<JsonObject>();
  const bool hTz   = doc["timezone"].is<const char*>(), hRad  = doc["radar"].is<JsonObject>(),     hDis = doc["display"].is<JsonObject>();
  const bool hAprs = doc["aprs"].is<JsonObject>(),      hSat  = doc["sat"].is<JsonObject>(),       hGps = doc["gps"].is<JsonObject>();
  const bool hAud  = doc["audio"].is<JsonObject>(),     hFr   = doc["friends"].is<JsonObject>();
  const bool hKy   = doc["keyer"].is<JsonObject>(),     hKw   = doc["kiwi"].is<JsonArray>();
  char nKw[KW_OWN * 64] = "";
  char nFr[FR_MAX][10];
  memset(nFr, 0, sizeof(nFr));
  uint8_t nFrAl = friendAlert;
  int nSnd[4] = {sndVol, sndAprs, sndMesh, sndQuiet}, nEmg = !emgAlarmOn ? 0 : emgInQuiet ? 2 : 1;
  if (hSnd) {                                           // ses ayarları: verilmeyen alan olduğu gibi kalır
    static const char* const KEY[4] = {"volume", "aprs", "mesh", "quiet"};
    static const int8_t TOP[4] = {6, 3, 3, 3};
    for (int i = 0; i < 4; i++) {
      if (doc["sound"][KEY[i]].isNull()) continue;
      if (!doc["sound"][KEY[i]].is<int>() || doc["sound"][KEY[i]].as<int>() < 0 || doc["sound"][KEY[i]].as<int>() > TOP[i]) { snprintf(err, en, "sound %s: use 0..%d", KEY[i], (int)TOP[i]); return false; }
      nSnd[i] = doc["sound"][KEY[i]].as<int>();
    }
    if (!doc["sound"]["emergency"].isNull()) {
      if (!doc["sound"]["emergency"].is<int>() || doc["sound"]["emergency"].as<int>() < 0 || doc["sound"]["emergency"].as<int>() > 2) { snprintf(err, en, "sound emergency: use 0..2"); return false; }
      nEmg = doc["sound"]["emergency"].as<int>();
    }
  }
  if (!hLoc && !hCall && !hBcn && !hTo && !hText && !hDmr && !hRpt && !hMesh && !hSnd &&
      !hTz && !hRad && !hDis && !hAprs && !hSat && !hGps && !hAud && !hFr && !hKy && !hKw) {
    snprintf(err, en, "nothing to apply: not a settings file");
    return false;
  }

  if (hTz) {
    if (!webText(doc["timezone"] | "", nTz, sizeof(nTz)) || !nTz[0]) { snprintf(err, en, "timezone: 1-39 plain POSIX TZ characters"); return false; }
  }
  if (hLoc) {
    if (!webText(doc["location"]["name"] | "", nName, sizeof(nName)) || !nName[0]) { snprintf(err, en, "location name: 1-16 plain characters"); return false; }
    if (!doc["location"]["lat"].is<double>() || !doc["location"]["lon"].is<double>()) { snprintf(err, en, "location: latitude and longitude must be numbers"); return false; }
    // (JSON kitaplığı kısa ondalıkları tek duyarlıklı saklayabilir: 5 basamağa, yaklaşık 1 m'ye yuvarlanır)
    nLat = round(doc["location"]["lat"].as<double>() * 1e5) / 1e5;
    nLon = round(doc["location"]["lon"].as<double>() * 1e5) / 1e5;
    if (!(nLat >= -90.0 && nLat <= 90.0) || !(nLon >= -180.0 && nLon <= 180.0)) { snprintf(err, en, "location: use -90..90 and -180..180"); return false; }
  }
  if (hCall) {
    if (!webText(doc["callsign"] | "", nCall, 10)) { snprintf(err, en, "callsign: too long"); return false; }
    if (nCall[0] && !normalizeCallsign(nCall)) { snprintf(err, en, "callsign: e.g. TA1ABC or TA1ABC-7"); return false; }
  }
  if (hRad && !doc["radar"]["localUrl"].isNull()) {
    if (!webText(doc["radar"]["localUrl"] | "", nAdsbUrl, sizeof(nAdsbUrl))) { snprintf(err, en, "radar localUrl: too long or invalid"); return false; }
    if (nAdsbUrl[0] && strncmp(nAdsbUrl, "http://", 7) != 0 && strncmp(nAdsbUrl, "https://", 8) != 0) {
      snprintf(err, en, "radar localUrl: must start with http:// or https://");
      return false;
    }
  }
  if (hSat && doc["sat"]["custom"].is<JsonArray>()) {
    for (int c = 0; c < SAT_CUSTOM_MAX && c < (int)doc["sat"]["custom"].size(); c++) {
      const long cat = doc["sat"]["custom"][c]["catnr"] | 0L;
      const long dn  = doc["sat"]["custom"][c]["downKHz"] | 0L;
      const long up  = doc["sat"]["custom"][c]["upKHz"] | 0L;
      if (cat < 0 || cat > 999999L) { snprintf(err, en, "sat custom %d: NORAD CATNR 0..999999", c + 1); return false; }
      if (dn < 0 || dn > 2000000L || up < 0 || up > 2000000L) { snprintf(err, en, "sat custom %d: freq kHz out of range", c + 1); return false; }
      char nm[8] = "";
      if (!webText(doc["sat"]["custom"][c]["name"] | "", nm, sizeof(nm))) { snprintf(err, en, "sat custom %d: name max 7 ASCII chars", c + 1); return false; }
      nSatCust[c].catnr   = (uint32_t)cat;
      snprintf(nSatCust[c].name, sizeof(nSatCust[c].name), "%s", nm);
      nSatCust[c].downKHz = (uint32_t)dn;
      nSatCust[c].upKHz   = (uint32_t)up;
      if (!doc["sat"]["custom"][c]["toneHz"].isNull()) {            // (eski yedeklerde yok: değişmez)
        const double tone = doc["sat"]["custom"][c]["toneHz"] | 0.0;
        if (tone != 0.0 && (tone < 60.0 || tone > 260.0)) { snprintf(err, en, "sat custom %d: CTCSS 67 .. 254.1 Hz or empty", c + 1); return false; }
        nSatCust[c].toneDHz = (uint16_t)lround(tone * 10.0);
      }
    }
  }
  if (hAprs) {
    snprintf(nAprsSrv, sizeof(nAprsSrv), "%s", aprsServer);
    if (!doc["aprs"]["server"].isNull()) {
      if (!webText(doc["aprs"]["server"] | "", nAprsSrv, sizeof(nAprsSrv))) { snprintf(err, en, "aprs server: too long or invalid"); return false; }
    }
    if (!doc["aprs"]["port"].isNull()) {
      const int p = doc["aprs"]["port"] | 0;
      if (p < 1 || p > 65535) { snprintf(err, en, "aprs port: 1..65535"); return false; }
      nAprsPort = (uint16_t)p;
    }
  }
  if (hBcn) {
    snprintf(nCmt, sizeof(nCmt), "%s", beaconComment);
    snprintf(nStat, sizeof(nStat), "%s", beaconStatus);
    if (!doc["beacon"]["comment"].isNull() && !webText(doc["beacon"]["comment"] | "", nCmt, sizeof(nCmt))) { snprintf(err, en, "beacon comment: at most 36 plain characters"); return false; }
    if (!doc["beacon"]["status"].isNull()  && !webText(doc["beacon"]["status"] | "", nStat, sizeof(nStat))) { snprintf(err, en, "beacon status: at most 40 plain characters"); return false; }
  }
  if (hTo) {
    memset(nTo, 0, sizeof(nTo));
    for (int i = 0; i < QK_SLOTS && i < (int)doc["quickTo"].size(); i++) {
      char call[12];
      if (!webText(doc["quickTo"][i]["call"] | "", call, 10) || (call[0] && !normalizeCallsign(call))) { snprintf(err, en, "quick recipient %d: not a callsign", i + 1); return false; }
      snprintf(nTo[i].call, sizeof(nTo[i].call), "%.9s", call);
      if (!webText(doc["quickTo"][i]["prefix"] | "", nTo[i].prefix, sizeof(nTo[i].prefix))) { snprintf(err, en, "quick recipient %d: prefix at most 21 plain characters", i + 1); return false; }
      if (!nTo[i].call[0]) nTo[i].prefix[0] = 0;
    }
  }
  if (hFr) {                                            // arkadaş listesi: verilen dizi listenin yerine geçer
    if (!friendLoaded) friendLoad();
    if (!doc["friends"]["alert"].isNull()) {
      const int al = doc["friends"]["alert"] | -1;
      if (al < 0 || al > 2) { snprintf(err, en, "friend alert: 0 (off), 1 (sound) or 2 (silent)"); return false; }
      nFrAl = (uint8_t)al;
    }
    if (doc["friends"]["calls"].is<JsonArray>()) {
      for (int i = 0; i < FR_MAX && i < (int)doc["friends"]["calls"].size(); i++) {
        char call[12];
        if (!webText(doc["friends"]["calls"][i] | "", call, 10) || (call[0] && !normalizeCallsign(call))) { snprintf(err, en, "friend %d: not a callsign", i + 1); return false; }
        snprintf(nFr[i], sizeof(nFr[i]), "%.9s", call);
      }
    } else for (int i = 0; i < friendN; i++) snprintf(nFr[i], sizeof(nFr[i]), "%s", friends[i].call);
  }
  if (hKy) {                                            // keyer metinleri ve hızı: önce hepsi denetlenir
    if (!doc["keyer"]["wpm"].isNull()) {
      const int w = doc["keyer"]["wpm"] | 0;
      if (w < KY_WPM_MIN || w > KY_WPM_MAX) { snprintf(err, en, "keyer speed: 5 to 40 WPM"); return false; }
    }
    for (int i = 0; i < KY_MEMS && i < (int)doc["keyer"]["cw"].size(); i++) {
      char t[KY_TEXT_MAX + 1];
      if (!kyNormalize(doc["keyer"]["cw"][i] | "", t, sizeof(t))) { snprintf(err, en, "keyer memory %d: only A-Z 0-9 / ? . , = and [AR], 60 at most", i + 1); return false; }
    }
  }
  if (hKw) {
    size_t n = 0;
    for (int i = 0; i < (int)doc["kiwi"].size(); i++) {
      char t[64];
      if (i >= KW_OWN || !webText(doc["kiwi"][i] | "", t, sizeof(t) - 1)) { snprintf(err, en, "KiwiSDR receivers: 4 addresses at most, 62 characters each"); return false; }
      n += (size_t)snprintf(nKw + n, sizeof(nKw) - n, "%s\n", t);
    }
    const int bad = kwOwnSet(nKw, false);
    if (bad) { snprintf(err, en, "KiwiSDR receiver %d: use name:port, no https, no kiwisdr.com proxy", bad); return false; }
  }
  if (hText) {
    memset(nText, 0, sizeof(nText));
    for (int i = 0; i < QK_SLOTS && i < (int)doc["quickText"].size(); i++) {
      if (!webText(doc["quickText"][i] | "", nText[i], sizeof(nText[i]))) { snprintf(err, en, "quick text %d: at most 43 plain characters", i + 1); return false; }
    }
  }
  snprintf(nDmrMaster, sizeof(nDmrMaster), "%s", dmrMaster);
  if (hDmr) {
    nTurkey = doc["dmr"]["turkey"] | dmrTurkey;
    for (int i = 0; i < DMR_TG_SLOTS; i++) {
      const double g = doc["dmr"]["groups"][i].isNull() ? (double)dmrTg[i] : (doc["dmr"]["groups"][i] | 0.0);
      if (!(g >= 0.0 && g <= 16777215.0)) { snprintf(err, en, "DMR group %d: 1 .. 16777215", i + 1); return false; }
      nTg[i] = (uint32_t)g;
    }
    if (!doc["dmr"]["master"].isNull() && !webText(doc["dmr"]["master"] | "", nDmrMaster, sizeof(nDmrMaster))) {
      snprintf(err, en, "DMR master: invalid host");
      return false;
    }
  }
  if (hRpt) {
    if ((int)doc["repeaters"].size() > RPT_USER_MAX) { snprintf(err, en, "at most %d own repeaters", RPT_USER_MAX); return false; }
    memset(nRpt, 0, (sizeof(RptUser) * (RPT_USER_MAX)));
    for (int i = 0; i < (int)doc["repeaters"].size(); i++) {
      RptUser& u = nRpt[nRptCount];
      if (!webText(doc["repeaters"][i]["name"] | "", u.name, sizeof(u.name)) || !u.name[0]) { snprintf(err, en, "repeater %d: name 1-19 plain characters", i + 1); return false; }
      const double mhz = doc["repeaters"][i]["rx"] | 0.0, tone = doc["repeaters"][i]["tone"] | 0.0;
      if (!((mhz >= 144.0 && mhz <= 146.0) || (mhz >= 430.0 && mhz <= 440.0))) { snprintf(err, en, "repeater %d: 144-146 or 430-440 MHz", i + 1); return false; }
      if (tone != 0.0 && (tone < 60.0 || tone > 260.0)) { snprintf(err, en, "repeater %d: tone 67 .. 254.1 or empty", i + 1); return false; }
      const double la = doc["repeaters"][i]["lat"] | homeLat, lo = doc["repeaters"][i]["lon"] | homeLon;
      if (!(la >= -90.0 && la <= 90.0) || !(lo >= -180.0 && lo <= 180.0)) { snprintf(err, en, "repeater %d: position out of range", i + 1); return false; }
      u.rxHz = (uint32_t)(llround(mhz * 1e4) * 100);      // 100 Hz'e yuvarla (aynı nedenle)
      u.toneD = (uint16_t)lround(tone * 10.0);
      u.lat = (float)la;
      u.lon = (float)lo;
      nRptCount++;
    }
  }
  snprintf(nHost, sizeof(nHost), "%s", meshHost);
  snprintf(nUser, sizeof(nUser), "%s", meshUser);
  snprintf(nRoot, sizeof(nRoot), "%s", meshRoot);
  snprintf(nChan, sizeof(nChan), "%s", meshChan);
  snprintf(nPsk,  sizeof(nPsk),  "%s", meshPsk);
  if (hMesh) {
    if ((!doc["mesh"]["host"].isNull()    && !webText(doc["mesh"]["host"] | "", nHost, sizeof(nHost))) ||
        (!doc["mesh"]["user"].isNull()    && !webText(doc["mesh"]["user"] | "", nUser, sizeof(nUser))) ||
        (!doc["mesh"]["root"].isNull()    && !webText(doc["mesh"]["root"] | "", nRoot, sizeof(nRoot))) ||
        (!doc["mesh"]["channel"].isNull() && !webText(doc["mesh"]["channel"] | "", nChan, sizeof(nChan)))) {   // kanal anahtarı (PSK) web'den okunmaz
      snprintf(err, en, "mesh: a field is too long or has special characters");
      return false;
    }
    if (!doc["mesh"]["port"].isNull()) {
      const int p = doc["mesh"]["port"] | 0;
      if (p < 1 || p > 65535) { snprintf(err, en, "mesh port: 1..65535"); return false; }
      nMeshPort = (uint16_t)p;
    }
    if (!doc["mesh"]["tls"].isNull()) {
      nMeshTls = doc["mesh"]["tls"].as<bool>();
    }
    if (nPsk[0]) {
      uint8_t rawPsk[33];
      const int dn = meshBase64Decode(nPsk, rawPsk, sizeof(rawPsk));
      mesh_crypto_detail::secureZero(rawPsk, sizeof(rawPsk));
      if (dn < 0 || dn > 32) { snprintf(err, en, "mesh PSK: invalid Base64 (max 32 bytes)"); return false; }
    }
  }

  // Hepsi geçerli: uygula ve sakla (flaşa yazarken ekran düz siyah)
  lcd.fillScreen(TFT_BLACK);
  if (hTz) applyTimezone(nTz);
  if (hLoc) {
    const bool moved = fabs(nLat - homeLat) > 1e-9 || fabs(nLon - homeLon) > 1e-9;
    snprintf(homeName, sizeof(homeName), "%s", nName);
    if (moved) applyLocation(nLat, nLon);
  }
  if (hCall) snprintf(cfgCall, sizeof(cfgCall), "%.9s", nCall);
  if (hRad) {
    int nr = doc["radar"]["rangeIdx"].is<int>() ? doc["radar"]["rangeIdx"].as<int>() : rangeIdx;
    int nd = doc["radar"]["unitDist"].is<int>() ? (doc["radar"]["unitDist"].as<int>() & 1) : (int)unitDist;
    if (nr >= 0 && nr < RANGE_STEPS && (nr != rangeIdx || nd != (int)unitDist)) applyRange(nr, nd);
    if (doc["radar"]["unitAlt"].is<int>()) unitAlt = (uint8_t)(doc["radar"]["unitAlt"].as<int>() & 1);
    if (doc["radar"]["unitSpd"].is<int>()) unitSpd = (uint8_t)(doc["radar"]["unitSpd"].as<int>() & 1);
    if (doc["radar"]["labels"].is<int>())  { int v = doc["radar"]["labels"].as<int>(); if (v >= 0 && v <= LABELS_ALWAYS) labelMode = (uint8_t)v; }
    if (doc["radar"]["map"].is<int>())     { int v = doc["radar"]["map"].as<int>(); if (v >= 0 && v <= RMAP_ALL) radarMap = (uint8_t)v; }
    if (doc["radar"]["rain"].is<bool>())   { radarRain = doc["radar"]["rain"].as<bool>(); radarRainGen++; }
    if (doc["radar"]["lightning"].is<bool>()) { radarLtng = doc["radar"]["lightning"].as<bool>(); radarRainGen++; }
    if (doc["radar"]["trails"].is<bool>()) showTrails = doc["radar"]["trails"].as<bool>();
    if (doc["radar"]["smooth"].is<bool>()) smoothMotion = doc["radar"]["smooth"].as<bool>();
    if (strcmp(adsbLocalUrl, nAdsbUrl) != 0) {
      xSemaphoreTake(dataMutex, portMAX_DELAY);
      snprintf(adsbLocalUrl, sizeof(adsbLocalUrl), "%s", nAdsbUrl);
      sourceRetryMs[SRC_LOCAL] = 0;
      xSemaphoreGive(dataMutex);
      invalidateData();
    }
    Preferences pf;
    pf.begin("airradar", false);
    if (doc["radar"]["openAlert"].is<int>())   { int v = doc["radar"]["openAlert"].as<int>();   if (v >= 0 && v < 4) { openAlert = (uint8_t)v;   pf.putUChar("opal", openAlert); } }
    if (doc["radar"]["auroraAlert"].is<int>()) { int v = doc["radar"]["auroraAlert"].as<int>(); if (v >= 0 && v < 3) { auroraAlert = (uint8_t)v; pf.putUChar("aual", auroraAlert); } }
    pf.end();
  }
  if (hDis) {
    if (!splitScreen && doc["display"]["rotation"].is<int>()) { displayRotation = (uint8_t)(doc["display"]["rotation"].as<int>() & 3); applyRotation(); }
    if (doc["display"]["sleepIdx"].is<int>())  { int v = doc["display"]["sleepIdx"].as<int>();  if (v >= 0 && v < 5) sleepIdx = (uint8_t)v; }
    if (doc["display"]["ledStatus"].is<bool>()) ledStatus = doc["display"]["ledStatus"].as<bool>();
    if (doc["display"]["ledMsg"].is<bool>())    ledMsg = doc["display"]["ledMsg"].as<bool>();
    if (doc["display"]["ledBright"].is<int>()) { int v = doc["display"]["ledBright"].as<int>(); if (v >= 0 && v < 3) ledBright = (uint8_t)v; }
    screenLedSave();
  }
  if (hAprs) {
    if (doc["aprs"]["mapZoom"].is<int>())   { int v = doc["aprs"]["mapZoom"].as<int>();   if (v >= MAP_ZOOM_MIN && v <= MAP_ZOOM_MAX) mapZoom = v; }
    if (doc["aprs"]["mapDimIdx"].is<int>()) { int v = doc["aprs"]["mapDimIdx"].as<int>(); if (v >= 0 && v < 4) mapDimIdx = (uint8_t)v; }
    if (doc["aprs"]["labels"].is<bool>())   aprsLabels = doc["aprs"]["labels"].as<bool>();
    if (doc["aprs"]["keepIdx"].is<int>())   { int v = doc["aprs"]["keepIdx"].as<int>();   if (v >= 0 && v < 4) aprsKeepIdx = (uint8_t)v; }
    if (doc["aprs"]["bg"].is<bool>()) {
      bgAprs = doc["aprs"]["bg"].as<bool>() ? 1 : 0;
      Preferences pf; pf.begin("airradar", false); pf.putUChar("bga", bgAprs); pf.end();
    }
    const bool aprsChanged = strcmp(aprsServer, nAprsSrv[0] ? nAprsSrv : APRS_SERVER) != 0 || aprsPort != nAprsPort;
    snprintf(aprsServer, sizeof(aprsServer), "%s", nAprsSrv[0] ? nAprsSrv : APRS_SERVER);
    aprsPort = nAprsPort;
    if (aprsChanged && aprsState == APRS_ONLINE) {
      aprsClient.stop();
      aprsState = APRS_OFF;
      aprsNextTryMs = millis();
    }
  }
  if (hBcn) {
    if (doc["beacon"]["on"].is<bool>())     beaconOn = doc["beacon"]["on"].as<bool>();
    if (doc["beacon"]["exact"].is<bool>())  beaconExact = doc["beacon"]["exact"].as<bool>();
    if (doc["beacon"]["symIdx"].is<int>())  { int v = doc["beacon"]["symIdx"].as<int>(); if (v >= 0 && v < 4) beaconSymIdx = (uint8_t)v; }
    if (doc["beacon"]["intIdx"].is<int>())  { int v = doc["beacon"]["intIdx"].as<int>(); if (v >= 0 && v < 3) beaconIntIdx = (uint8_t)v; }
    aprsCleanText(beaconComment, sizeof(beaconComment), nCmt);
    aprsCleanText(beaconStatus,  sizeof(beaconStatus),  nStat);
  }
  if (hDmr) {
    dmrTurkey = nTurkey;
    for (int i = 0; i < DMR_TG_SLOTS; i++) dmrTg[i] = nTg[i];
    if (doc["dmr"]["volIdx"].is<int>())   { int v = doc["dmr"]["volIdx"].as<int>(); if (v >= 0 && v < 6) dmrVolIdx = (uint8_t)v; }
    if (doc["dmr"]["listenTg"].is<uint32_t>()) dmrListenTg = doc["dmr"]["listenTg"].as<uint32_t>();
    snprintf(dmrMaster, sizeof(dmrMaster), "%s", nDmrMaster);
  }
  if (hSat) {
    if (doc["sat"]["minElIdx"].is<int>())   { int v = doc["sat"]["minElIdx"].as<int>();   if (v >= 0 && v < SAT_MIN_EL_STEPS) satMinElIdx = (uint8_t)v; }
    if (doc["sat"]["alarmIdx"].is<int>())   { int v = doc["sat"]["alarmIdx"].as<int>();   if (v >= 0 && v < SAT_ALARM_STEPS)  satAlarmIdx = (uint8_t)v; }
    if (doc["sat"]["dopStepIdx"].is<int>()) { int v = doc["sat"]["dopStepIdx"].as<int>(); if (v >= 0 && v < DOP_MODES)        satDopStepIdx = (uint8_t)v; }
    if (doc["sat"]["precise"].is<int>())    satPrecise = doc["sat"]["precise"].as<int>() ? 1 : 0;
    if (doc["sat"]["enabled"].is<int>())    satEnabled = (uint16_t)(doc["sat"]["enabled"].as<int>() & 0xFFFF);
    if (doc["sat"]["custom"].is<JsonArray>()) {
      bool catChanged = false;
      for (int c = 0; c < SAT_CUSTOM_MAX; c++) {
        if (satCustom[c].catnr != nSatCust[c].catnr) {
          satHaveMask &= (uint16_t)~(1u << (SAT_FIXED_COUNT + c));
          if (nSatCust[c].catnr != 0) satEnabled |= (uint16_t)(1u << (SAT_FIXED_COUNT + c));
          catChanged = true;
        }
        satCustom[c] = nSatCust[c];
      }
      satSyncTable();
      if (catChanged) { satFetchedUnix = 0; satRetryUnix = 0; satAttemptMagic = 0; satPassesUnix = 0; }
    }
  }
  if (hLoc || hCall || hBcn || hDmr || hTz || hRad || hDis || hAprs || hSat) saveSettingsNow();
  if (hSnd) {
    sndVol = (uint8_t)nSnd[0]; sndAprs = (uint8_t)nSnd[1]; sndMesh = (uint8_t)nSnd[2]; sndQuiet = (uint8_t)nSnd[3];
    emgAlarmOn = nEmg != 0; emgInQuiet = nEmg == 2;
    if (!emgAlarmOn) { emgActive = false; acEmgActive = false; }
    if (doc["sound"]["satellite"].is<bool>()) sndSat = doc["sound"]["satellite"].as<bool>();
    if (doc["sound"]["click"].is<bool>())     sndClick = doc["sound"]["click"].as<bool>();
    sndSave();
  }
  if (hGps) {
    Preferences pf;
    pf.begin("airradar", false);
    if (doc["gps"]["auto"].is<bool>())    { gpsAuto = doc["gps"]["auto"].as<bool>(); pf.putUChar("gpsauto", gpsAuto ? 1 : 0); }
    if (doc["gps"]["baudIdx"].is<int>())  { int v = doc["gps"]["baudIdx"].as<int>(); if (v >= 0 && v < GPS_BAUDS) { gpsBaudIdx = (uint8_t)v; pf.putUChar("gpsbd", gpsBaudIdx); } }
    if (doc["gps"]["on"].is<bool>())      {
      const bool wantOn = doc["gps"]["on"].as<bool>();
      if (wantOn != gpsOn) { gpsOn = wantOn; pf.putUChar("gps", gpsOn ? 1 : 0); if (gpsOn) gpsBegin(); else gpsEnd(); }
    }
    pf.end();
  }
  if (hAud && doc["audio"]["micGainIdx"].is<int>()) {
    const int v = doc["audio"]["micGainIdx"].as<int>();
    if (v >= 0 && v < MIC_GAINS) {
      micGainIdx = (uint8_t)v;
      micSetGain();
      Preferences pf; pf.begin("airradar", false); pf.putUChar("mgain", micGainIdx); pf.end();
    }
  }
  if (hLoc) wifiNetLocSync();
  if (hTo) memcpy(quickTo, nTo, sizeof(quickTo));
  if (hText) memcpy(quickText, nText, sizeof(quickText));
  if (hTo || hText) quickSave();
  if (hFr) friendSetAll(nFr, FR_MAX, nFrAl);
  if (hKy) {
    if (!kyLoaded) kyLoad();
    if (!doc["keyer"]["wpm"].isNull() && (doc["keyer"]["wpm"] | 0) != kyWpm) { kyWpm = (uint8_t)(doc["keyer"]["wpm"] | 20); kySaveWpm(); }
    for (int i = 0; i < KY_MEMS && i < (int)doc["keyer"]["cw"].size(); i++) {
      const char* t = doc["keyer"]["cw"][i] | "";
      if (strcmp(t, kyCustom & (1 << i) ? kyTextOf(i) : "") != 0) kySetText(i, t);
    }
  }
  if (hKw) kwOwnSet(nKw, true);
  if (hRpt) {
    memcpy(rptUser, nRpt, (sizeof(RptUser) * (RPT_USER_MAX)));
    rptUserCount = nRptCount;
    rptUserSave();
    if (rpts != nullptr && rptLoaded) {                 // açık liste: elle eklenenleri yeniden diz
      int n = 0;
      for (int i = 0; i < rptCount; i++) if (!rpts[i].user) rpts[n++] = rpts[i];
      rptCount = n;
      rptAppendUser();
      rptSort();
    }
  }
  if (hMesh) {
    const char* newHost = nHost[0] ? nHost : MESH_DEFAULT_HOST;
    const char* newRoot = nRoot[0] ? nRoot : MESH_DEFAULT_ROOT;
    const char* newChan = nChan[0] ? nChan : MESH_DEFAULT_CHAN;
    const bool meshNetChanged = strcmp(meshHost, newHost) != 0 || strcmp(meshUser, nUser) != 0 ||
                                strcmp(meshRoot, newRoot) != 0 || strcmp(meshChan, newChan) != 0 ||
                                meshPort != nMeshPort || meshTls != nMeshTls;
    snprintf(meshHost, sizeof(meshHost), "%s", newHost);
    snprintf(meshUser, sizeof(meshUser), "%s", nUser);
    snprintf(meshRoot, sizeof(meshRoot), "%s", newRoot);
    snprintf(meshChan, sizeof(meshChan), "%s", newChan);
    snprintf(meshPsk,  sizeof(meshPsk),  "%s", nPsk);
    meshPort = nMeshPort;
    meshTls  = nMeshTls;
    if (doc["mesh"]["posMode"].is<int>()) { int v = doc["mesh"]["posMode"].as<int>(); if (v >= 0 && v < 3) meshPosMode = (uint8_t)v; }
    if (doc["mesh"]["bg"].is<bool>())     bgMesh = doc["mesh"]["bg"].as<bool>() ? 1 : 0;
    Preferences pf;
    pf.begin("airradar", false);
    pf.putString("mhost", meshHost);
    pf.putString("muser", meshUser);
    pf.putString("mroot", meshRoot);
    pf.putString("mchan", meshChan);
    pf.putString("mpsk",  meshPsk);
    pf.putUShort("mport", meshPort);
    pf.putUChar("mtls",   meshTls ? 1 : 0);
    pf.putUChar("mpos",   meshPosMode);
    pf.putUChar("bgm",    bgMesh);
    pf.end();
    if (meshNetChanged) meshRequestReconnect();
  }
  return true;
}

static void drawWebOtaButton() {
  char lbl[24];
  const bool armed = webOtaArmed();
  if (armed) {
    const uint32_t remS = (uint32_t)((otaArmedUntil - millis() + 999) / 1000);
    snprintf(lbl, sizeof(lbl), "OTA ARMED %lus", (unsigned long)remS);
  } else {
    snprintf(lbl, sizeof(lbl), "ARM OTA");
  }
  uiButton(WEB_OTA_X, SET_BACK_Y, WEB_OTA_W, SET_BACK_H, lbl, armed);
}

static void drawWebStatus() {
  char buf[64];
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextPadding(450);
  lcd.setTextColor(webLocked ? uiRgb(255, 80, 80) : (uint16_t)TFT_WHITE, TFT_BLACK);
  lcd.drawString(tr(webNote), 240, 232);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("requests %lu - saved %lu"), (unsigned long)webRequests, (unsigned long)webSaves);
  lcd.drawString(buf, 240, 258);
  lcd.setTextPadding(0);
}

static void drawWeb() {
  char buf[48];
  uiTitle(tr("WEB SETUP"));
  if (!webOn) {
    uiCenterText(tr("WiFi is not connected."), 200, TFT_YELLOW);
    uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
    return;
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("on a phone or computer on the same WiFi network, open"), 240, 58);
  lcd.setTextSize(3);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "http://%s", WiFi.localIP().toString().c_str());
  lcd.drawString(buf, 240, 76);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("and type this PIN"), 240, 118);
  lcd.setTextSize(6);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(webPin, 240, 138);
  drawWebStatus();
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("quick texts, DMR groups, repeaters CSV, timezone, sound, backup v2"), 240, 280);
  lcd.drawString(tr("logbook ADIF, SSTV gallery, system diagnostics & OTA firmware update"), 240, 296);
  lcd.drawString(tr("passwords are never shown, cannot be changed there, are not in backup"), 240, 312);
  lcd.drawString(tr("tap ARM OTA before flashing firmware (auto-disarms after 120 s)"), 240, 328);
  lcd.drawString(tr("plain HTTP, for your own network - stops when you leave this page"), 240, 344);
  uiButton(WEB_BACK_X, SET_BACK_Y, WEB_BACK_W, SET_BACK_H, tr("BACK"), false);
  drawWebOtaButton();
}

// Akışlı OTA yazılım güncellemesi: fiziksel onay (otaArmedUntil) + X-Token gerekir
static void webHandleOta(WiFiClient& c, long want) {
  if (!webOtaArmed()) {
    webError(c, 403, "OTA not armed: tap ARM OTA on the device screen first");
    return;
  }
  if (want < 65536 || want > 3145728) {
    webError(c, 400, "invalid firmware size");
    return;
  }
  otaArmedUntil = 0;
  if (wrLive()) wrEnd("");                                // güncelleme sırasında internet radyosu çalmaz
  audioSetPa(false);
  meshStoreFlush();                                     // 5.60.5: ertelenmiş mesh düğüm kaydı güncellemeden önce
  if (!Update.begin((size_t)want, U_FLASH)) {
    char msg[96];
    snprintf(msg, sizeof(msg), "Update.begin failed: %s", Update.errorString());
    webError(c, 500, msg);
    if (screen == SCR_WEB) drawWeb();
    return;
  }
  showMessage(tr("FIRMWARE UPDATE"), tr("0 % - do not power off"));
  uint8_t chunk[2048];
  size_t done = 0;
  int lastPct = 0;
  uint32_t lastRx = millis();
  bool ok = true;
  while (done < (size_t)want) {
    const int avail = c.available();
    if (avail <= 0) {
      if (!c.connected() || millis() - lastRx > 15000) { ok = false; break; }
      yield();
      delay(2);
      continue;
    }
    const size_t rem = (size_t)want - done;
    const size_t toRead = rem < sizeof(chunk) ? rem : sizeof(chunk);
    const int r = c.read(chunk, toRead);
    if (r <= 0) { delay(1); continue; }
    lastRx = millis();
    if (Update.write(chunk, (size_t)r) != (size_t)r) { ok = false; break; }
    done += (size_t)r;
    const int pct = (int)((uint64_t)done * 100 / (uint64_t)want);
    if (pct >= lastPct + 5 || pct == 100) {
      lastPct = pct;
      char pmsg[48];
      snprintf(pmsg, sizeof(pmsg), tr("%d %% - do not power off"), pct);
      showMessage(tr("FIRMWARE UPDATE"), pmsg);
    }
    yield();
  }
  if (ok && Update.end(true)) {
    webSend(c, 200, "application/json", "{\"ok\":true,\"reboot\":true}", 25, nullptr);
    c.flush();
    c.stop();
    showMessage(tr("UPDATE OK"), tr("restarting..."));
    delay(800);
    ESP.restart();
  }
  Update.abort();
  char msg[96];
  snprintf(msg, sizeof(msg), "OTA failed: %s", Update.errorString());
  webError(c, 500, msg);
  snprintf(webNote, sizeof(webNote), tr("OTA update failed"));
  if (screen == SCR_WEB) drawWeb();
}

// Akışlı özel röle CSV yüklemesi (/api/repeaters/up -> /repeaters_custom.csv)
static void webHandleRepeaterUp(WiFiClient& c, long want) {
  if (want < 16 || (size_t)want >= TILE_BUF_SIZE - 1) {
    webError(c, 413, "CSV must be 16 B .. 256 KB");
    return;
  }
  if (tileBuf == nullptr) { webError(c, 500, "no buffer"); return; }
  TileBufLock tbGuard;
  if (!tbGuard.locked) { webError(c, 503, "buffer busy, try again"); return; }
  size_t got = 0;
  uint32_t lastRx = millis();
  while (got < (size_t)want) {
    const int avail = c.available();
    if (avail <= 0) {
      if (!c.connected() || millis() - lastRx > 5000) break;
      gpsService(millis());
      yield();
      delay(2);
      continue;
    }
    const size_t rem = (size_t)want - got;
    const int r = c.read(tileBuf + got, rem > 2048 ? 2048 : rem);
    if (r > 0) { got += (size_t)r; lastRx = millis(); }
  }
  if (got < (size_t)want) { webError(c, 400, "incomplete CSV upload"); return; }
  tileBuf[got] = 0;
  const size_t bomOff = (got >= 3 && tileBuf[0] == 0xEF && tileBuf[1] == 0xBB && tileBuf[2] == 0xBF) ? 3 : 0;
  const bool hdrOk = !strncasecmp((const char*)tileBuf + bomOff, "city,", 5) && strstr((const char*)tileBuf, ",rx,") != nullptr;
  if (!hdrOk) { webError(c, 400, "CSV header must start with city,... and include ,rx,"); return; }
  if (!meshFsReady()) { webError(c, 507, "FFat storage not available"); return; }
  lcd.fillScreen(TFT_BLACK);                            // büyük FFat yazımında RGB LCD kaymasını önle
  const bool saved = fsAtomicWrite(FFat, RPT_CUSTOM_FILE, tileBuf, got);
  int parsed = -1;
  if (saved && rptAlloc()) {
    parsed = rptParse((char*)tileBuf, got);
    if (parsed > 0) {
      rptCustom = true;
      rptLoaded = true;
      rptCount = parsed;
      rptAppendUser();
      rptSort();
    } else {
      FsLockGuard g;
      if (g.locked) FFat.remove(RPT_CUSTOM_FILE);
    }
  }
  if (!saved || parsed <= 0) {
    webError(c, saved ? 400 : 507, saved ? "CSV parsed 0 valid repeaters" : "could not store custom CSV");
    if (screen == SCR_WEB) drawWeb();
    return;
  }
  char body[64];
  const int bn = snprintf(body, sizeof(body), "{\"ok\":true,\"count\":%d}", parsed);
  webSaves++;
  webSend(c, 200, "application/json", body, (size_t)bn, nullptr);
  snprintf(webNote, sizeof(webNote), tr("custom repeaters: %d loaded"), parsed);
  if (screen == SCR_WEB) drawWeb();
}

// Bir isteği okur, yanıtlar ve bağlantıyı kapatır
static void webHandle(WiFiClient& c) {
  char method[8] = "", path[96] = "", tok[24] = "", clen[16] = "";
  size_t n = 0;
  bool headDone = false;
  uint32_t t0 = millis();
  while (millis() - t0 < 400 && n < 3000) {             // başlık (kısa 400 ms zaman aşımı, GPS beslenir)
    if (c.available() <= 0) {
      if (!c.connected()) break;
      gpsService(millis());
      yield();
      delay(2);
      continue;
    }
    const int ch = c.read();
    if (ch < 0) continue;
    webBuf[n++] = (char)ch;
    if (n >= 4 && memcmp(webBuf + n - 4, "\r\n\r\n", 4) == 0) { headDone = true; break; }
  }
  if (!headDone) {
    if (n >= 3000) webError(c, 431, "request headers too large");
    c.stop();
    return;
  }
  webBuf[n] = 0;
  sscanf(webBuf, "%7s %95s", method, path);
  const bool isGet  = strcmp(method, "GET") == 0;
  const bool isHead = strcmp(method, "HEAD") == 0;
  const bool isPost = strcmp(method, "POST") == 0;
  if (!isGet && !isHead && !isPost) {
    webError(c, 405, "method not allowed");
    c.stop();
    return;
  }
  if (!webHostOriginOk(webBuf)) {
    webError(c, 403, "forbidden host or origin", isHead);
    c.stop();
    return;
  }
  webHeader(webBuf, "X-Token", tok, sizeof(tok));
  webHeader(webBuf, "Content-Length", clen, sizeof(clen));
  char* q = strchr(path, '?');
  char qs[96] = "";
  if (q) {
    *q = 0;
    snprintf(qs, sizeof(qs), "%s", q + 1);
  }
  // ?t= sorgu belirteci YALNIZCA salt okunur indirme uç noktalarında kabul edilir (POST'larda asla)
  const bool isDownload = !isPost && (strcmp(path, "/api/log.adi") == 0 || strcmp(path, "/api/backup") == 0 ||
                                      strcmp(path, "/api/sstv.bmp") == 0 || strcmp(path, "/api/sstv/bmp") == 0);
  if (isDownload && !tok[0] && qs[0]) {
    snprintf(tok, sizeof(tok), "%.20s", webQ(qs, "t"));
  }
  const bool authed = webToken[0] != 0 && strcmp(tok, webToken) == 0;

  // Akışlı büyük POST uç noktaları (webBuf'a sığmayan gövdeler: OTA .bin & özel röle CSV)
  if (isPost && (strcmp(path, "/api/ota") == 0 || strcmp(path, "/api/repeaters/up") == 0)) {
    webRequests++;
    webNoteDirty = true;
    if (!authed) {
      webError(c, 401, "Not signed in. Reload the page and type the PIN.");
      c.stop();
      return;
    }
    const long want = atol(clen);
    if (strcmp(path, "/api/ota") == 0) webHandleOta(c, want);
    else                               webHandleRepeaterUp(c, want);
    c.stop();
    return;
  }

  size_t blen = 0;
  if (isPost) {
    char te[24] = "";
    webHeader(webBuf, "Transfer-Encoding", te, sizeof(te));
    if (te[0] && !clen[0]) { webError(c, 400, "chunked transfer encoding not supported"); c.stop(); return; }
    const long want = atol(clen);
    if (want < 0 || (size_t)want > WEB_BODY_MAX) { webError(c, 413, "request too large"); c.stop(); return; }
    t0 = millis();
    while (blen < (size_t)want && millis() - t0 < 800) {
      if (c.available() <= 0) {
        if (!c.connected()) break;
        gpsService(millis());
        yield();
        delay(2);
        continue;
      }
      const int ch = c.read();
      if (ch >= 0) webBuf[blen++] = (char)ch;
    }
    if (blen < (size_t)want) { webError(c, 400, "incomplete request"); c.stop(); return; }
  }
  webBuf[blen] = 0;
  webRequests++;
  webNoteDirty = true;

  if (!isPost && (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0)) {
    const char* const part[3] = {WEB_PAGE, uiLang == LANG_TR ? WEB_PAGE_TR : "", WEB_PAGE_END};
    webSend(c, 200, "text/html; charset=utf-8", nullptr, strlen(part[0]) + strlen(part[1]) + strlen(part[2]), nullptr, true);      // yalnızca başlık
    for (int i = 0; i < 3 && !isHead; i++) if (!webWriteAll(c, (const uint8_t*)part[i], strlen(part[i]))) break;
  } else if (isPost && strcmp(path, "/api/login") == 0) {
    // Kesin 6 haneli PIN kontrolü (sessiz kırpma yok)
    size_t s0 = 0, s1 = blen;
    while (s0 < s1 && (webBuf[s0] == ' ' || webBuf[s0] == '\t' || webBuf[s0] == '\r' || webBuf[s0] == '\n')) s0++;
    while (s1 > s0 && (webBuf[s1 - 1] == ' ' || webBuf[s1 - 1] == '\t' || webBuf[s1 - 1] == '\r' || webBuf[s1 - 1] == '\n')) s1--;
    const size_t pinLen = s1 - s0;
    bool allDigits = (pinLen == 6);
    for (size_t i = s0; i < s1 && allDigits; i++) if (!isdigit((unsigned char)webBuf[i])) allDigits = false;
    if (webLocked) {
      webError(c, 423, "Too many wrong PINs. On the device leave the WEB SETUP page and open it again.");
    } else if (allDigits && memcmp(webBuf + s0, webPin, 6) == 0) {
      char body[64];
      snprintf(webToken, sizeof(webToken), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
      webFails = 0;
      const int bn = snprintf(body, sizeof(body), "{\"ok\":true,\"token\":\"%s\"}", webToken);
      webSend(c, 200, "application/json", body, (size_t)bn, nullptr);
      webSetNote("a browser signed in");
    } else {
      webFails++;
      if (webFails >= 5) { webLocked = true; webToken[0] = 0; webSetNote("LOCKED: 5 wrong PINs"); }
      else               webSetNote("wrong PIN entered");
      webError(c, 403, webLocked ? "Too many wrong PINs. On the device leave the WEB SETUP page and open it again." : "Wrong PIN.");
    }
  } else if (strncmp(path, "/api/", 5) == 0 && !authed) {
    webError(c, 401, "Not signed in. Reload the page and type the PIN.", isHead);
  } else if (!isPost && strcmp(path, "/api/diag") == 0) {
    const size_t len = webDiagJson();
    if (len >= WEB_BUF - 1) webError(c, 500, "response truncated", isHead);
    else webSend(c, 200, "application/json", webBuf, len, nullptr, isHead);
  } else if (!isPost && strcmp(path, "/api/config") == 0) {
    const size_t len = webConfigJson(false);
    if (len >= WEB_BUF - 1) webError(c, 500, "config JSON truncated", isHead);
    else webSend(c, 200, "application/json", webBuf, len, nullptr, isHead);
  } else if (!isPost && strcmp(path, "/api/backup") == 0) {
    const size_t len = webConfigJson(true);
    if (len >= WEB_BUF - 1) webError(c, 500, "backup JSON truncated", isHead);
    else {
      webSend(c, 200, "application/json", webBuf, len, "Content-Disposition: attachment; filename=\"hamdeck-backup.json\"\r\n", isHead);
      if (!isHead) webSetNote("backup downloaded");
    }
  } else if (!isPost && strcmp(path, "/api/log.adi") == 0) {        // defterin tamamı, ADIF
    char rec[512], head[240];
    size_t total = 0;
    qsoLoad();
    for (int i = -1; i < qsoCount; i++) total += qsoAdif(i, rec, sizeof(rec));
    const int hn = snprintf(head, sizeof(head), "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\nContent-Length: %u\r\nConnection: close\r\nCache-Control: no-store\r\n"
                            "Content-Disposition: attachment; filename=\"hamdeck-log.adi\"\r\n\r\n", (unsigned)total);
    const size_t hnLen = (hn < 0) ? 0 : ((size_t)hn >= sizeof(head) ? sizeof(head) - 1 : (size_t)hn);
    bool ok = webWriteAll(c, (const uint8_t*)head, hnLen);
    if (ok && !isHead) {
      for (int i = -1; i < qsoCount && ok; i++) {
        const size_t n2 = qsoAdif(i, rec, sizeof(rec));
        ok = webWriteAll(c, (const uint8_t*)rec, n2);
      }
    }
    if (ok && !isHead) {
      webSetNote("logbook downloaded (ADIF)");
      Serial.printf("Web paneli: defter indirildi (%d kayit)\n", qsoCount);
    }
  } else if (!isPost && (strcmp(path, "/api/sstv.bmp") == 0 || strcmp(path, "/api/sstv/bmp") == 0)) {      // galeri resmi (ya da en yeni alınan)
    sstvGalLoad();
    uint32_t id = (uint32_t)atol(webQ(qs, "id"));
    if (id == 0) for (int i = sstvItemN - 1; i >= 0; i--) if (sstvItems[i].kind == SSTV_K_RX) { id = sstvItems[i].id; break; }
    if (!sstvWebBmp(c, id, webQ(qs, "th")[0] == '1', isHead)) webError(c, 404, "No such SSTV picture.", isHead);
    else if (!isHead && webQ(qs, "th")[0] != '1') webSetNote("SSTV picture downloaded");
  } else if (!isPost && strcmp(path, "/api/sstv/list") == 0) {
    sstvGalLoad();
    size_t n2 = 0;
    const size_t cap = WEB_BUF - 64;
    n2 += snprintf(webBuf + n2, cap - n2, "{\"ok\":true,\"tx\":\"%s\",\"sel\":%ld,\"modes\":[", sstvTxOn ? "sending" : sstvTxCountMs ? "starting" : sstvTxFromWeb ? "waiting" : "idle", (long)sstvTxSel);
    for (int i = 0; i < SSTV_TX_MODES; i++) n2 += snprintf(webBuf + n2, cap - n2, "%s\"%s\"", i ? "," : "", SSTV_MODE[SSTV_TX_MODE[i]].name);
    n2 += snprintf(webBuf + n2, cap - n2, "],\"mode\":%d,\"items\":[", (int)sstvTxModeIdx);
    for (int i = sstvItemN - 1; i >= 0 && n2 < cap - 200; i--) {
      const SstvItem& it = sstvItems[i];
      char tm[20], note[48];
      sstvFmtTime(tm, sizeof(tm), it.unix);
      size_t k = 0;
      for (const char* p = it.note; *p && k < sizeof(note) - 2; p++) if (*p != '"' && *p != '\\' && (unsigned char)*p >= 32) note[k++] = *p;
      note[k] = 0;
      n2 += snprintf(webBuf + n2, cap - n2, "%s{\"id\":%lu,\"rx\":%s,\"time\":\"%s\",\"mode\":\"%s\",\"sent\":%d,\"note\":\"%s\",\"rows\":%d}", i == sstvItemN - 1 ? "" : ",",
                     (unsigned long)it.id, it.kind == SSTV_K_RX ? "true" : "false", tm, it.mode >= 0 && it.mode < SSTV_MODES ? SSTV_MODE[it.mode].name : "-", (int)it.sent, note, (int)it.rows);
    }
    n2 += snprintf(webBuf + n2, cap - n2, "]}");
    webSend(c, 200, "application/json", webBuf, n2, nullptr, isHead);
  } else if (isPost && strcmp(path, "/api/sstv/up") == 0) {             // yükleme: 320x256 RGB565 parçalar, sonra done=1 (gövde: ad)
    if (sstvUpBuf == nullptr) sstvUpBuf = (uint16_t*)ps_malloc(sizeof(uint16_t) * SSTV_W * SSTV_H);
    if (sstvUpBuf == nullptr) { webError(c, 500, "no memory"); }
    else if (webQ(qs, "done")[0] == '1') {
      char name[24];
      size_t k = 0;
      for (size_t i = 0; i < blen && k < sizeof(name) - 1; i++) { const char ch = webBuf[i]; if ((unsigned char)ch >= 32 && ch != '"' && ch != '\\') name[k++] = ch; }
      name[k] = 0;
      if (sstvUpBytes < sizeof(uint16_t) * SSTV_W * SSTV_H) webError(c, 400, "picture incomplete");
      else {
        lcd.fillScreen(TFT_BLACK);                          // büyük FFat yazımında RGB LCD kaymasını önle
        const uint32_t id = sstvGalAdd(SSTV_K_USER, -1, SSTV_H, name[0] ? name : "upload", sstvUpBuf);
        sstvUpBytes = 0;
        if (id == 0) webError(c, 507, "could not store the picture (storage full?)");
        else { char body[48]; const int bn = snprintf(body, sizeof(body), "{\"ok\":true,\"id\":%lu}", (unsigned long)id); webSend(c, 200, "application/json", body, (size_t)bn, nullptr); snprintf(webNote, sizeof(webNote), "SSTV picture uploaded"); }
        c.stop();
        if (screen == SCR_WEB) drawWeb();
        return;
      }
    } else {
      const char* offStr = webQ(qs, "off");
      char* endp = nullptr;
      const long offSigned = strtol(offStr, &endp, 10);
      const size_t total = sizeof(uint16_t) * SSTV_W * SSTV_H;
      if (!offStr[0] || endp == offStr || *endp != '\0' || offSigned < 0 ||
          (size_t)offSigned > total || blen > total - (size_t)offSigned || (offSigned & 1)) {
        webError(c, 400, "bad part");
      } else {
        const size_t off = (size_t)offSigned;
        if (off == 0) sstvUpBytes = 0;
        memcpy((uint8_t*)sstvUpBuf + off, webBuf, blen);
        if (off == sstvUpBytes) sstvUpBytes = off + blen;
        webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr);
      }
    }
  } else if (!isPost && strcmp(path, "/api/radio") == 0) {             // telsiz günlüğü ve kayıtları (58_yardimci_telsiz_kayit.ino)
    const size_t n2 = rlWebJson(webBuf, WEB_BUF);
    webSend(c, 200, "application/json", webBuf, n2, nullptr, isHead);
  } else if (!isPost && strcmp(path, "/api/radio/wav") == 0) {
    const char* ids = webQ(qs, "id");
    if (!isdigit((unsigned char)ids[0]) || !rlWebWav(c, (uint32_t)strtoul(ids, nullptr, 10), isHead)) webError(c, 404, "No such recording.", isHead);
    else if (!isHead) webSetNote("radio recording downloaded");
  } else if (!isPost && strcmp(path, "/api/keyer") == 0) {             // hafızalı keyer (56_keyer.ino)
    const size_t n2 = kyWebJson(webBuf, WEB_BUF);
    webSend(c, 200, "application/json", webBuf, n2, nullptr);
  } else if (isPost && strcmp(path, "/api/keyer/cw") == 0) {
    const char* ms = webQ(qs, "m");
    const int mi = (ms[0] >= '0' && ms[0] <= '4' && ms[1] == 0) ? ms[0] - '0' : -1;
    if (mi < 0) webError(c, 400, "bad memory number");
    else if (!kyWebSetText(mi, webBuf, blen)) webError(c, 400, "only A-Z 0-9 / ? . , = and prosigns like [AR], 60 characters at most");
    else { webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr); webSetNote("keyer CW memory saved"); }
  } else if (isPost && strcmp(path, "/api/keyer/wpm") == 0) {
    const char* vs = webQ(qs, "v");
    char* endp = nullptr;
    const long wv = strtol(vs, &endp, 10);
    if (!vs[0] || endp == vs || *endp != '\0' || !kyWebSetWpm((int)wv)) webError(c, 400, "speed must be 5 to 40 WPM");
    else webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr);
  } else if (isPost && strcmp(path, "/api/keyer/up") == 0) {           // ses: 16 kHz mono 8 bit parçalar, sonra done=1&len=toplam
    const char* ms = webQ(qs, "m");
    const int mi = (ms[0] >= '0' && ms[0] <= '4' && ms[1] == 0) ? ms[0] - '0' : -1;
    if (mi < 0) webError(c, 400, "bad memory number");
    else if (webQ(qs, "done")[0] == '1') {
      const long total = atol(webQ(qs, "len"));
      lcd.fillScreen(TFT_BLACK);                            // büyük FFat yazımında RGB LCD kaymasını önle
      const int r = total > 0 ? kyWebDone(mi, (size_t)total) : 1;
      if (r == 0) { webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr); snprintf(webNote, sizeof(webNote), tr("keyer voice memory %d uploaded"), mi + 1); webNoteDirty = true; }
      else webError(c, r == 1 ? 400 : 507, r == 1 ? "recording incomplete" : "could not store the recording (storage full?)");
      c.stop();
      showScreen(screen);
      return;
    } else {
      const char* offStr = webQ(qs, "off");
      char* endp = nullptr;
      const long offSigned = strtol(offStr, &endp, 10);
      if (!offStr[0] || endp == offStr || *endp != '\0' || offSigned < 0 || blen == 0 || !kyWebPart(mi, (size_t)offSigned, (const uint8_t*)webBuf, blen)) webError(c, 400, "bad part (too long, or the device is sending)");
      else webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr);
    }
  } else if (isPost && strcmp(path, "/api/keyer/del") == 0) {
    const char* ms = webQ(qs, "m");
    const int mi = (ms[0] >= '0' && ms[0] <= '4' && ms[1] == 0) ? ms[0] - '0' : -1;
    if (mi < 0 || !kyWebDelete(mi)) webError(c, 400, "bad memory number, or the device is sending");
    else { webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr); webSetNote("keyer voice memory deleted"); }
  } else if (isPost && strcmp(path, "/api/sstv/del") == 0) {
    sstvGalLoad();
    const uint32_t id = (uint32_t)atol(webQ(qs, "id"));
    if (sstvGalFind(id) < 0) webError(c, 404, "No such SSTV picture.");
    else { sstvGalDelete(id); if (sstvTxSel == (int32_t)id) { sstvTxSel = -1; sstvTxFromWeb = false; } webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr); webSetNote("SSTV picture deleted"); }
  } else if (isPost && strcmp(path, "/api/sstv/send") == 0) {           // gönderim isteği: cihazda START ile onaylanır
    sstvGalLoad();
    const long id = atol(webQ(qs, "id"));
    const int mi = atoi(webQ(qs, "mode"));
    if ((id > 0 && sstvGalFind((uint32_t)id) < 0) || (id <= 0 && id != -1 && id != -2) || mi < 0 || mi >= SSTV_TX_MODES) webError(c, 400, "bad picture or mode");
    else if (sstvTxOn || sstvTxCountMs) webError(c, 409, "the device is sending a picture now");
    else {
      sstvTxSel = (int32_t)id;
      if (sstvTxModeIdx != (uint8_t)mi) { sstvTxModeIdx = (uint8_t)mi; sstvTxSaveSettings(); }
      sstvTxFromWeb = true;
      webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr);
      webSetNote("SSTV: confirm on the SSTV SEND page");
    }
  } else if (isPost && strcmp(path, "/api/repeaters/reset") == 0) {
    if (meshFsReady()) {
      FsLockGuard g;
      if (g.locked) FFat.remove(RPT_CUSTOM_FILE);
    }
    rptCustom = false;
    rptLoaded = false;
    if (rpts != nullptr) { rptLoadFile(); rptSort(); }
    webSaves++;
    webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr);
    webSetNote("repeater list reset to default");
  } else if (isPost && (strcmp(path, "/api/log") == 0 || strcmp(path, "/api/log/clear") == 0)) {
    char err[96] = "";
    bool ok = false;
    qsoLoad();
    if (path[8] != 0) {                                   // /api/log/clear
      if (strcmp(webBuf, "CLEAR") == 0) { qsoCount = 0; qsoSel = -1; qsoPage = 0; qsoDirty = true; ok = true; }
      else snprintf(err, sizeof(err), "not confirmed");
    } else {
      JsonDocument doc(&psramAllocator);
      if (deserializeJson(doc, webBuf, blen)) snprintf(err, sizeof(err), "not valid JSON");
      else ok = qsoAdd(doc["call"] | "", doc["freq"] | 0.0, doc["mode"] | -1, doc["sent"] | "", doc["rcvd"] | "", doc["note"] | "", err, sizeof(err)) >= 0;
    }
    if (ok) {
      lcd.fillScreen(TFT_BLACK);                          // (dosyaya yazarken ekran titrer)
      ok = qsoSave();
      if (!ok) snprintf(err, sizeof(err), "could not store the logbook on the device");
    }
    if (ok) { webSaves++; webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr); snprintf(webNote, sizeof(webNote), path[8] ? "logbook cleared" : "contact added to the logbook"); }
    else    { webError(c, 400, err); snprintf(webNote, sizeof(webNote), "a change was refused"); }
    c.stop();
    if (screen == SCR_WEB) drawWeb();
    return;
  } else if (isPost && (strcmp(path, "/api/config") == 0 || strcmp(path, "/api/restore") == 0)) {
    char err[96] = "";
    if (webApply(webBuf, blen, err, sizeof(err))) {
      webSaves++;
      webSend(c, 200, "application/json", "{\"ok\":true}", 11, nullptr);
      snprintf(webNote, sizeof(webNote), strcmp(path, "/api/restore") == 0 ? "backup restored" : "settings saved");
      Serial.println("Web paneli: ayarlar kaydedildi");
      c.stop();
      if (screen == SCR_WEB) drawWeb();                   // (kayıt sırasında ekran siyaha alınmıştı)
      return;
    }
    webError(c, 400, err);
    webSetNote("a change was refused");
  } else {
    webError(c, 404, "not found", isHead);
  }
  c.stop();
}

// Ana döngüden: sayfa açıkken gelen bağlantıları karşılar; sayfadan çıkılınca sunucuyu kapatır
static void webService() {
  if (!webOn) return;
  if (screen != SCR_WEB) { webStop(); return; }
  WiFiClient c = webServer.accept();
  if (c) webHandle(c);
  if (otaArmedUntil != 0) {
    const uint32_t now = millis();
    if ((int32_t)(now - otaArmedUntil) >= 0) {
      otaArmedUntil = 0;
      drawWebOtaButton();
      webSetNote("OTA disarmed (timeout)");
    } else if (now - otaLastDrawMs >= 1000) {
      otaLastDrawMs = now;
      drawWebOtaButton();
    }
  }
  if (webNoteDirty) { webNoteDirty = false; drawWebStatus(); }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_80_web() {
  static_assert(std::is_trivially_copyable<RptUser>::value, "RptUser PSRAM'e sifirlanarak konur");
  mt12_nRpt = (RptUser*)memTab((sizeof(RptUser) * (RPT_USER_MAX)));
}