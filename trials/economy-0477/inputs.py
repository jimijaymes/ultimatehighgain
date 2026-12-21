import numpy as np
from scipy.signal import butter,sosfilt
t=np.arange(24576)/48000
s=lambda f:np.sin(2*np.pi*f*t)
x=sosfilt(butter(4,[80,6000],fs=48000,btype='bandpass',output='sos'),np.random.default_rng(7476).normal(size=t.size))
np.stack([a*s(375) for a in [.05,.5,2,8]]+[3*(s(220)+.3*s(2033)),x/x.std()*2,s(125)*np.where(t<.3,7,.2)]).tofile('in.bin')
