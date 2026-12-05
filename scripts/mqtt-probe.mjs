// Dependency-free MQTT 3.1.1 QoS0 probe. Probe data never uses Live topics.
import net from 'node:net';import crypto from 'node:crypto';import fs from 'node:fs/promises';
const run=crypto.randomBytes(16).toString('hex'),topic=`pdcl/probe/${run}`,payload=JSON.stringify({kind:'synthetic_preflight_probe',nonce:run});
const str=s=>{const b=Buffer.from(s);return Buffer.concat([Buffer.from([b.length>>8,b.length&255]),b])};
function packet(type,body){const length=[];let n=body.length;do{let byte=n%128;n=Math.floor(n/128);if(n)byte|=128;length.push(byte)}while(n);return Buffer.concat([Buffer.from([type,...length]),body])}
async function probe(transport){return new Promise(resolve=>{
 let done=false,buffer=Buffer.alloc(0),subscribed=false;const start=Date.now();
 const finish=(pass,detail)=>{if(done)return;done=true;clearTimeout(timer);try{send(Buffer.from([0xe0,0]));close()}catch{}resolve({transport,pass,detail,topic,payload,elapsed_ms:Date.now()-start,received_at:new Date().toISOString()})};
 let send,close;
 function open(){send(packet(0x10,Buffer.concat([str('MQTT'),Buffer.from([4,2,0,10]),str('pdcl-probe-'+transport+'-'+run)])))}
 function receive(chunk){buffer=Buffer.concat([buffer,Buffer.from(chunk)]);while(buffer.length>=2){let len=0,mult=1,p=1,b;do{if(p>=buffer.length)return;b=buffer[p++];len+=(b&127)*mult;mult*=128;if(mult>128**4){finish(false,'malformed MQTT length');return}}while(b&128);if(buffer.length<p+len)return;const type=buffer[0]>>4,body=buffer.subarray(p,p+len);buffer=buffer.subarray(p+len);
  if(type===2){if(body[1]!==0){finish(false,'CONNACK refused');return}send(packet(0x82,Buffer.concat([Buffer.from([0,1]),str(topic),Buffer.from([0])])))}
  if(type===9){subscribed=true;send(packet(0x30,Buffer.concat([str(topic),Buffer.from(payload)])))}
  if(type===3){const n=body.readUInt16BE(0),t=body.subarray(2,2+n).toString(),value=body.subarray(2+n).toString();if(subscribed&&t===topic&&value===payload)finish(true,'subscriber received matching synthetic probe')}
 }}
 const timer=setTimeout(()=>finish(false,'timeout'),12000);
 if(transport==='tcp'){
  const socket=net.connect({host:'broker.emqx.io',port:1883});send=b=>socket.write(b);close=()=>socket.destroy();socket.on('connect',open);socket.on('data',receive);socket.on('error',e=>finish(false,`${e.code}: ${e.message}`));
 }else{
  const socket=new WebSocket('wss://broker.emqx.io:8084/mqtt','mqtt');socket.binaryType='arraybuffer';send=b=>socket.send(b);close=()=>socket.close();socket.addEventListener('open',open);socket.addEventListener('message',e=>receive(e.data));socket.addEventListener('error',()=>finish(false,'WSS connection failed; TLS verification left enabled'));
 }
})}
const results=[];for(const transport of ['tcp','wss'])results.push(await probe(transport));await fs.mkdir('results',{recursive:true});await fs.writeFile('results/mqtt-preflight.json',JSON.stringify({category:'live_network_probe',not_wokwi_evidence:true,results},null,2));console.log(JSON.stringify(results,null,2));if(results.some(r=>!r.pass))process.exitCode=1;
