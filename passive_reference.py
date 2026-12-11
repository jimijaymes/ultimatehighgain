import subprocess, pathlib
for rp in (330000,470000):
 for rk in (3000,820):
  for tight in (82000,10000000):
   for bright in (1e-18,750e-12,2700e-12):
    name=f'{rp}-{rk}-{tight}-{bright}'
    pot=(81**.7-1)/80
    net=f"""Godzilla loaded triode reference
Vb b 0 365
Vin in 0 DC 0 AC 1
Rp b p {rp}
Rk k 0 {rk}
Ck k 0 1u
Btri p k I={{0.0026415*pow(max(0, V(p,k)/600*ln(1+exp(min(100,600*(0.01+V(in,k)/sqrt(300+V(p,k)^2)))))),1.4)}}
Cc p n 22n
Rt n w {1e6*(1-pot)}
Cb n w {bright}
Rb w 0 {1e6*pot}
Rf w 0 {tight}
Rs w g 150k
Rg g 0 1Meg
Cg g 0 1n
.control
set wr_singlescale
set wr_vecnames
op
print v(p) v(k)
ac dec 40 20 20000
wrdata {name}.csv v(p) v(w) v(g)
quit
.endc
.end
"""
    pathlib.Path('reference.cir').write_text(net)
    subprocess.run(['ngspice','-b','reference.cir'],check=True)
