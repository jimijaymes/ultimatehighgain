import numpy as np
from scipy.signal import butter,sosfilt
for rate in [44100,48000,96000]:
 rng=np.random.default_rng(7476)
 a=rng.standard_normal(rate)
 for kind,hz in [('highpass',80),('lowpass',6000)]:
  a=sosfilt(butter(4,hz,kind,fs=rate,output='sos'),a)
 a=a[-rate//2:].copy()
 for lo,hi,level in [(0,50,None),(50,150,-38),(150,300,-24),(300,400,-15),(400,450,-38),(450,500,None)]:
  b=a[rate*lo//1000:rate*hi//1000]
  b*=0 if level is None else 10**(level/20)/np.mean(b*b)**.5
 print(rate,abs(a).max())
 a.tofile(str(rate)+'.noise')
