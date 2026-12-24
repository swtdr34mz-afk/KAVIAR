// score (time dur key vel / b time breath) -> raw stereo float.  render SCORE OUT [even 0|1] [rate] [knob=value ...]
#include "../dsp/pequod.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
struct Ev{double t;int k;float v;};
int main(int c,char**a){const float sr=c>4?atof(a[4]):48000;std::vector<Ev> e;std::vector<std::pair<double,float>> b;char ln[200];double end=0;FILE*f=fopen(a[1],"r");
 while(fgets(ln,200,f)){double t,d;int k;float v;if(ln[0]=='b'){sscanf(ln+1,"%lf %f",&t,&v);b.push_back({t,v});}else if(sscanf(ln,"%lf %lf %d %f",&t,&d,&k,&v)==4){e.push_back({t,k,v});e.push_back({t+d,k,0});end=std::max(end,t+d);}}fclose(f);end+=4;
 std::stable_sort(e.begin(),e.end(),[](auto&x,auto&y){return x.t<y.t||(x.t==y.t&&x.v>y.v);});static kv::Player pl;auto&o=pl.e;o.even=c>3?atoi(a[3]):1;
 for(int i=5;i<c;++i){char n[20];float v;if(sscanf(a[i],"%19[a-z]=%f",n,&v)==2){struct{const char*n;float*p;}T[]={{"pipe",&o.k.pipe},{"sub",&o.k.sub},{"air",&o.k.air},{"bite",&o.k.bite},{"glide",&o.k.glide},{"keys",&o.k.keys},{"room",&o.k.room}};for(auto&t:T)if(!strcmp(t.n,n))*t.p=v;}}
 pl.prepare(sr);FILE*g=fopen(a[2],"wb");size_t i=0,bi=0;float L[32],R[32];auto t0=std::chrono::steady_clock::now();
 for(double t=0;t<end;t+=32/sr){while(bi+1<b.size()&&b[bi+1].first<=t)++bi;if(b.size()){float w=b[bi].second;if(bi+1<b.size()&&t>b[bi].first)w+=(b[bi+1].second-w)*(float)((t-b[bi].first)/(b[bi+1].first-b[bi].first));o.breath=w;}
  while(i<e.size()&&e[i].t<=t){if(e[i].v>0)o.note(e[i].k,e[i].v);else if(o.key==e[i].k)o.off();++i;}
  for(int s=0;s<32;++s)pl.next(L[s],R[s]);for(int s=0;s<32;++s){fwrite(L+s,4,1,g);fwrite(R+s,4,1,g);}}
 fclose(g);printf("cpu %.1f %%\n",100*std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()/end);}
