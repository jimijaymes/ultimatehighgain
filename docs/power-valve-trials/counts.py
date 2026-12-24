import sys,pathlib,shutil
v=sys.argv[1];p=pathlib.Path(v+'-count');p.mkdir(exist_ok=True)
for f in pathlib.Path(v).glob('*.h'):shutil.copyfile(f,p/f.name)
f=p/'Tubes.h';s=f.read_text();s=s.replace('inline PowerTubeCurrents powerCurrents','inline unsigned long long tubeEvaluations=0,primaryEvaluations=0;\ninline PowerTubeCurrents powerCurrents').replace(' const bool plateActive=vp>=0.;',' ++tubeEvaluations;const bool plateActive=vp>=0.;');f.write_text(s)
f=p/'Amp.h';s=f.read_text().replace('auto residual=[&](double v){auto a=branch','auto residual=[&](double v){++primaryEvaluations;auto a=branch');f.write_text(s)
s=pathlib.Path('harness/bench.cpp').read_text().replace('p.auditFeedbackCalls=p.auditFeedbackExhausted=0;', 'tubeEvaluations=primaryEvaluations=0;p.auditFeedbackCalls=p.auditFeedbackExhausted=0;').replace("<<worst<<","<<worst<<','<<primaryEvaluations<<','<<tubeEvaluations<<")
(p/'count.cpp').write_text(s)
