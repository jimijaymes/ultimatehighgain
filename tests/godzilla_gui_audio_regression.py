import csv, pathlib, numpy as np
root=pathlib.Path('renders')
def load(name):
 p=root/name
 rows=list(csv.DictReader((p/'cases.csv').open()))
 x=np.fromfile(p/'audio.f32',dtype='<f4').reshape(-1,4800).astype(float)
 assert len(rows)==len(x)==432 and np.isfinite(x).all()
 return rows,x
base,b=load('gui046'); old,o=load('dsp049'); new,n=load('gui050')
keys=[k for k in base[0] if k!='latency']
assert [[r[k] for k in keys] for r in base]==[[r[k] for k in keys] for r in old]==[[r[k] for k in keys] for r in new]
def rms(x):return np.sqrt(np.mean(x*x))
def db(x):return 20*np.log10(max(x,1e-15))
def spec(x):
 x=x-x.mean();return np.abs(np.fft.rfft(x))*2/len(x)
def metrics(x,stim):
 s=spec(x); f=s[100]; thd=100*np.linalg.norm(s[200:1001:100])/max(f,1e-15) if stim==0 else 0
 imd=100*np.linalg.norm(s[[30,70,150,180,190,260]])/max(np.linalg.norm(s[[40,110]]),1e-15) if stim==1 else 0
 return thd,imd,db(rms(x)),db(np.max(np.abs(x)))
out=[]
for i,r in enumerate(new):
 stim=int(r['stimulus']); bm,om,nm=[metrics(z[i],stim) for z in [b,o,n]]
 expected=int(r['voice'])==2 or int(r['tight'])==1
 out.append(dict(**r,expected_change=int(expected),baseline_h2_dbc=db(spec(b[i])[200]/max(spec(b[i])[100],1e-15)) if stim==0 else 0,new_h2_dbc=db(spec(n[i])[200]/max(spec(n[i])[100],1e-15)) if stim==0 else 0,baseline_thd=bm[0],new_thd=nm[0],baseline_imd=bm[1],new_imd=nm[1],rms_delta_db=nm[2]-bm[2],peak_delta_db=nm[3]-bm[3],baseline_null_db=db(rms(n[i]-b[i])/max(rms(b[i]),1e-15)),gui_only_null_db=db(rms(n[i]-o[i])/max(rms(o[i]),1e-15)),baseline_max_abs=float(np.max(np.abs(n[i]-b[i]))),gui_only_max_abs=float(np.max(np.abs(n[i]-o[i]))),baseline_latency=base[i]['latency'],old_latency=old[i]['latency']))
with open('regression.csv','w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(out[0]));w.writeheader();w.writerows(out)
for label,rows in [('GUI-only all',out),('Unchanged Warm/Vintage Tight Off',[r for r in out if not r['expected_change']]),('Expected Modern/Tight changes',[r for r in out if r['expected_change']])]:
 print(label, 'cases',len(rows),'max GUI-only abs',max(r['gui_only_max_abs'] for r in rows),'max baseline abs',max(r['baseline_max_abs'] for r in rows),'max RMS delta dB',max(abs(r['rms_delta_db']) for r in rows))
unexpected=[r for r in out if r['gui_only_max_abs']>1e-7 or (not r['expected_change'] and r['baseline_max_abs']>1e-7) or r['latency']!=r['old_latency'] or r['latency']!=r['baseline_latency']]
print('UNEXPECTED',len(unexpected))
for r in unexpected[:24]:print(r)
assert not unexpected, 'unexpected audio regression'
