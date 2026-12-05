import fs from 'node:fs/promises';import {canonical} from '../docs/assets/model.mjs';
const files=process.argv.slice(2);if(files.length!==3){console.error('Usage: node scripts/compare-evidence.mjs serial.jsonl mqttx.jsonl dashboard-export.json');process.exit(2)}
async function records(path){const text=await fs.readFile(path,'utf8');try{const value=JSON.parse(text);if(Array.isArray(value))return value;if(Array.isArray(value.events))return value.events;return [value]}catch{return text.split(/\r?\n/).filter(x=>x.trim().startsWith('{')).map(x=>JSON.parse(x))}}
const lists=await Promise.all(files.map(records));
const clean=x=>Object.fromEntries(Object.entries(x).filter(([k])=>!['received_at','transport_retained','observed_source'].includes(k)));
const maps=lists.map(rows=>new Map(rows.filter(x=>x.event_id).map(x=>[x.event_id,canonical(clean(x))])));
const [serial,mqttx,dashboard]=maps;const matches=[],missingMqttx=[],missingDashboard=[],conflicts=[];
for(const [id,body] of serial){if(!mqttx.has(id))missingMqttx.push(id);if(!dashboard.has(id))missingDashboard.push(id);if((mqttx.has(id)&&mqttx.get(id)!==body)||(dashboard.has(id)&&dashboard.get(id)!==body))conflicts.push(id);else if(mqttx.has(id)&&dashboard.has(id))matches.push(id)}
const report={category:'provided_log_payload_comparison',generated_at:new Date().toISOString(),files,counts:{serial:serial.size,mqttx:mqttx.size,dashboard:dashboard.size,three_way_matches:matches.length},matches,missing_mqttx:missingMqttx,missing_dashboard:missingDashboard,conflicts,complete:serial.size>0&&matches.length===serial.size,provenance_note:'Payload equality only; inspect original log provenance. No missing events have been invented.'};
await fs.mkdir('results',{recursive:true});await fs.writeFile('results/correlated-summary.json',JSON.stringify(report,null,2));console.log(JSON.stringify(report,null,2));if(!report.complete)process.exitCode=1;
