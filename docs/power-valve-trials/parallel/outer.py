from pathlib import Path
import shutil
p=Path('outer');p.mkdir(exist_ok=True)
for h in Path('grad').glob('*.h'):shutil.copyfile(h,p/h.name)
s=(p/'Amp.h').read_text().replace('double previousPrimary=0.', 'double gridGainA=0.,gridGainB=0.;bool haveGridGain=false;\n double previousPrimary=0.').replace('void reset(){previousPrimary','void reset(){haveGridGain=false;previousPrimary')
s=s.replace('previousFeedbackValid=false;feedbackSlope=-1.;','previousFeedbackValid=false;feedbackSlope=-1.;haveGridGain=false;')
s=s.replace('double powerPrevEstimate=0.,powerPrevF=0.;','double powerPrevEstimate=0.,powerPrevF=0.,lastGA=0.,lastGB=0.;')
s=s.replace('const double slope=(f-powerPrevF)/(estimate-powerPrevEstimate);','''const double slope=(f-powerPrevF)/(estimate-powerPrevEstimate);
   if(t.coupledPowerLaw&&!fastPair&&std::abs(estimate-powerPrevEstimate)>1e-6){
    const double da=(screens.g1-lastGA)/(estimate-powerPrevEstimate),db=(screens.g2-lastGB)/(estimate-powerPrevEstimate);
    if(std::abs(da)<100.&&std::abs(db)<100.){gridGainA=da;gridGainB=db;haveGridGain=true;}
   }''')
s=s.replace('const double candidate=estimate-f/feedbackSlope;', '''double tangent=feedbackSlope;
   if(haveGridGain&&t.coupledPowerLaw&&!fastPair){
    double transfer=coeff.invRatio;
    if(trialIronActive()&&preparedParasitics>0){
     const double z=controls.benchResistive?q.primary:coeff.reflectedZ;
     transfer/=1.+trialParasitics.primaryR*(1./z+trialMag.conductance+trialParasitics.capacitance/dt+1./trialParasitics.coreR);
    }
    if(!controls.benchResistive)transfer*=coeff.invDen*(coeff.speakerRe+coeff.invG+coeff.speakerG+coeff.lossZ);
    const double slope=transfer*(screens.k1*gridGainA-screens.k2*gridGainB)-1.;
    if(slope<-.1&&slope>-100.)tangent=slope;
   }
   const double candidate=estimate-f/tangent;''')
s=s.replace('powerPrevEstimate=estimate;powerPrevF=f;', 'lastGA=screens.g1;lastGB=screens.g2;powerPrevEstimate=estimate;powerPrevF=f;')
(p/'Amp.h').write_text(s)
