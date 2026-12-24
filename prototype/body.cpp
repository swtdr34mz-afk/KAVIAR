// second build: SAUNA's KESSELDRUCK is the body with its own fundamental, HEILANDZACK's 16' pipe stands an octave below,
// its blown tube gives the air. Everything glides together. Lows stay dry and in the middle, only the rest gets a room.
// body SCORE OUT SAUNA SUB TUBE ROOM
#include "hz/sounds.h"
#include "sn/sauna.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace std; struct Ev{double t;int k;float v;};
struct HP2{float a[2]={},b[2]={};float run(int c,float x,float g){a[c]+=g*(x-a[c]);x-=a[c];b[c]+=g*(x-b[c]);return x-b[c];}};
int main(int c,char**a){
  const float sr=48000,GS=atof(a[3]),GO=atof(a[4]),GT=atof(a[5]),RM=atof(a[6]);
  vector<Ev> e;vector<pair<double,float>> b;char ln[200];double end=0;FILE*f=fopen(a[1],"r");
  while(fgets(ln,200,f)){double t,d;int k;float v;if(ln[0]=='b'){sscanf(ln+1,"%lf %f",&t,&v);b.push_back({t,v});}else if(sscanf(ln,"%lf %lf %d %f",&t,&d,&k,&v)==4){e.push_back({t,k,v});e.push_back({t+d,k,0});end=max(end,t+d);}}
  fclose(f);end+=4;stable_sort(e.begin(),e.end(),[](auto&x,auto&y){return x.t<y.t||(x.t==y.t&&x.v>y.v);});
  static hz::Church room;room.prepare(sr);room.still=true;room.set(2.6f);
  static hz::Pipe pipe[8];vector<hz::Pipe> none;hz::Rng rg;pk::Engine tube;tube.prepare(sr);auto&s=tube.s;s.mono=true;s.inst=pk::CONTRABASS;s.air=.85f;s.life=.35f;s.vib=0;s.warm=.5f;s.room=0;s.spread=0;s.volume=.55f;
  using namespace sna;Engine n;n.prepare(sr,32);float v[NPARAMS];presetValues(1,v);v[R_BYPASS]=1;v[R_MIX]=0;v[S_GAIN]=.46f;v[M_BREATH_GEN]=.36f;v[M_BREATH_LPF]=.08f;v[P_EMB]=.38f;v[V_SPREAD]=0;v[V_GLIDE]=.15f;v[P_BRASS]=.65f;
  if(const char*q=getenv("SET")){string z=q;size_t p=0;while(p<z.size()){size_t e2=z.find(',',p);if(e2==string::npos)e2=z.size();string t=z.substr(p,e2-p);size_t k=t.find(':');int id=paramIndex(t.substr(0,k).c_str());if(id>=0)v[id]=atof(t.c_str()+k+1);else fprintf(stderr,"? %s\n",t.c_str());p=e2+1;}}
  for(int i=0;i<NPARAMS;++i)n.setParam(i,v[i]);
  float oct=.5f,br=.4f,want=.4f,hf=60,target=60,so=0,st=0;int key=-1;HP2 h1,h2,h3;float lp[2][2]={};hz::Pipe*cur=nullptr;
  FILE*g=fopen(a[2],"wb");size_t i=0,bi=0;float L[32],R[32];const float gr=1-exp(-6.2832f*130/sr);
  for(double t=0;t<end;t+=32/sr){
    while(bi+1<b.size()&&b[bi+1].first<=t)++bi;if(b.size()){want=b[bi].second;if(bi+1<b.size()&&t>b[bi].first){float x=(t-b[bi].first)/(b[bi+1].first-b[bi].first);want+=(b[bi+1].second-want)*x;}}
    br+=(want-br)*.02f;n.controller(0,2,br);tube.expr=.45f+.55f*br;
    while(i<e.size()&&e[i].t<=t){
      if(e[i].v>0){const int k=e[i].k;const bool bound=key>=0;target=440*exp2((k-69)/12.f);n.noteOn(0,k,e[i].v);tube.noteOn(k,.75f);
        if(!bound){hf=target;cur=nullptr;for(auto&q:pipe)if(!q.live){cur=&q;break;}if(cur){oct=k<27?1.f:.5f;cur->start({hz::SUBBASS,oct<1?-12.f:0.f,1,0,2,-.30f},0,k,sr,e[i].v,rg,(uint32_t)k,none,0,1,.7f);cur->gl=cur->gr=.7f;}}
        key=k;}
      else{n.noteOff(0,e[i].k);tube.noteOff(e[i].k);if(e[i].k==key){if(cur)cur->stopIt();cur=nullptr;key=-1;}}
      ++i;}
    hf+=(target-hf)*(1-exp(-32/(.022f*sr)));if(cur){if(oct<1&&hf<38.f)oct=1.f;else if(oct>=1&&hf>42.f)oct=.5f;cur->f=hf*oct;}
    float l[32],r[32],x[32]={},y[32]={},p[32],q[32];n.render(l,r,32);for(auto&u:pipe)if(u.live)u.run(x,y,sr,0,0,0);tube.render(p,q,32);
    const float so1=GO*(oct<1?clamp((hf-42.f)/4.f,0.f,1.f):clamp((40.f-hf)/3.f,0.f,.8f))*(.70f+.30f*br),st1=GT*(.55f+.45f*br),ht=1-exp(-6.2832f*hf*1.7f/sr),top=1-exp(-6.2832f*(2600+4200*br)/sr);
    float A[32],B[32];
    for(int s2=0;s2<32;++s2){so+=.0008f*(so1-so);st+=.0008f*(st1-st);float w[2]={GS*l[s2],GS*r[s2]},tb[2]={p[s2],q[s2]};
      for(int h=0;h<2;++h){w[h]+=st*h1.run(h,tb[h],ht);lp[h][0]+=top*(w[h]-lp[h][0]);lp[h][1]+=top*(lp[h][0]-lp[h][1]);w[h]=lp[h][1];}
      A[s2]=h2.run(0,w[0],gr);B[s2]=h2.run(1,w[1],gr);L[s2]=w[0]+so*x[s2];R[s2]=w[1]+so*y[s2];}
    room.run(A,B,32,0,RM);for(int s2=0;s2<32;++s2){L[s2]+=A[s2];R[s2]+=B[s2];}
    for(int s2=0;s2<32;++s2){fwrite(L+s2,4,1,g);fwrite(R+s2,4,1,g);}}
  fclose(g);}
