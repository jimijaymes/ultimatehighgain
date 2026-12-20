import numpy as np,csv
def analyse(src,output):
 x=np.loadtxt(src).reshape(-1,9,17)
 with open(output,'w') as f:
  w=csv.writer(f);w.writerow('scope,variant,blocks,median_paired_cpu_change_pct,p95_cpu_change_pct,screen_iterations_change_pct,feedback_passes_change_pct,worst_screen_iterations,feedback_exhaustions,primary_exhaustions,screen_exhaustions,max_abs_delta,relative_error_db,primary_iterations_or_refined_retries'.split(','))
  for title,z in [('all',x),('power',x[x[:,0,3]==0]),('full',x[x[:,0,3]==1]),('standard_full',x[(x[:,0,3]==1)&(x[:,0,1]==0)]),('feedback',x[~np.isin(x[:,0,0],[3,4,6])])]+[(str(i),x[x[:,0,0]==i]) for i in range(8)]:
   if not len(z):continue
   for j in range(9):
    a=z[:,j];b=z[:,0]
    def change(n):return round(100*(a[:,n].sum()/b[:,n].sum()-1),2) if b[:,n].sum() else ''
    w.writerow([title,int(a[0,5]),len(a),round(np.median(a[:,6]/b[:,6]-1)*100,2),round(100*(np.percentile(a[:,6],95)/np.percentile(b[:,6],95)-1),2),change(7),change(8),int(max(a[:,10])),*a[:,11:14].sum(0).astype(int),'%.4g'%max(a[:,14]),round(10*np.log10(1e-30+a[:,15].sum()/a[:,16].sum()),1),int(a[:,9].sum())])
analyse('power.dat','first.csv')
analyse('refine/power.dat','second.csv')
