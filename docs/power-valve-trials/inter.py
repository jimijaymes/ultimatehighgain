import subprocess,random,os,sys,itertools
os.sched_setaffinity(0,{3})
rng=random.Random(147)
vs=sys.argv[1:];ps={v:subprocess.Popen([v+'/inter'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) for v in vs}
with open('timings.csv','w') as out:
 print('variant,round,model,power,mode,full_ns,power_ns,checksum',file=out)
 for r in range(10):
  jobs=list(itertools.product(range(5),range(2),range(3)));rng.shuffle(jobs)
  for m,p,q in jobs:
   rng.shuffle(vs)
   for v in vs:
    a=ps[v];print(m,p,q,r,file=a.stdin,flush=True);s=a.stdout.readline().strip();assert s; print(v+','+s,file=out,flush=True)
  print(r,flush=True)
for a in ps.values():a.stdin.close();assert a.wait()==0
