import csv,subprocess,sys,concurrent.futures,itertools,pathlib
p=pathlib.Path(__file__).parent
exe=str(pathlib.Path((p/'build-dir').read_text().strip())/'check')
jobs=[]
if sys.argv[1]=='sweep':
 for v,m,g in itertools.product([0,*range(1,47),90],[0,2],[5,7,10]):
  jobs.append((m,g,10,.1,1000,100+v,0))
elif sys.argv[1]=='tune':
 for v,m,g in itertools.product(range(47,80),[0,2],[5,7,10]):
  jobs.append((m,g,10,.1,1000,100+v,0))
elif sys.argv[1]=='final':
 variants=[82,97,98,105]
 for v,m,g in itertools.product(variants,[0,2],[3,5,7,10]):
  jobs.append((m,g,10,.1,1000,100+v,1))
  if g==5: jobs.append((m,g,10,.1,1000,100+v,0))
 for v,m,hz in itertools.product(variants,[0,2],[80,160,320,640,1000,2000,4000,8000]):
  jobs.append((m,7 if m&2 else 3,10,.001,hz,100+v,0))
 for v,hz in itertools.product(variants,[100,500,1000,2000,4000,8000]):
  jobs.append((2,7,10,.1,hz,100+v,0))
elif sys.argv[1]=='last':
 for v,m,g in itertools.product(range(103,113),[0,2],[3,5,7,10]):
  jobs.append((m,g,10,.1,1000,100+v,0))
 for v,hz in itertools.product(range(103,113),[80,160,320,640,1000,2000,4000,8000]):
  jobs.append((2,7,10,.001,hz,100+v,0))
elif sys.argv[1]=='bright':
 variants=[8,31,33,34,*range(80,90),*range(91,103)]
 for v,m,g in itertools.product(variants,[0,2],[3,7,10]):
  jobs.append((m,g,10,.1,1000,100+v,0))
 for v,m,hz in itertools.product(variants,[0,2],[80,320,1000,4000,8000]):
  jobs.append((m,7 if m&2 else 3,10,.001,hz,100+v,0))
elif sys.argv[1]=='shortfocus':
 variants=list(map(int,sys.argv[2:]))
 for v,m,g in itertools.product(variants,[0,2],[3,7]):
  jobs.append((m,g,10,.1,1000,100+v,0))
  jobs.append((m,g,10,.1,1000,100+v,1))
 for v,m,hz in itertools.product(variants,[0,2],[80,160,320,640,1000,2000,4000,8000]):
  jobs.append((m,7 if m&2 else 3,10,.001,hz,100+v,0))
elif sys.argv[1]=='focus':
 variants=list(map(int,sys.argv[2:]))
 for v,m,g in itertools.product(variants,[0,2],[1,3,5,7,10]):
  for bright,smooth in [(0,0),(0,1),(1,0)]:
   jobs.append((m+bright,g,10,.1,1000,100+v,smooth))
 for v,m,hz in itertools.product(variants,[0,2],[80,160,320,640,1000,2000,4000,8000]):
  jobs.append((m,7 if m&2 else 3,10,.001,hz,100+v,0))
def run(j):
 res=subprocess.check_output([exe,*map(str,j)],text=True).strip().splitlines()
 return res
with (p/(sys.argv[1]+'.csv')).open('w') as f,concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
 for i,r in enumerate(pool.map(run,jobs)):
  if not i:f.write(r[0]+'\n')
  f.write(r[1]+'\n')
  if i%20==0:print(i+1,len(jobs),flush=True);f.flush()
