export const STATES=['IDLE','PRECHECK','WAIT_HOOK','WAIT_CAP','WAIT_RING','WAIT_TWIST','FAULT_LATCHED','REVIEW_PENDING','END'];
export const EVENTS=['start','reset','hook','cap','ring','twist','fault','help','continue','ambiguous'];
export const RESULTS=['accepted','duplicate_ignored','wrong_order','ambiguous','fault_injected','blocked','decision_recorded','precheck_rejected','ended','aborted','ignored'];
const own=(o,k)=>Object.hasOwn(o,k), uint=x=>Number.isInteger(x)&&x>=0&&x<=4294967295;
const id=x=>typeof x==='string'&&/^[a-zA-Z0-9_-]{1,64}$/.test(x);
const obj=x=>x!==null&&typeof x==='object'&&!Array.isArray(x);
function common(d){
 if(!obj(d)||d.schema_ver!==1||!id(d.run_id)||!id(d.device_id)||!id(d.boot_id))throw Error('invalid identity/schema');
}
function snapshot(d){
 if(!(d.session_id===null||id(d.session_id))||!uint(d.progress)||d.progress>4||typeof d.fault_latched!=='boolean')throw Error('invalid snapshot');
 if(![null,'normal_events_complete','fault_response_complete'].includes(d.outcome)||d.assessment!=='unreviewed')throw Error('invalid outcome/assessment');
 if(!['guided','autonomous'].includes(d.mode)||!['normal','fault'].includes(d.scenario)||typeof d.firmware_ver!=='string'||d.firmware_ver.length>32||!uint(d.elapsed_ms))throw Error('invalid metadata');
 if(d.first_fault!==null&&(!obj(d.first_fault)||!['wrong_order','ambiguous','fault_injected'].includes(d.first_fault.reason)||!uint(d.first_fault.seq)||d.first_fault.seq===0))throw Error('invalid first_fault');
 if(d.first_decision!==null&&(!obj(d.first_decision)||!['help','continue'].includes(d.first_decision.choice)||!uint(d.first_decision.seq)||d.first_decision.seq===0||!uint(d.first_decision.elapsed_ms)))throw Error('invalid first_decision');
 if(d.fault_latched!==(d.first_fault!==null)||d.fault_latched!==(d.scenario==='fault'))throw Error('inconsistent fault');
 if(d.outcome==='normal_events_complete'&&(d.progress!==4||d.fault_latched))throw Error('inconsistent normal outcome');
 if(d.outcome==='fault_response_complete'&&!d.fault_latched)throw Error('inconsistent fault outcome');
}
export function validate(kind,d){
 common(d);
 if(kind==='status'){
  if(typeof d.online!=='boolean')throw Error('invalid online');
  if(!d.online&&!own(d,'status_seq'))return d; // minimal LWT
  snapshot(d);
  if(!STATES.includes(d.state)||!uint(d.last_seq)||!uint(d.status_seq)||d.status_seq===0||!uint(d.uptime_ms)||!uint(d.dropped_count))throw Error('invalid status');
  if(d.session_id===null&&(d.state!=='IDLE'||d.last_seq!==0))throw Error('invalid idle');
  if(own(d,'control_revision')&&(!uint(d.control_revision)||!(d.last_command_id===null||(typeof d.last_command_id==='string'&&/^[a-zA-Z0-9-]{1,36}$/.test(d.last_command_id)))))throw Error('invalid control revision');
 }else if(kind==='event'){
  snapshot(d);
  if(!id(d.session_id)||!uint(d.seq)||d.seq===0||!['virtual_button','mqtt_command'].includes(d.source)||!EVENTS.includes(d.event)||!RESULTS.includes(d.result)||!STATES.includes(d.state_before)||!STATES.includes(d.state_after)||d.wall_time!==null)throw Error('invalid event');
  if(d.source==='mqtt_command'&&(typeof d.command_id!=='string'||!/^[a-zA-Z0-9-]{1,36}$/.test(d.command_id)))throw Error('invalid command id');
  if(d.event_id!==`${d.device_id}-${d.boot_id}-${d.session_id}-${d.seq}`)throw Error('event_id mismatch');
  if(!Array.isArray(d.raw_inputs)||!d.raw_inputs.length||d.raw_inputs.length>9||d.raw_inputs.some(x=>!EVENTS.slice(0,9).includes(x))||new Set(d.raw_inputs).size!==d.raw_inputs.length)throw Error('invalid input batch');
 }else throw Error('unknown message kind');
 return d;
}
export const canonical=x=>JSON.stringify(x,(_,v)=>obj(v)?Object.fromEntries(Object.keys(v).sort().map(k=>[k,v[k]])):v);
export class Telemetry {
 constructor(run,device,source='live_mqtt'){this.run=run;this.device=device;this.source=source;this.boot=null;this.retired=new Set;this.status=null;this.statusAt=0;this.confirmed=false;this.connected=false;this.events=[];this.ids=new Map;this.sequences=new Map;this.sessions=new Map;this.maxStatus=new Map;this.sessionHigh=new Map;this.metrics={invalid:0,duplicate:0,conflict:0,overflow:0,retired:0};}
 ingest(topic,payload,retained=false,now=Date.now()){
  try{
   if(typeof payload!=='string'||new TextEncoder().encode(payload).length>2048)throw Error('oversized');
   const base=`pdcl/v1/${this.run}/${this.device}/`,kind=topic===base+'event'?'event':topic===base+'status'?'status':null;
   if(!kind)throw Error('wrong topic');const d=validate(kind,JSON.parse(payload));
   if(d.run_id!==this.run||d.device_id!==this.device)throw Error('wrong run/device');
   if(kind==='event'){
    if(retained)throw Error('retained event');
    const text=canonical(d),prior=this.ids.get(d.event_id),seqKey=`${d.boot_id}/${d.session_id}/${d.seq}`;
    if(prior){if(prior===text)this.metrics.duplicate++;else this.metrics.conflict++;return false;}
    if(this.sequences.has(seqKey)){this.metrics.conflict++;return false;}
    if(this.events.length>=1000){this.metrics.overflow++;return false;}
    this.ids.set(d.event_id,text);this.sequences.set(seqKey,d.event_id);
    const record={...d,received_at:new Date(now).toISOString(),transport_retained:retained,observed_source:this.source};this.events.push(record);
    const key=`${d.boot_id}/${d.session_id}`;if(!this.sessions.has(key))this.sessions.set(key,[]);this.sessions.get(key).push(record);return true;
   }
   if(this.retired.has(d.boot_id)){this.metrics.retired++;return false;}
   if(!d.online){if(this.boot===d.boot_id){this.status={...this.status,online:false};return true;}return false;}
   const prev=this.maxStatus.get(d.boot_id)||0;
   if(d.status_seq<=prev)return false;
   if(d.session_id!==null){const k=`${d.boot_id}/${d.session_id}`;this.sessionHigh.set(k,Math.max(this.sessionHigh.get(k)||0,d.last_seq));}
   if(retained){
    if(this.confirmed||this.status)return false;
    this.status=d;this.boot=d.boot_id;this.statusAt=now;this.maxStatus.set(d.boot_id,d.status_seq);return true;
   }
   if(this.boot&&this.boot!==d.boot_id)this.retired.add(this.boot);
   this.boot=d.boot_id;this.confirmed=true;this.status=d;this.statusAt=now;this.maxStatus.set(d.boot_id,d.status_seq);return true;
  }catch{this.metrics.invalid++;return false;}
 }
 freshness(now=Date.now()){
  if(!this.connected)return 'disconnected';if(!this.status)return 'waiting';
  if(!this.status.online)return 'offline';if(!this.confirmed)return 'snapshot';
  return now-this.statusAt>10000?'stale':'online';
 }
 get currentEvents(){return this.status?this.sessions.get(`${this.status.boot_id}/${this.status.session_id}`)||[]:[];}
 get missing(){let count=0;const keys=new Set([...this.sessions.keys(),...this.sessionHigh.keys()]);for(const k of keys){const es=this.sessions.get(k)||[];const high=Math.max(this.sessionHigh.get(k)||0,...es.map(e=>e.seq));count+=Math.max(0,high-es.length);}return count;}
 export(){return {schema_ver:1,source:this.source,exported_at:new Date().toISOString(),config:{run_id:this.run,device_id:this.device},status:this.status,confirmed:this.confirmed,metrics:{...this.metrics,missing:this.missing},history_incomplete:true,events:this.events};}
}
