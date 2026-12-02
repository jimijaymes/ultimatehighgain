import gzip,csv,sys,math,itertools,json
def summarize(path):
 with gzip.open(path,'rt') as f:
  r=csv.reader(f);header=next(r)
  for key,rows in itertools.groupby(r,key=lambda x:tuple(x[:10])):
   n=0; ss=0.; peak=0.; ns=0.; bad=0; exhausted=0.; calls=0.; diff=0.; bias0=None; biasmin=math.inf; biasmax=-math.inf; recovery=0.; supplymin=math.inf; gridmin=math.inf; gridmax=-math.inf; residual=0.; screenres=0.
   for x in rows:
    v=list(map(float,x[10:])); n+=1
    y=v[2]; ss+=y*y;peak=max(peak,abs(y));ns+=v[19];bad+=not bool(v[20]);exhausted+=v[18];calls+=v[17]
    bias=v[9];bias0=bias if bias0 is None else bias0;biasmin=min(biasmin,bias);biasmax=max(biasmax,bias);recovery=bias-bias0;supplymin=min(supplymin,v[11]);gridmin=min(gridmin,v[5],v[6]);gridmax=max(gridmax,v[5],v[6]);residual=max(residual,abs(v[15]));screenres=max(screenres,abs(v[16]))
   yield key,[n,math.sqrt(ss/n),peak,ns/n,bad,exhausted,calls,biasmin,biasmax,recovery,supplymin,gridmin,gridmax,residual,screenres]
names=['samples','rms','peak','ns_sample','nonfinite','exhausted','calls','bias_min','bias_max','bias_end_delta','supply_min','grid_min','grid_max','primary_residual_max','screen_residual_max']
w=csv.writer(sys.stdout);w.writerow(['model','rate','stage','load','setting','spongy','tube_rect','stim','drive','burst_ms']+[s+'_'+k for s in ['ref','candidate'] for k in names])
for a,b in itertools.zip_longest(summarize(sys.argv[1]),summarize(sys.argv[2])):
 if a is None or b is None or a[0]!=b[0]:raise ValueError('Unmatched case')
 w.writerow(list(a[0])+a[1]+b[1])
