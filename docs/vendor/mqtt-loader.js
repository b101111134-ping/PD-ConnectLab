// Prefer the locally vendored MQTT.js 5.10.4 bundle installed by scripts/vendor.ps1.
// Fall back to the same pinned package on UNPKG when local download is blocked.
window.pdclMqttReady=new Promise(resolve=>{
 const local=document.createElement('script');local.src=new URL('mqtt.min.js',document.currentScript.src).href;
 local.onload=()=>resolve('local-5.10.4');local.onerror=()=>{const cdn=document.createElement('script');cdn.src='https://unpkg.com/mqtt@5.10.4/dist/mqtt.min.js';cdn.onload=()=>resolve('cdn-5.10.4');cdn.onerror=()=>resolve('unavailable');document.head.append(cdn)};document.head.append(local);
});
