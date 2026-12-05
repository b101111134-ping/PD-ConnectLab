"""Emit an explicit public-file allowlist for the GitHub connector; no secrets/builds."""
from pathlib import Path
import json,sys
root=Path(__file__).resolve().parents[1]
files=[]
for pattern in ['.github/workflows/*.yml','firmware/*.ino','firmware/fsm.*','firmware/tree.h','firmware/config.example.h','firmware/libraries.txt','docs/**/*','tests/*','scripts/*','results/*.md','results/*.csv','results/*.log','results/*.json']:
 files.extend(p for p in root.glob(pattern) if p.is_file() and '__pycache__' not in str(p) and p.suffix!='.pyc')
files.extend(root/p for p in ['.gitignore','README.md','MANUAL_ACCEPTANCE.md','diagram.json','mqtt_schema.json','package.json','wokwi.toml'])
elements=[{'path':p.relative_to(root).as_posix(),'mode':'100644','type':'blob','content':p.read_text(encoding='utf-8-sig')} for p in sorted(set(files))]
if len(sys.argv)>1:
 if sys.argv[1]=='--count':
  print(len(elements));sys.exit(0)
 index=int(sys.argv[1]);elements=elements[index*5:(index+1)*5]
print(json.dumps(elements,ensure_ascii=True))
