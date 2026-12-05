#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "tree.h"
#include <Adafruit_SSD1306.h>
#include <atomic>
#include "fsm.h"
#include "config.example.h"
#if __has_include("config.local.h")
#include "config.local.h"
#endif
using namespace pdcl;
constexpr uint8_t PINS[]={32,33,18,19,23,27,25,26,14};
constexpr size_t PAYLOAD_SIZE=1536;
struct Frame { char json[PAYLOAD_SIZE]; };
struct RemoteCommand { uint8_t key; uint32_t revision; char id[37]; };
QueueHandle_t eventQueue, statusQueue, commandQueue;
std::atomic<uint32_t> dropped{0};
std::atomic<bool> netEnabled{true}, mqttOnline{false};
Fsm fsm; Inputs inputs;
char bootId[24], eventTopic[160], statusTopic[160], commandTopic[160];
RgbTree tree;
Adafruit_SSD1306 display(128,64,&Wire,-1);
bool oledOK=false; uint32_t lastDisplay=0, lastSnapshot=0;
uint32_t soundAt=0; uint8_t soundPhase=0,soundPulses=0; uint16_t soundHz=1200;
// Only enum/numeric values travel between tasks. No mutable Strings/pointers.
void addSnapshot(JsonDocument& d, const Snapshot& s, uint32_t now) {
 d["schema_ver"]=1;d["run_id"]=PDCL_RUN_ID;d["device_id"]=PDCL_DEVICE_ID;d["boot_id"]=bootId;
 if(s.session){char id[20];snprintf(id,sizeof id,"s%lu",(unsigned long)s.session);d["session_id"]=id;}else d["session_id"]=nullptr;
 d["progress"]=s.progress;d["fault_latched"]=s.fault;d["outcome"]=name(s.outcome);d["assessment"]="unreviewed";
 d["mode"]=PDCL_GUIDED?"guided":"autonomous";d["scenario"]=s.fault?"fault":"normal";d["firmware_ver"]=PDCL_VERSION;
 d["elapsed_ms"]=s.session?uint32_t(now-s.startedAt):0;
 if(s.faultSeq){d["first_fault"]["reason"]=name(s.firstFault);d["first_fault"]["seq"]=s.faultSeq;}else d["first_fault"]=nullptr;
 if(s.decision!=Decision::none){d["first_decision"]["choice"]=name(s.decision);d["first_decision"]["seq"]=s.decisionSeq;d["first_decision"]["elapsed_ms"]=s.decisionElapsed;}else d["first_decision"]=nullptr;
}
bool encode(JsonDocument& d,Frame& f){
 if(d.overflowed()||measureJson(d)>=sizeof f.json){dropped.fetch_add(1);return false;}
 serializeJson(d,f.json,sizeof f.json);return true;
}
void emitEvent(const Event& e,const char* commandId=nullptr){
 if(!e.emitted)return;
 JsonDocument d; addSnapshot(d,e.data,e.data.startedAt+e.elapsed);
 char id[128];snprintf(id,sizeof id,"%s-%s-s%lu-%lu",PDCL_DEVICE_ID,bootId,(unsigned long)e.data.session,(unsigned long)e.data.seq);
 d["event_id"]=id;d["seq"]=e.data.seq;d["event"]=name(e.key);d["source"]=commandId?"mqtt_command":"virtual_button";if(commandId)d["command_id"]=commandId;
 d["state_before"]=name(e.before);d["state_after"]=name(e.data.state);d["result"]=name(e.result);d["wall_time"]=nullptr;
 JsonArray raw=d["raw_inputs"].to<JsonArray>();for(uint8_t i=0;i<9;i++)if(e.inputs&(1u<<i))raw.add(name(Key(i)));
 Frame frame;if(!encode(d,frame))return;
 Serial.println(frame.json); // Every generated event, even when offline/queue full.
 if(!eventQueue || !netEnabled.load() || !mqttOnline.load() || xQueueSend(eventQueue,&frame,0)!=pdTRUE)dropped.fetch_add(1);
}
// Only the network task parses MQTT; the main loop alone writes the FSM.
void onCommand(char* topic,byte* payload,unsigned int len){
 if(strcmp(topic,commandTopic)||len==0||len>512||!commandQueue)return;
 JsonDocument d;if(deserializeJson(d,payload,len)||!d.is<JsonObject>())return;
 const char* boot=d["boot_id"]|"", *id=d["command_id"]|"", *cmd=d["cmd"]|"";
 if(strcmp(boot,bootId)||strlen(id)==0||strlen(id)>36||!d["revision"].is<uint32_t>())return;
 for(const char* p=id;*p;++p)if(!((*p>='0'&&*p<='9')||(*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||*p=='-'))return;
 uint8_t k=9;for(uint8_t i=0;i<9;++i)if(!strcmp(cmd,name(Key(i)))){k=i;break;}if(k==9)return;
 RemoteCommand c{};c.key=k;c.revision=d["revision"].as<uint32_t>();strncpy(c.id,id,sizeof c.id-1);
 xQueueSend(commandQueue,&c,0);
}
void networkTask(void*) {
 WiFiClient socket; PubSubClient client(socket);
 client.setServer(PDCL_BROKER,PDCL_PORT);client.setCallback(onCommand);client.setSocketTimeout(1);client.setKeepAlive(9);
 if(!client.setBufferSize(2048)){Serial.println("MQTT buffer allocation failed; local operation remains available");vTaskDelete(nullptr);return;}
 Snapshot current; uint32_t statusSeq=0,lastSent=0,lastTry=0,backoff=1000;bool wasEnabled=false,dirty=true;
 char clientId[96];snprintf(clientId,sizeof clientId,"pdcl-%s-%s",PDCL_DEVICE_ID,bootId);
 JsonDocument will;will["schema_ver"]=1;will["run_id"]=PDCL_RUN_ID;will["device_id"]=PDCL_DEVICE_ID;will["boot_id"]=bootId;will["online"]=false;
 char lwt[320];serializeJson(will,lwt,sizeof lwt);
 for(;;){
   Snapshot incoming;if(xQueueReceive(statusQueue,&incoming,0)==pdTRUE){dirty=dirty||incoming.seq!=current.seq||incoming.session!=current.session||incoming.controlRevision!=current.controlRevision;current=incoming;}
   bool enabled=netEnabled.load();
   if(!enabled){
     if(wasEnabled){if(client.connected())client.publish(statusTopic,lwt,true);client.disconnect();WiFi.disconnect();}
     mqttOnline.store(false);wasEnabled=false;Frame obsolete;while(xQueueReceive(eventQueue,&obsolete,0)==pdTRUE)dropped.fetch_add(1);
     vTaskDelay(pdMS_TO_TICKS(10));continue;
   }
   uint32_t now=millis();
   if(!wasEnabled){WiFi.mode(WIFI_STA);WiFi.begin(PDCL_WIFI_SSID,PDCL_WIFI_PASSWORD,6);lastTry=now-1000;backoff=1000;wasEnabled=true;}
   if(WiFi.status()!=WL_CONNECTED){
     mqttOnline.store(false);
     if(uint32_t(now-lastTry)>=10000){lastTry=now;WiFi.begin(PDCL_WIFI_SSID,PDCL_WIFI_PASSWORD,6);}
   }else if(!client.connected() && uint32_t(now-lastTry)>=backoff){
     lastTry=now;
     if(client.connect(clientId,statusTopic,0,true,lwt)){if(!client.subscribe(commandTopic,0)){client.disconnect();}else {dirty=true;backoff=1000;}}else backoff=backoff>=5000?10000:backoff*2;
   }
   mqttOnline.store(client.connected());
   if(client.connected()){
     client.loop();
     // Reconnect may have blocked; fetch the newest state before publishing.
     if(xQueueReceive(statusQueue,&incoming,0)==pdTRUE){dirty=dirty||incoming.seq!=current.seq||incoming.session!=current.session||incoming.controlRevision!=current.controlRevision;current=incoming;}
     now=millis();
     if(dirty||uint32_t(now-lastSent)>=3000){
       JsonDocument d;addSnapshot(d,current,now);d["state"]=name(current.state);d["last_seq"]=current.seq;
       d["control_revision"]=current.controlRevision;d["last_command_id"]=current.lastCommandId[0]?current.lastCommandId:nullptr;
       d["online"]=true;d["uptime_ms"]=now;d["status_seq"]=++statusSeq;d["dropped_count"]=dropped.load();
       Frame status;if(encode(d,status)){if(client.publish(statusTopic,status.json,true)){lastSent=now;dirty=false;}else dropped.fetch_add(1);}
       // Retained publish is delivered retain=false to existing subscribers.
     }
     for(uint8_t i=0;i<4;i++){Frame frame;if(xQueueReceive(eventQueue,&frame,0)!=pdTRUE)break;if(!client.publish(eventTopic,frame.json,false))dropped.fetch_add(1);}
   }else{Frame obsolete;while(xQueueReceive(eventQueue,&obsolete,0)==pdTRUE)dropped.fetch_add(1);}
   vTaskDelay(pdMS_TO_TICKS(10));
 }
}
void scheduleSound(const Event& e,uint32_t now){
 if(!PDCL_SOUND||!e.emitted)return;
 soundPulses=0;
 if(e.result==Result::aborted||e.result==Result::ended){noTone(16);soundPhase=0;return;}
 if(e.result==Result::fault_injected||e.result==Result::wrong_order||e.result==Result::ambiguous){soundPulses=2;soundHz=650;}
 else if(e.data.state==State::REVIEW_PENDING && e.result==Result::accepted){soundPulses=2;soundHz=1400;}
 else if(e.data.state==State::REVIEW_PENDING && e.result==Result::decision_recorded){soundPulses=1;soundHz=900;}
 else if(e.result==Result::accepted&&e.data.progress){soundPulses=1;soundHz=1200;}
 if(soundPulses){soundPhase=1;soundAt=now;tone(16,soundHz);}
}
void tickSound(uint32_t now){
 if(!soundPhase||uint32_t(now-soundAt)<100)return;
 soundAt=now;
 if(soundPhase==1){noTone(16);if(--soundPulses)soundPhase=2;else soundPhase=0;}
 else{tone(16,soundHz);soundPhase=1;}
}
void render(uint32_t now){
 if(uint32_t(now-lastDisplay)<100)return;lastDisplay=now;
 const Snapshot& s=fsm.snapshot();
 static uint32_t shownSeq=0xffffffff,shownSession=0xffffffff;static bool shownOnline=false,shownReady=false;
 const bool online=mqttOnline.load(),ready=inputs.ready();
 if(s.seq==shownSeq&&s.session==shownSession&&online==shownOnline&&ready==shownReady)return;
 shownSeq=s.seq;shownSession=s.session;shownOnline=online;shownReady=ready;tree.clear();
 for(uint8_t i=0;i<8;i++){
   uint32_t c=0;
   if(s.fault)c=tree.Color(180,0,0);
   else if(i<4&&s.progress>=1)c=tree.Color(0,60,180);
   else if(i>=4&&i<7&&s.progress>=3)c=tree.Color(0,150,65);
   else if(i==7&&s.progress==4)c=tree.Color(220,155,0);
   tree.setPixelColor(i,c);
 }tree.show();
 if(!oledOK)return;
 display.clearDisplay();display.setTextColor(SSD1306_WHITE);display.setTextSize(1);display.setCursor(0,0);
 display.println("PD CONNECTLAB 1.2");display.println(mqttOnline.load()?"MQTT ONLINE":"MQTT OFFLINE");
 if(s.state==State::IDLE)display.println(inputs.ready()?"READY - START":"RELEASE ALL KEYS");
 else if(s.state==State::FAULT_LATCHED)display.println("STOP / ASK TEAM");
 else if(s.state==State::REVIEW_PENDING)display.println(s.fault?"HELP DONE / REVIEW":"4/4 REVIEW");
 else if(s.state==State::END)display.println("END / UNREVIEWED");
 else if(!PDCL_GUIDED && s.state!=State::PRECHECK)display.println("TRAINING ACTIVE");
 else display.println(name(s.state));
 display.printf("PROGRESS %u/4\n",s.progress);display.println("UNREVIEWED");display.display();
}
void serialCommands(){
 static char command[32];static uint8_t n=0;
 while(Serial.available()){
  char c=Serial.read();if(c=='\r')continue;
  if(c=='\n'){command[n]=0;if(!strcmp(command,"NET OFF"))netEnabled.store(false);else if(!strcmp(command,"NET ON"))netEnabled.store(true);n=0;}
  else if(n<sizeof command-1)command[n++]=c;else n=0;
 }
}
void setup(){
 Serial.begin(115200);
 setCpuFrequencyMhz(80);
 uint32_t a=esp_random(),b=esp_random();snprintf(bootId,sizeof bootId,"b%08lx%08lx",(unsigned long)a,(unsigned long)b);
 snprintf(eventTopic,sizeof eventTopic,"pdcl/v1/%s/%s/event",PDCL_RUN_ID,PDCL_DEVICE_ID);
 snprintf(statusTopic,sizeof statusTopic,"pdcl/v1/%s/%s/status",PDCL_RUN_ID,PDCL_DEVICE_ID);
 snprintf(commandTopic,sizeof commandTopic,"pdcl/v1/%s/%s/cmd",PDCL_RUN_ID,PDCL_DEVICE_ID);
 for(auto pin:PINS)pinMode(pin,INPUT_PULLUP);
 tree.begin();tree.clear();tree.show();Wire.begin(21,22);Wire.setTimeOut(20);
 oledOK=display.begin(SSD1306_SWITCHCAPVCC,0x3c);if(!oledOK)Serial.println("OLED unavailable - FSM remains active");
 eventQueue=xQueueCreate(32,sizeof(Frame));statusQueue=xQueueCreate(1,sizeof(Snapshot));commandQueue=xQueueCreate(8,sizeof(RemoteCommand));
 if(!eventQueue||!statusQueue||!commandQueue){Serial.println("Queue allocation failed; network disabled");netEnabled.store(false);}
 else {Snapshot s=fsm.snapshot();xQueueOverwrite(statusQueue,&s);if(xTaskCreatePinnedToCore(networkTask,"mqtt",8192,nullptr,1,nullptr,0)!=pdPASS){netEnabled.store(false);Serial.println("Network task failed");}}
 Serial.printf("PDCL %s boot=%s event=%s\n",PDCL_VERSION,bootId,eventTopic);
}
void loop(){
 uint32_t now=millis();uint16_t lows=0;for(uint8_t i=0;i<9;i++)if(digitalRead(PINS[i])==LOW)lows|=1u<<i;
 static uint16_t lastRaw=0xffff;if(lows!=lastRaw){Serial.printf("GPIO raw=%03x ready=%d ms=%lu\n",lows,inputs.ready(),(unsigned long)now);lastRaw=lows;}
 uint16_t edges=inputs.scan(lows,now);
 if(edges){Event e=fsm.reduce(edges,inputs.baseline(lows),now);fsm.markControl();emitEvent(e);scheduleSound(e,now);if(edges&keyBit(Key::RESET))inputs.disarm();
   if(statusQueue){Snapshot s=fsm.snapshot();xQueueOverwrite(statusQueue,&s);}}
 // A local edge wins. Remote inputs are accepted only with released local keys,
 // fresh boot-bound revision, active connection, and the same FSM.
 if(!edges && commandQueue){
   RemoteCommand c; if(xQueueReceive(commandQueue,&c,0)==pdTRUE){
     if(netEnabled.load()&&mqttOnline.load()&&inputs.ready()&&lows==0&&inputs.baseline(lows)&&c.revision==fsm.snapshot().controlRevision){
       Event e=fsm.reduce(keyBit(Key(c.key)),true,now);
       fsm.markControl(c.id);emitEvent(e,c.id);scheduleSound(e,now);
       if(Key(c.key)==Key::RESET)inputs.disarm();
       if(statusQueue){Snapshot s=fsm.snapshot();xQueueOverwrite(statusQueue,&s);}
     }else Serial.println("REMOTE command rejected (stale revision or local input busy)");
   }
 }
 if(statusQueue&&uint32_t(now-lastSnapshot)>=100){lastSnapshot=now;Snapshot s=fsm.snapshot();xQueueOverwrite(statusQueue,&s);}
 serialCommands();tickSound(now);render(now);delay(10); // Yield at least a tick, never wait for network.
}
