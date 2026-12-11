"""Compare old/new outputs and saved files using temporary data only."""
from pathlib import Path
import os
import re
import subprocess
import sys
import tempfile

if len(sys.argv) != 3:
    raise SystemExit('Usage: compare_versions.py OLD_EXE NEW_EXE')
old_exe=Path(sys.argv[1]).resolve()
new_exe=Path(sys.argv[2]).resolve()
registration=[1,'Alice','13800138000','secret']
login=[2,1001,'secret']
manager=[3,'admin123']
stories=[
    [4,0], [1,'Part','/back',4,0], [1,'Part','/exit'],
    registration+[0], registration+login+[4,'Alice New','13800138001',0,0],
    registration+login+[5,'secret','newpass','newpass',0,2,1001,'newpass',0,0],
    registration+login+[3,100,1,1,3,9,2,0,1,2,0]+manager+[3,1,0,0],
    registration+login+[3,62,1,1,4,8,2,1,1,3,9,1,0,2,2,1,0,0],
    manager+[1,1,3,'Olive',5,1,3,11,1,1,4,11,1,0,4,0],
    registration+login+[3,10,4,'Partial','/back',0,0],
    registration+login+[3,48,1,1,3,9,2,0,1,0]+manager+[4,1,1,4,1,1,0,0],
    registration+login+[3,1,3,1000000,1,0,0],
]
for value in ['0','0.01','1','1.2','1.23','001.20','1000000','1000000.00',
              '-1','+1','.5','1.','1.001','nan','999999999999999999999','1,5','1e2','', ' ']:
    stories.append(registration+login+[3,value,1,'/exit'])
for day in ['2000-02-29','1900-02-29','2100-02-29','2026-04-31','2026-12-11',
            '0001-01-01','9999-12-31','2026-1-1','abc']:
    stories.append(manager+[3,2,day,'2026-12-11','/back','/exit'])
for phone in ['+441234567890','1234567','123456789012345','123456','1234567890123456','abc','+']:
    stories.append([1,'Alice',phone,'13800138000','secret','/exit'])
stamp=re.compile(rb'\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}')
with tempfile.TemporaryDirectory(prefix='pizza-equivalence-') as temporary:
    base=Path(temporary)
    for number,story in enumerate(stories,1):
        results=[]
        for label,exe in [('old',old_exe),('new',new_exe)]:
            directory=base/f'{number}-{label}'
            directory.mkdir()
            output=subprocess.run([str(exe),'pizza.db'],cwd=directory,
                input='\n'.join(map(str,story))+'\n',capture_output=True,text=True,
                timeout=15,env=dict(os.environ,PIZZA_MANAGER_PASSWORD='admin123'))
            files={p.name:stamp.sub(b'<ORDER TIMESTAMP>',p.read_bytes())
                   for p in directory.iterdir() if p.is_file()}
            text=re.sub(r'\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}',
                        '<ORDER TIMESTAMP>',output.stdout+output.stderr)
            results.append((output.returncode,text,files))
        assert results[0]==results[1],f'Behavior differs in story {number}: {story}'
print(f'{len(stories)} old/new scenarios matched outputs, exit codes and saved file bytes (order timestamps normalised).')
