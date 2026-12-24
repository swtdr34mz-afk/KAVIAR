// film from to step : the plugin's window with the sea; raw rgb24 1400x576 to stdout
#include "sea.h"
#include <cstdio>
#include <cstdlib>
#include <string>
typedef std::vector<uint8_t> B; B load(const char*n,int c){B b(1400*576*c);FILE*f=fopen(n,"rb");if(!f||fread(b.data(),1,b.size(),f)!=b.size()){fprintf(stderr,"no %s\n",n);exit(1);}fclose(f);return b;}
const float EDGE[12]={216.6f,309.4f,399.2f,489.3f,579.6f,670.1f,760.8f,851.8f,984.6f,1120.8f,1219.2f,1318.4f};
float ramp(float t,float a,float b,float u,float d){return sst(a,a+u,t)*(1-sst(b,b+d,t));}
// the lens: the water in front and far behind falls out of focus, bright spots bleed a little
void box(std::vector<float>&a,std::vector<float>&b,int w,int h,int r){auto pass=[&](std::vector<float>&s,std::vector<float>&d,int n,int m,int sn,int sm){
  #pragma omp parallel for
  for(int j=0;j<m;j++)for(int q=0;q<3;q++){float t=0;auto g=[&](int i){return s[(j*sm+std::clamp(i,0,n-1)*sn)*3+q];};for(int i=-r;i<=r;i++)t+=g(i);for(int i=0;i<n;i++){d[(j*sm+i*sn)*3+q]=t/(2*r+1);t+=g(i+r+1)-g(i-r);}}};pass(a,b,w,h,1,w);pass(b,a,h,w,w,1);}
void lens(const std::vector<float>&W,std::vector<float>&D){const int w=1400,h=576;static std::vector<float> a,b,c,t;t.resize(W.size());a=W;box(a,t,w,h,1);b=a;box(b,t,w,h,1);box(b,t,w,h,2);c=W;for(float&x:c)x=std::max(0.f,x-.03f);for(int i=0;i<3;i++)box(c,t,w,h,9);D.resize(W.size());
  #pragma omp parallel for
  for(int y=0;y<h;y++){float f=std::fabs(y-300)/300.f;f=sst(.18f,1.f,f);if(y>300)f*=.75f;for(int x=0;x<w*3;x++){int i=y*w*3+x;float v=f<.5f?mixf(W[i],W[i]*.35f+a[i]*.65f,f*2):mixf(W[i]*.35f+a[i]*.65f,a[i]*.4f+b[i]*.6f,f*2-1);D[i]=v*.93f+c[i]*.30f;}}}
int main(int c,char**a){int f0=atoi(a[1]),f1=atoi(a[2]),st=atoi(a[3]);const float FPS=25;Sea s;if(c>4)s.FA=atof(a[4]);if(c>5)EXPO=atof(a[5]);s.init();B cl=load("closed.rgb",3),op=load("open.rgb",3),li=load("lit.rgb",3),mk=load("mask.gray",1),sh=load("shade.gray",1);
 float lin[256];for(int i=0;i<256;i++)lin[i]=std::pow(i/255.f,2.2f);std::vector<uint8_t> near(1400*576);for(int y=0;y<576;y++)for(int x=0;x<1400;x++){for(int b=-6;b<=6&&!near[y*1400+x];b+=3)for(int a=-6;a<=6;a+=3)if(mk[std::clamp(y+b,0,575)*1400+std::clamp(x+a,0,1399)])near[y*1400+x]=1;}float px[11];for(int k=0;k<11;k++)px[k]=.5f*(EDGE[k]+EDGE[k+1]);s.place(px,262,2.2f);
 for(int i=f0-260;i<f0;i++)s.step(i/FPS,1/FPS);
 for(int n=f0;n<f1;n++){float t=n/FPS;s.step(t,1/FPS);if((n-f0)%st)continue;
  // two deep notes: which keys stand open, and the breath
  float key[11],br=std::max(ramp(t,3.0f,7.2f,.8f,1.3f),ramp(t,8.0f,13.2f,.9f,1.9f)),lift[11];const int A[11]={0,0,1,1,0,1,1,1,1,1,1},Q[11]={0,0,0,0,0,0,0,1,1,1,1};
  for(int k=0;k<11;k++){lift[k]=std::max(A[k]*ramp(t,3.0f,7.6f,.10f,.12f),Q[k]*ramp(t,7.9f,14.6f,.10f,.14f));key[k]=lift[k]*br*(1+.06f*std::sin(t*31+k));}
  B out(1400*576*3);static std::vector<float> W(1400*576*3),D,EM(1400*576*3),EA,EB,ET(1400*576*3);const int P=1400*576;
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<576;y++)for(int x=0;x<1400;x++){int i=y*1400+x;V3 sum{0,0,0};float em=0;if(near[i]){static const float O[4][2]={{.125f,.375f},{.625f,.125f},{.375f,.875f},{.875f,.625f}};for(auto&o:O){V3 e;float sl[2];V3 w=s.shade(x+o[0],y+o[1],t,1,key,e,sl)*(1-.72f*sh[i]/255.f);em+=e.x*.25f*(1-.35f*sh[i]/255.f);w.x=std::min(w.x,1.6f);w.y=std::min(w.y,1.6f);w.z=std::min(w.z,1.6f);sum=sum+w*.25f;}}W[i*3]=sum.x;W[i*3+1]=sum.y;W[i*3+2]=sum.z;EM[i*3]=em;}
  EA=EM;box(EA,ET,1400,576,1);box(EA,ET,1400,576,2);EB=EA;for(int q=0;q<3;q++)box(EB,ET,1400,576,13);
  lens(W,D);
  #pragma omp parallel for
  for(int i=0;i<1400*576;i++){float a=EM[i*3]*.45f+EA[i*3]*.45f+EB[i*3]*.22f;D[i*3]+=a;D[i*3+1]+=a*(.21f+.25f*std::min(a,1.f));D[i*3+2]+=a*(.020f+.05f*std::min(a,1.f));}
  #pragma omp parallel for schedule(static)
  for(int y=0;y<576;y++)for(int x=0;x<1400;x++){int i=y*1400+x;float m=mk[i]/255.f;float v[3]={0,0,0};
   if(m>0){float ed=std::min({x+.5f,y+.5f,1399.5f-x,575.5f-y});float fd=.18f+.82f*sst(0,34,ed);for(int q=0;q<3;q++)v[q]=tone(D[i*3+q]*fd)*m;
    uint32_t h=(uint32_t)(i*2654435761u)^(uint32_t)(n%400)*40503u;h^=h>>15;h*=2246822519u;h^=h>>13;h*=3266489917u;h^=h>>16;float gr=((h&1023)+((h>>10)&1023))/1023.f-1;float lu=(v[0]+v[1]+v[2])/3;for(int q=0;q<3;q++)v[q]=std::max(0.f,v[q]+gr*m*(.007f+.030f*lu));}
   float k=0,l=0;if(y<214){k=1;l=br;}else for(int q=0;q<11;q++){float g=sst(EDGE[q]-4,EDGE[q]+4,x)*(1-sst(EDGE[q+1]-4,EDGE[q+1]+4,x));k+=g*lift[q];l+=g*lift[q]*br;}
   float keep=1-sst(.55f,1,m);for(int q=0;q<3;q++){float p=cl[i*3+q]+(op[i*3+q]-cl[i*3+q])*k+(li[i*3+q]-op[i*3+q])*l;out[i*3+q]=(uint8_t)std::clamp(p*keep+255*v[q],0.f,255.f);}}
  fwrite(out.data(),1,out.size(),stdout);}
}
