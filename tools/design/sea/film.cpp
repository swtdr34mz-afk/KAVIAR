// film from to step : the plugin's window with the sea; raw rgb24 1400x576 to stdout
#include "sea.h"
#include <cstdio>
#include <cstdlib>
#include <string>
typedef std::vector<uint8_t> B; B load(const char*n,int c){B b(1400*576*c);FILE*f=fopen(n,"rb");if(!f||fread(b.data(),1,b.size(),f)!=b.size()){fprintf(stderr,"no %s\n",n);exit(1);}fclose(f);return b;}
const float EDGE[12]={216.6f,309.4f,399.2f,489.3f,579.6f,670.1f,760.8f,851.8f,984.6f,1120.8f,1219.2f,1318.4f};
float ramp(float t,float a,float b,float u,float d){return sst(a,a+u,t)*(1-sst(b,b+d,t));}
int main(int c,char**a){int f0=atoi(a[1]),f1=atoi(a[2]),st=atoi(a[3]);const float FPS=25;Sea s;if(c>4)s.FA=atof(a[4]);s.init();B cl=load("closed.rgb",3),op=load("open.rgb",3),li=load("lit.rgb",3),mk=load("mask.gray",1),sh=load("shade.gray",1);
 float lin[256];for(int i=0;i<256;i++)lin[i]=std::pow(i/255.f,2.2f);float px[11];for(int k=0;k<11;k++)px[k]=.5f*(EDGE[k]+EDGE[k+1]);s.place(px,262,2.2f);
 for(int i=-90;i<f0;i++)s.step((i+3000)/FPS,1/FPS);
 for(int n=f0;n<f1;n++){float t=n/FPS;s.step(t+120,1/FPS);if((n-f0)%st)continue;
  // two deep notes: which keys stand open, and the breath
  float key[11],br=std::max(ramp(t,2.6f,5.6f,.5f,1.0f),ramp(t,6.1f,10.2f,.6f,1.5f)),lift[11];const int A[11]={0,0,1,1,0,1,1,1,1,1,1},Q[11]={0,0,0,0,0,0,0,1,1,1,1};
  for(int k=0;k<11;k++){lift[k]=std::max(A[k]*ramp(t,2.6f,5.7f,.10f,.12f),Q[k]*ramp(t,6.0f,11.2f,.10f,.14f));key[k]=lift[k]*br*(1+.06f*std::sin(t*31+k));}
  B out(1400*576*3);
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<576;y++)for(int x=0;x<1400;x++){int i=y*1400+x;float m=mk[i]/255.f;float v[3]={0,0,0};
   if(m>0){V3 e;float sl[2];V3 w=s.shade(x+.5f,y+.5f,t,1,key,e,sl);float d=1-.72f*sh[i]/255.f;w=w*d;float ed=std::min({x+.5f,y+.5f,1399.5f-x,575.5f-y});float fd=.25f+.75f*sst(0,26,ed);
    float R[3]={0,0,0};if(false){float ry=y+sl[1]*46,rx=x-sl[0]*46;int X=std::clamp((int)rx,0,1399),Y=std::clamp((int)ry,0,575);int j=Y*1400+X;if(mk[j]>250&&Y>325)for(int q=0;q<3;q++)R[q]=std::max(0.f,lin[cl[j*3+q]]-.004f)*.55f;}
    v[0]=tone((w.x+e.x+R[0])*fd)*m;v[1]=tone((w.y+e.y+R[1])*fd)*m;v[2]=tone((w.z+e.z+R[2])*fd)*m;}
   float k=0,l=0;if(y<214){k=1;l=br;}else for(int q=0;q<11;q++){float g=sst(EDGE[q]-4,EDGE[q]+4,x)*(1-sst(EDGE[q+1]-4,EDGE[q+1]+4,x));k+=g*lift[q];l+=g*lift[q]*br;}
   float keep=1-sst(.55f,1,m);for(int q=0;q<3;q++){float p=cl[i*3+q]+(op[i*3+q]-cl[i*3+q])*k+(li[i*3+q]-op[i*3+q])*l;out[i*3+q]=(uint8_t)std::clamp(p*keep+255*v[q],0.f,255.f);}}
  fwrite(out.data(),1,out.size(),stdout);}
}
