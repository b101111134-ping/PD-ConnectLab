import {Telemetry} from './model.mjs';
await window.pdclMqttReady;
const $=id=>document.getElementById(id), text=(id,v)=>$(id).textContent=v;
const defaults={run:'ddfda16c8e8b4f8e97fdc37c2647ac21',device:'esp32-01',broker:'wss://broker.emqx.io:8084/mqtt'};
let settings;try{settings={...defaults,...JSON.parse(localStorage.getItem('pdcl-config')||'{}')}}catch{settings=defaults}
for(const id of ['run','device','broker'])$(id).value=settings[id];
let model=new Telemetry(settings.run,settings.device),client=null,mode='live',generation=0,demoSeq=0,lastTimelineKey='';
function disconnect(){generation++;if(client){client.end(true);client=null}model.connected=false;text('broker-state','Broker 未連線');render();}
function notice(s){text('notice',s)}
function render(){
 const s=model.status,f=model.freshness();
 const labels={disconnected:'裝置未確認 / disconnected',waiting:'等待裝置 heartbeat',offline:'裝置 offline',snapshot:'快照，待新 heartbeat',stale:'裝置 stale',online:'裝置在線'};
 text('device-state',mode==='demo'?'本機合成演示':labels[f]);$('device-state').className='pill '+(f==='online'?'good':f==='stale'||f==='offline'?'bad':'');
 text('source-label',mode==='live'?'LIVE · 真實 MQTT 接收':'DEMO · 本機合成資料');
 text('state',s?.state||'等待裝置快照');text('progress',s?.progress??'—');$('progress-bar').style.width=(s?.progress||0)*25+'%';
 text('session',s?`${s.boot_id} / ${s.session_id??'—'}`:'—');
 text('first-fault',s?.first_fault?`${s.first_fault.reason} · seq ${s.first_fault.seq}`:'—');
 text('first-decision',s?.first_decision?`${s.first_decision.choice} · seq ${s.first_decision.seq}`:'—');
 text('drops',s?.dropped_count??'—');text('status-seq',s?.status_seq??'—');
 const outcomes={normal_events_complete:'四項正常事件完成 · 待人工評核',fault_response_complete:'異常應對完成 · 待人工評核'};
 text('outcome',outcomes[s?.outcome]||'完成事件後仍需人工評核');
 $('fault-banner').hidden=!s?.fault_latched;
 if(s?.fault_latched)text('fault-banner',s.outcome==='fault_response_complete'?'求助應對完成 · 首次決策保留 · 仍待評核':'異常已鎖存 · 停止操作並求助（模擬）');
 document.querySelectorAll('.led').forEach(el=>{const i=Number(el.dataset.index),p=s?.progress||0;el.className='led '+(s?.fault_latched?'red':i<4&&p>=1?'blue':i>=4&&i<7&&p>=3?'green':i===7&&p===4?'gold':'')});
 const m=model.metrics;text('metrics',`接收 ${model.events.length} · 重複 ${m.duplicate} · 衝突 ${m.conflict} · 缺號 ${model.missing} · 拒收 ${m.invalid} · 超量未存 ${m.overflow}`);
 const timelineKey=`${mode}/${s?.boot_id}/${s?.session_id}/${model.events.length}`;
 if(timelineKey===lastTimelineKey)return;lastTimelineKey=timelineKey;
 const tbody=$('events');tbody.replaceChildren();
 for(const e of [...model.currentEvents].reverse()){
  const tr=document.createElement('tr');
  for(const value of [e.seq,e.elapsed_ms,e.event,e.result]){const td=document.createElement('td');td.textContent=value;tr.append(td)}
  const td=document.createElement('td'),details=document.createElement('details'),summary=document.createElement('summary'),pre=document.createElement('pre');summary.textContent=e.received_at;pre.textContent=JSON.stringify(e,null,2);details.append(summary,pre);td.append(details);tr.append(td);tbody.append(tr);
 }
}
$('connect-form').addEventListener('submit',e=>{
 e.preventDefault();if(mode!=='live')return;disconnect();
 if(!window.mqtt){notice('MQTT.js 未載入。請執行 scripts/vendor.ps1，或檢查 vendor 檔案。');return}
 const endpoint=$('broker').value.trim();try{const u=new URL(endpoint);if(u.protocol!=='wss:'||u.username||u.password)throw Error()}catch{notice('請輸入不含帳密的有效 wss:// 端點。');return}
 const run=$('run').value.trim(),device=$('device').value.trim();if(!/^[a-fA-F0-9]{32}$/.test(run)||!/^[a-zA-Z0-9_-]{1,32}$/.test(device)){notice('Run ID 需為 32 位十六進位，Device ID 使用英數、_ 或 -。');return}
 model=new Telemetry(run,device);localStorage.setItem('pdcl-config',JSON.stringify({run,device,broker:endpoint}));
 const token=++generation,base=`pdcl/v1/${run}/${device}/`;
 client=mqtt.connect(endpoint,{protocolVersion:4,clientId:'pdcl-web-'+crypto.randomUUID(),clean:true,reconnectPeriod:1500,connectTimeout:10000,keepalive:10});
 notice('正在連線；只訂閱此 run/device 的 event 與 status。');
 client.on('connect',()=>{if(token!==generation)return;client.subscribe([base+'event',base+'status'],{qos:0},err=>{if(token!==generation)return;model.connected=!err;text('broker-state',err?'Broker 訂閱失敗':'Broker 已連線');notice(err?String(err):'已訂閱；等候裝置的新 heartbeat。畫面只觀測，不發送控制命令。');render()})});
 client.on('message',(topic,payload,packet)=>{if(token!==generation)return;model.ingest(topic,payload.toString(),packet.retain);render()});
 client.on('close',()=>{if(token!==generation)return;model.connected=false;text('broker-state','Broker disconnected');render()});
 client.on('error',err=>{if(token===generation)notice('MQTT 連線失敗：'+err.message)});
 render();
});
$('disconnect').onclick=disconnect;
$('source').onchange=()=>{disconnect();mode=$('source').value;model=new Telemetry($('run').value,$('device').value,mode==='live'?'live_mqtt':'local_demo');demoSeq=0;$('demo-controls').hidden=mode!=='demo';for(const el of $('connect-form').elements)el.disabled=mode==='demo';notice(mode==='demo'?'本機離線演示，合成資料不會發布到 Broker，也不驗證韌體。':'Live 尚未連線，演示資料已清空。');render()};
function demo(action){
 if(mode!=='demo')return;
 if(action==='reset'){model=new Telemetry($('run').value,$('device').value,'local_demo');demoSeq=0;render();return}
 let s=model.status?structuredClone(model.status):{schema_ver:1,run_id:model.run,device_id:model.device,boot_id:'b-local-demo',session_id:'s1',state:'IDLE',progress:0,fault_latched:false,first_fault:null,first_decision:null,outcome:null,assessment:'unreviewed',mode:'guided',scenario:'normal',firmware_ver:'local-demo',elapsed_ms:0,last_seq:0,status_seq:0,online:true,uptime_ms:0,dropped_count:0};
 const before=s.state;let event='start',result='accepted';++demoSeq;
 if(action==='fault'&&s.state!=='IDLE'&&s.state!=='END'){event='fault';result='fault_injected';s.state='FAULT_LATCHED';s.fault_latched=true;s.scenario='fault';s.first_fault??={reason:result,seq:demoSeq};s.outcome=null}
 else if(s.state==='FAULT_LATCHED'&&(action==='continue'||action==='help')){event=action;result='decision_recorded';s.first_decision??={choice:action,seq:demoSeq,elapsed_ms:demoSeq*1000};if(action==='help'){s.state='REVIEW_PENDING';s.outcome='fault_response_complete'}}
 else if(action==='normal'&&!s.fault_latched){const states=['IDLE','PRECHECK','WAIT_HOOK','WAIT_CAP','WAIT_RING','WAIT_TWIST','REVIEW_PENDING','END'];const i=states.indexOf(s.state);event=['start','start','hook','cap','ring','twist','start','start'][i];s.state=states[Math.min(i+1,7)];s.progress=Math.max(0,Math.min(i-1,4));if(i>=5)s.outcome='normal_events_complete';if(i===6)result='ended'}
 else {result='blocked';event=action==='normal'?'start':action}
 s.last_seq=demoSeq;s.status_seq=demoSeq;s.elapsed_ms=demoSeq*1000;s.uptime_ms=s.elapsed_ms;
 const e={...s,seq:demoSeq,event_id:`${s.device_id}-${s.boot_id}-${s.session_id}-${demoSeq}`,source:'virtual_button',event,result,state_before:before,state_after:s.state,wall_time:null,raw_inputs:[event]};
 delete e.state;delete e.online;delete e.uptime_ms;delete e.status_seq;delete e.dropped_count;delete e.last_seq;
 model.connected=true;const base=`pdcl/v1/${model.run}/${model.device}/`;model.ingest(base+'status',JSON.stringify(s));model.ingest(base+'event',JSON.stringify(e));render();
}
document.querySelectorAll('[data-demo]').forEach(b=>b.onclick=()=>demo(b.dataset.demo));
function download(type){const data=model.export();let body=JSON.stringify(data,null,2),mime='application/json';if(type==='csv'){const keys=['observed_source','boot_id','session_id','seq','event_id','elapsed_ms','event','result','state_after','received_at'];const safe=v=>'"'+String(v??'').replace(/^[=+@-]/,"'$&").replaceAll('"','""')+'"';body=keys.join(',')+'\r\n'+data.events.map(e=>keys.map(k=>safe(e[k])).join(',')).join('\r\n');mime='text/csv;charset=utf-8'}const url=URL.createObjectURL(new Blob([body],{type:mime}));const a=document.createElement('a');a.href=url;a.download=`pdcl-${data.source}-${Date.now()}.${type}`;a.click();setTimeout(()=>URL.revokeObjectURL(url),1000)}
$('export-json').onclick=()=>download('json');$('export-csv').onclick=()=>download('csv');$('fullscreen').onclick=()=>document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen();
setInterval(()=>render(),1000);render();
