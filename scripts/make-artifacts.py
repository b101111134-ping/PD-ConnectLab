from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
(root/'results').mkdir(exist_ok=True)
(root/'docs/vendor').mkdir(parents=True,exist_ok=True)
parts=[{'type':'wokwi-esp32-devkit-v1','id':'esp','top':80,'left':-250,'attrs':{}},{'type':'board-ssd1306','id':'oled','top':-140,'left':180,'attrs':{'i2cAddress':'0x3c'}},{'type':'wokwi-buzzer','id':'buzz','top':70,'left':360,'attrs':{'volume':'0.1'}}]
connections=[['esp:TX0','$serialMonitor:RX','',''],['esp:RX0','$serialMonitor:TX','',''],['esp:21','oled:SDA','green',[]],['esp:22','oled:SCL','blue',[]],['esp:3V3','oled:VCC','red',[]],['esp:GND.1','oled:GND','black',[]],['esp:16','buzz:2','purple',[]],['esp:GND.1','buzz:1','black',[]]]
keys=[('start',32,'S',0,340,'green'),('reset',33,'R',100,340,'gray'),('hook',18,'1',0,100,'blue'),('cap',19,'2',100,100,'blue'),('ring',23,'3',0,220,'green'),('twist',27,'4',100,220,'yellow'),('fault',25,'F',240,340,'red'),('help',26,'H',340,340,'green'),('continue',14,'C',440,340,'orange')]
for key,pin,shortcut,x,y,color in keys:
 parts.append({'type':'wokwi-pushbutton','id':key,'top':y,'left':x,'attrs':{'color':color,'label':key.upper(),'key':shortcut}})
 connections += [[f'esp:{pin}',f'{key}:1.l',color,[]],[f'{key}:2.l','esp:GND.1','black',[]]]
positions=[(350,-20),(400,-20),(450,-20),(500,-20),(375,-70),(425,-70),(475,-70),(425,-125)]
for i,(x,y) in enumerate(positions):
 parts.append({'type':'wokwi-neopixel','id':f'led{i}','top':y,'left':x,'attrs':{}})
 connections += [['esp:VIN',f'led{i}:VDD','red',[]],['esp:GND.1',f'led{i}:VSS','black',[]],['esp:13' if i==0 else f'led{i-1}:DOUT',f'led{i}:DIN','green',[]]]
import re
# DevKit V1 names GPIOs Dxx; GPIO16 is exposed as RX2. Other boards differ.
for connection in connections:
 for side in (0,1):
  if connection[side]=='esp:16': connection[side]='esp:RX2'
  elif re.fullmatch(r'esp:\d+',connection[side]): connection[side]=connection[side].replace('esp:','esp:D')
 if connection[3]=='':connection[3]=[]
(root/'diagram.json').write_text(json.dumps({'version':1,'author':'PD ConnectLab','editor':'wokwi','parts':parts,'connections':connections,'dependencies':{}},indent=2),encoding='utf-8')
(root/'docs/.nojekyll').touch()
states=['IDLE','PRECHECK','WAIT_HOOK','WAIT_CAP','WAIT_RING','WAIT_TWIST','FAULT_LATCHED','REVIEW_PENDING','END']
ident={'type':'string','pattern':'^[a-zA-Z0-9_-]{1,64}$'}
uint={'type':'integer','minimum':0,'maximum':4294967295}
common={'schema_ver':{'const':1},'run_id':ident,'device_id':ident,'boot_id':ident}
snapshot={'session_id':{'anyOf':[ident,{'type':'null'}]},'progress':{'type':'integer','minimum':0,'maximum':4},'fault_latched':{'type':'boolean'},'outcome':{'enum':[None,'normal_events_complete','fault_response_complete']},'assessment':{'const':'unreviewed'},'mode':{'enum':['guided','autonomous']},'scenario':{'enum':['normal','fault']},'firmware_ver':{'type':'string','maxLength':32},'elapsed_ms':uint,'first_fault':{'anyOf':[{'type':'null'},{'type':'object','required':['reason','seq'],'properties':{'reason':{'enum':['wrong_order','ambiguous','fault_injected']},'seq':{**uint,'minimum':1}},'additionalProperties':False}]},'first_decision':{'anyOf':[{'type':'null'},{'type':'object','required':['choice','seq','elapsed_ms'],'properties':{'choice':{'enum':['help','continue']},'seq':{**uint,'minimum':1},'elapsed_ms':uint},'additionalProperties':False}]}}
def schema(props):return {'type':'object','required':list(props),'properties':props,'additionalProperties':False}
events=['start','reset','hook','cap','ring','twist','fault','help','continue','ambiguous']
event=schema({**common,**snapshot,'seq':{**uint,'minimum':1},'event_id':{'type':'string','maxLength':256},'source':{'const':'virtual_button'},'event':{'enum':events},'result':{'enum':['accepted','duplicate_ignored','wrong_order','ambiguous','fault_injected','blocked','decision_recorded','precheck_rejected','ended','aborted','ignored']},'state_before':{'enum':states},'state_after':{'enum':states},'wall_time':{'type':'null'},'raw_inputs':{'type':'array','minItems':1,'maxItems':9,'uniqueItems':True,'items':{'enum':events[:9]}}})
status=schema({**common,**snapshot,'state':{'enum':states},'last_seq':uint,'online':{'const':True},'status_seq':{**uint,'minimum':1},'uptime_ms':uint,'dropped_count':uint})
lwt=schema({**common,'online':{'const':False}})
(root/'mqtt_schema.json').write_text(json.dumps({'$schema':'https://json-schema.org/draft/2020-12/schema','$id':'urn:pdcl:v1','title':'PD ConnectLab V1.1 transport','oneOf':[{'$ref':'#/$defs/event'},{'$ref':'#/$defs/status'},{'$ref':'#/$defs/lwt'}],'$defs':{'event':event,'status':status,'lwt':lwt}},indent=2),encoding='utf-8')
print('Generated Wokwi diagram, JSON schema, and Pages marker')
