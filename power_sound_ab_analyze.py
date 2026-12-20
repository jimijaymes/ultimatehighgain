import pandas as pd, numpy as np, glob, os
rows=[]; burst=[];imd=[]
for f in glob.glob('power_sound_ab/*_*.csv'):
 s=os.path.basename(f).split('_');df=pd.read_csv(f);df['version']=s[0];rows.append(df)
 for line in open(f.replace('.csv','.log')):
  z=line.strip().split(',')
  if z[0]=='imd':imd.append([s[0],*map(float,z[1:])])
  elif z[0]=='burst':burst.append([s[0],*map(float,z[1:])])
d=pd.concat(rows,ignore_index=True)
d['out_dBFS_pk']=20*np.log10(d.out_fund)
d['out_dBFS_rms']=20*np.log10(d.out_rms)
d.to_csv('power_sound_ab/tones.csv',index=False)
b=pd.DataFrame(burst,columns=['version','amp','quality','block','pilot_output','pilot_pre','peak','min_B','min_screen','max_cathode'])
i=pd.DataFrame(imd,columns=['version','amp','quality','IMD_out','IMD_pre'])
b.to_csv('power_sound_ab/burst.csv',index=False);i.to_csv('power_sound_ab/imd.csv',index=False)
keys=['amp','quality','input_Vpk','hz']
r=d.query("version=='prod'").merge(d.query("version=='trial'"),on=keys,suffixes=('_old','_new'))
r['fund_delta_db']=20*np.log10(r.out_fund_new/r.out_fund_old);r['rms_delta_db']=20*np.log10(r.out_rms_new/r.out_rms_old);r['pre_delta_db']=20*np.log10(r.pre_fund_new/r.pre_fund_old)
r.to_csv('power_sound_ab/ab.csv',index=False)
for a in range(3):
 print('\nAMP',a,'1K INPUT RESPONSE')
 print(r.query('amp==@a and quality==0 and hz==1000')[['input_Vpk','out_dBFS_pk_old','out_dBFS_pk_new','fund_delta_db','rms_delta_db','out_THD_percent_old','out_THD_percent_new','out_H2_old','out_H2_new','out_H3_old','out_H3_new','out_H5_old','out_H5_new','screen_peak_mA_old','screen_peak_mA_new']].round(3).to_string(index=False))
 print('FREQ 0.1V')
 print(r.query('amp==@a and quality==0 and input_Vpk==.10')[['hz','out_dBFS_pk_old','out_dBFS_pk_new','fund_delta_db','out_THD_percent_old','out_THD_percent_new']].sort_values('hz').round(2).to_string(index=False))
 print('FREQ 5mV');print(r.query('amp==@a and quality==0 and input_Vpk==.005')[['hz','out_dBFS_pk_old','out_dBFS_pk_new','fund_delta_db']].sort_values('hz').round(2).to_string(index=False))
 print('HIGH OS')
 print(r.query('amp==@a and quality==1')[['input_Vpk','hz','fund_delta_db','out_THD_percent_old','out_THD_percent_new']].round(2).to_string(index=False))
 print('DC')
 print(r.query('amp==@a and quality==0 and input_Vpk==.1 and hz==1000')[['idle_plate_mA_old','idle_plate_mA_new','idle_screen_total_mA_old','idle_screen_total_mA_new','bias_V_old','bias_V_new','cathode_V_old','cathode_V_new','idle_B_V_old','idle_B_V_new','min_B_V_old','min_B_V_new','min_screen_V_old','min_screen_V_new','grid_max_V_old','grid_max_V_new']].round(3).to_string(index=False))
print('\nIMD',i.round(3).to_string(index=False))
print('BURST')
summary=[]
for (v,a,q),g in b.groupby(['version','amp','quality']):
 ref=g.query('25<=block<30').pilot_output.mean();g=g.copy();g['delta']=20*np.log10(g.pilot_output/ref)
 first=g.query('block==40').delta.iloc[0];last=g.query('block>=40');integral=.01*last.delta.abs().sum();after5=g.query('block==45').delta.iloc[0];after10=g.query('block==50').delta.iloc[0]
 # post-burst first 10ms and accumulated absolute deviation; pilot during burst not independent due harmonic overlap
 summary.append([v,a,q,ref,first,after5,after10,integral,g.query('30<=block<40').min_B.min(),g.query('30<=block<40').min_screen.min(),g.query('30<=block<40').max_cathode.max()])
s=pd.DataFrame(summary,columns=['version','amp','quality','pilot_ref','post_10ms_dB','post_60ms_dB','post_110ms_dB','abs_error_db_s','burst_B_min','burst_screen_min','burst_cath_max'])
s.to_csv('power_sound_ab/dynamics_summary.csv',index=False)
print(s.round(3).to_string(index=False))
print('max preamp absolute change dB',r.pre_delta_db.abs().max())
print('numerical',d.groupby('version')[['feedback_exhausted','kcl_residual_V','primary_residual_V']].agg(['max','sum']).to_string())
