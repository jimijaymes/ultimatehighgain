// x86-64 trial. Run both screen roots together and freeze each converged lane.
struct PairResult {PowerTubeCurrents a,b;double err;};
inline PairResult loadedPair(Tube kind,double va,double vb,double ga,double gb,double avail,double r,double& seedA,double& seedB){
 const auto& f=powerProfile(kind);
 using V=__m128d;
 auto splat=[](double x){return _mm_set1_pd(x);};
 const V vp=_mm_max_pd(_mm_setzero_pd(),_mm_set_pd(vb,va)),vg=_mm_set_pd(gb,ga);
 const V one=splat(1.),base=vg+splat(f.da)*vp;
 double z[2]={std::clamp(seedA,0.,avail),std::clamp(seedB,0.,avail)},lo[2]={},hi[2]={avail,avail};
 PowerTubeCurrents c[2]{};double err[2]={};bool done[2]={};
 const auto& table=powerDivision[static_cast<size_t>(kind)];
 for(int j=0;j<14;j++){
  if(z[0]<50.||z[1]<50.){
    double ea,eb;auto a=powerLoaded(kind,va,ga,avail,r,ea,&seedA);auto b=powerLoaded(kind,vb,gb,avail,r,eb,&seedB);return {a,b,std::max(ea,eb)};
  }
  const V vs=_mm_loadu_pd(z),w=splat(f.soft)*vs,x=(base+splat(f.ds)*vs+splat(f.contact))/w;
  double xx[2],dd[2],yy[2],frac[2],aa[2],der[2];
  _mm_storeu_pd(xx,x);
  for(int k=0;k<2;k++)yy[k]=powerSoft.get(xx[k],dd[k]);
  const V d=_mm_loadu_pd(dd),y=_mm_loadu_pd(yy),u=w*y,root=_mm_sqrt_pd(u);
  const V du=splat(f.ds)*d+splat(f.soft)*(y-x*d),duDp=splat(f.da)*d;
  const V ik=splat(f.k)*u*root,scale=splat(1.5*f.k)*root,dik=scale*du,dikDp=scale*duDp;
  const V inv=one/(vp+vs);_mm_storeu_pd(frac,vp*inv);
  for(int k=0;k<2;k++)aa[k]=table.get(frac[k],der[k]);
  const V a=_mm_loadu_pd(aa),sl=_mm_loadu_pd(der)*inv*inv,daDs=(_mm_setzero_pd()-sl)*vp,daDp=sl*vs;
  const V ip=ik*a,is=ik*(one-a),ds=dik*(one-a)-ik*daDs;
  const V dp=dikDp*a+ik*daDp,dip=dik*a+ik*daDs,dis=dikDp*(one-a)-ik*daDp;
  double ip2[2],is2[2],ds2[2],dp2[2],dip2[2],dis2[2];
  _mm_storeu_pd(ip2,ip);_mm_storeu_pd(is2,is);_mm_storeu_pd(ds2,ds);_mm_storeu_pd(dp2,dp);_mm_storeu_pd(dip2,dip);_mm_storeu_pd(dis2,dis);
  for(int k=0;k<2;k++)if(!done[k]){
   bool active=(k?vb:va)>=0.;
   c[k]={ip2[k],is2[k],ds2[k],active?dp2[k]:0.,dip2[k],active?dis2[k]:0.};
   const double e=z[k]+r*is2[k]-avail;err[k]=std::abs(e);
   if(err[k]<1e-7){done[k]=true;continue;}
   if(e>0.)hi[k]=z[k];else lo[k]=z[k];
   double next=z[k]-e/(1.+r*ds2[k]);
   z[k]=(hi[k]==avail&&next>=hi[k]&&lo[k]<hi[k])?hi[k]:(next>lo[k]&&next<hi[k]?next:(lo[k]+hi[k])*.5);
  }
  if(done[0]&&done[1])break;
 }
 for(int k=0;k<2;k++){
  if(!done[k])z[k]=std::clamp(avail-r*c[k].is,0.,avail);
  c[k].dp-=c[k].dipDs*r*c[k].disDp/(1.+r*c[k].ds);
 }
 seedA=z[0];seedB=z[1];return {c[0],c[1],std::max(err[0],err[1])};
}
