import csv, math, sys
rows=[{k:float(v) for k,v in r.items()} for r in csv.DictReader(open(sys.argv[1]))]
assert len(rows)==120 and all(all(math.isfinite(v) for v in r.values()) for r in rows)
keys=['mode','gain1','gain2','boost_level']
def key(r):return tuple(r[k] for k in keys)
def pair(w,b):
 return dict(warm_gain=w['gain1'],modern_gain1=b['gain1'],modern_gain2=b['gain2'],boost_level=b['boost_level'],warm_thd=w['output_thd'],modern_thd=b['output_thd'],thd_gap=abs(w['output_thd']-b['output_thd']),warm_recovery_grid=w['recovery_grid_fund'],modern_recovery_grid=b['recovery_grid_fund'],warm_recovery_cutoff=w['recovery_cutoff_fraction'],modern_recovery_cutoff=b['recovery_cutoff_fraction'],warm_recovery_residual=w['recovery_fit_residual_pct'],modern_recovery_residual=b['recovery_fit_residual_pct'],warm_early_thd=w['early_plate_raw_thd'],modern_early_thd=b['early_plate_raw_thd'])
matches=[]
for w in [r for r in rows if r['mode']==0 and r['freq']==1000]:
 candidates=[r for r in rows if r['mode']==1 and r['freq']==1000]
 # Prefer genuinely matched THD, then low recovery cutoff and residual; otherwise closest match.
 close=[r for r in candidates if abs(r['output_thd']-w['output_thd'])<=2]
 b=min(close,key=lambda r:(r['recovery_cutoff_fraction'],r['recovery_fit_residual_pct'],r['boost_level'],abs(r['output_thd']-w['output_thd']))) if close else min(candidates,key=lambda r:abs(r['output_thd']-w['output_thd']))
 p=pair(w,b);p['within_2pp']=int(bool(close));matches.append(p)
 print('MATCH',p)
 for f in [100,1000,2000]:
  a=next(r for r in rows if key(r)==key(w) and r['freq']==f);d=next(r for r in rows if key(r)==key(b) and r['freq']==f)
  print('DETAIL',f,'warm THD',a['output_thd'],'modern THD',d['output_thd'],'modern/warm fundamental dB',20*math.log10(max(1e-15,d['output_fund'])/max(1e-15,a['output_fund'])),'harmonics warm/modern',[(h,a[f'h{h}_dbc'],d[f'h{h}_dbc']) for h in range(2,11)])
with open('matches.csv','w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(matches[0]));w.writeheader();w.writerows(matches)
