"""Record observed evidence only. Never converts a pending hardware test to pass."""
from pathlib import Path
from datetime import datetime,timezone,timedelta
import csv
root=Path(__file__).resolve().parents[1]
now=datetime.now(timezone.utc).astimezone(timezone(timedelta(hours=8))).isoformat()
rows=[]
def record(id,platform,inputs,expected,observed,status,evidence):
 rows.append([id,'1.1.0',platform,inputs,expected,observed,status,now,evidence])
record('PF01','Windows preflight','tools/auth/write paths','reproducible toolchain','Git/Node/Python/CLI found; ESP32 core download blocked; independent GitHub repo verified','partial','results/preflight.md')
record('PF02','Windows live probe','MQTT TCP and WSS independent random topic','receive matching probe','DNS ENOTFOUND and WSS failure; no probe received','blocked','results/mqtt-preflight.json')
record('PF02','Wokwi + MQTTX live','ESP32 status via broker','real MQTT receive','actual IDLE/status and offline LWT received','pass','results/mqttx-status-observed.json')
record('T00','Wokwi compile','full firmware + original C++ tests','build and execute','compiled; booted; FSM_SELF_TEST rc=0; multiple actual boot IDs','pass','results/compile-wokwi.log')
record('T00','Node structural','diagram.json connections','all paths arrays and V1 pins valid','7-test suite includes array-path regression check','pass','results/browser-model-unit.log')
record('T00','Wokwi peripherals','cold boot after wiring fix','IDLE dark tree OLED READY','wires now visible; post-fix OLED/LED interaction not completed','blocked','MANUAL_ACCEPTANCE.md')
checks={'T01':'normal start x2 and four events; normal outcome; unreviewed END','T02':'twist before hook; wrong_order latch','T03':'repeat hook plus long LOW and bounce input scans','T04':'reset priority; fault+hook; hook+cap ambiguous batch','T05':'continue then twist stays blocked','T06':'help after continue; first decision preserved','T07':'abort old session preserved then fresh session ID','T10':'startup LOW suppressed; stable release required','T10a':'START excluded from baseline; reject START+operation; reset rearm','T12':'normal/fault review and END remain unreviewed'}
for id,case in checks.items():record(id,'C++ unit on Wokwi + native Linux CI',case,'assertions hold','included in original 54 passing assertions; does not validate physical GPIO','pass','tests/fsm_test.cpp;results/fsm-wokwi-unit.log;results/ci-unit.log')
for id in ['T01','T02','T03','T04','T05','T06','T07','T08a','T10','T10a','T12','T20']:
 record(id,'Wokwi manual after wiring fix','see TEST_PLAN and MANUAL_ACCEPTANCE','actual button/peripheral response','browser safety stopped automatic control before final interaction regression','blocked','MANUAL_ACCEPTANCE.md')
for id in ['T08b','T09b','T11b']:record(id,'future P1','ACK / durable outbox / persistence','outside P0 scope','not implemented or claimed','not-in-scope','results/known-limitations.md')
record('T11a','FreeRTOS queue / MQTT failure','force queue full and publish failures','bounded operation; drop counter','implemented; forced overflow test not executed','blocked','firmware/sketch.ino')
record('T13','Wokwi -> broker -> MQTTX live','same operation event_id from Serial','event payload match','real status/LWT only; operation event not yet compared','partial','results/mqttx-status-observed.json')
record('T14','deployed Dashboard live WSS','exact event/status subscriptions','same operation event as MQTTX','connected; actual boot b28c107f46ffe8cc0 IDLE status and offline received; events=0','partial','results/dashboard-live-status-export.json')
for id,case in [('T09a','canonical dedup conflict gaps and late session'),('T15','retained snapshot freshness stale disconnect'),('T15a','retire old boot; ignore stale seq and old LWT'),('T16','bad JSON types IDs HTML size limits'),('T17','source isolation storage cap and export provenance')]:
 record(id,'Node parser/reducer unit',case,'reject/retain/isolate per contract','assertions pass; not external broker packet injection','pass','results/browser-model-unit.log')
record('T17','deployed Edge UI','Demo normal/fault then switch Live','synthetic data cleared and source marked','4/4 eight colors; fault eight red; continue retained; switch Live zero rows','pass','results/browser-ui.md;results/local-demo-export.json')
record('T18','deployed Edge UI','390x844 and 1600x900','no horizontal overflow','scrollWidth375/1585 vs innerWidth390/1600; screenshot visually checked; viewport reset','pass','results/browser-ui.md')
record('T18','Edge fullscreen','fullscreen button','enter fullscreen','document.fullscreenElement remained false in automated checks; no pass claimed','blocked','results/browser-ui.md')
record('T19','Node unit + deployed Edge UI','click all 20 ordered items','boundaries4/7/12/17/20 and unreviewed','actual five boundaries and 20 complete unreviewed observed','pass','results/browser-ui.md;results/browser-model-unit.log')
record('T21','Windows Arduino CLI','setup and compile scripts','ESP32 compile','official index DNS blocked; ESP32 platform missing','blocked','results/compile.log;results/toolchain-install.log')
record('T21','GitHub Pages','main /docs deployment','real new page content and success run','V1.1 Dashboard and full-flow visited; Pages workflow success','pass','results/deployment.md')
with (root/'results/test-results.csv').open('w',newline='',encoding='utf-8-sig') as f:
 w=csv.writer(f);w.writerow(['test_id','version','platform','inputs','expected','observed','status','recorded_at','evidence']);w.writerows(rows)
print(f'Recorded {len(rows)} scoped results; blocked/partial are retained.')
