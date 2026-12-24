// a dark sea, computed: two layers of waves (spectrum -> FFT), seen by a camera; foam where the crests fold
#pragma once
#include <vector>
#include <complex>
#include <cmath>
#include <algorithm>
#include <random>
#include <cstdint>
typedef std::complex<float> C; constexpr float PI_=3.14159265f;
inline float sat(float x){return x<0?0:x>1?1:x;} inline float mixf(float a,float b,float t){return a+(b-a)*t;} inline float sst(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
constexpr float LOOP=12,SLOW=.80f; struct V3{float x,y,z;}; inline V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};} inline V3 operator*(V3 a,float s){return{a.x*s,a.y*s,a.z*s};} inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;} inline V3 nrm(V3 a){return a*(1/std::sqrt(dot(a,a)));}
struct Layer{ int N; float L,lam; std::vector<C> h0,h,dx,dy,sx,sy; std::vector<float> om; std::vector<float> H,X,Y,SX,SY,F; std::vector<C> tw;
 void init(int n,float l,float wind,float ang,float amp,float kmin,float kmax,float lambda,int seed){N=n;L=l;lam=lambda;int M=N*N;h0.resize(M);h=dx=dy=sx=sy=h0;om.resize(M);H.assign(M,0);X=Y=SX=SY=F=H;std::mt19937 g(seed);std::normal_distribution<float> d;
  for(int j=0;j<N;j++)for(int i=0;i<N;i++){float kx=2*PI_*(i<N/2?i:i-N)/L,ky=2*PI_*(j<N/2?j:j-N)/L,k=std::sqrt(kx*kx+ky*ky);C r(d(g),d(g));float P=0;if(k>kmin&&k<kmax){float Lw=wind*wind/9.81f,c=(kx*std::cos(ang)+ky*std::sin(ang))/k;P=std::exp(-1/(k*Lw*k*Lw))/(k*k*k*k)*(c*c*(c<0?.15f:1)+.03f)*std::exp(-k*k/(kmax*kmax)*1.5f);}
   h0[j*N+i]=r*std::sqrt(P)*(2*PI_/L)*amp;{const float w0=2*PI_/LOOP;om[j*N+i]=std::max(1.f,std::round(std::sqrt(9.81f*k)*SLOW/w0))*w0;}}
  tw.resize(N/2);for(int i=0;i<N/2;i++)tw[i]=std::polar(1.f,2*PI_*i/N);}
 void norm(float rms){step(0,0,-9,1);double v=0;for(float x:H)v+=x*x;float k=rms/std::sqrt(v/(N*N));for(C&c:h0)c*=k;std::fill(F.begin(),F.end(),0.f);}
 void fft1(C*a){for(int i=1,j=0;i<N;i++){int b=N>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j)std::swap(a[i],a[j]);}for(int l=2;l<=N;l<<=1){int s=N/l;for(int i=0;i<N;i+=l)for(int k=0;k<l/2;k++){C u=a[i+k],v=a[i+k+l/2];C w=tw[k*s];v=C(v.real()*w.real()-v.imag()*w.imag(),v.real()*w.imag()+v.imag()*w.real());a[i+k]=u+v;a[i+k+l/2]=u-v;}}}
 void fft2(std::vector<C>&a){for(int j=0;j<N;j++)fft1(&a[j*N]);std::vector<C> c(N);for(int i=0;i<N;i++){for(int j=0;j<N;j++)c[j]=a[j*N+i];fft1(c.data());for(int j=0;j<N;j++)a[j*N+i]=c[j];}}
 // two real fields per transform
 void step(float t,float dt,float foamAt,float decay){const C I(0,1);for(int j=0;j<N;j++)for(int i=0;i<N;i++){int q=j*N+i,m=((N-j)%N)*N+(N-i)%N;float kx=2*PI_*(i<N/2?i:i-N)/L,ky=2*PI_*(j<N/2?j:j-N)/L,k=std::sqrt(kx*kx+ky*ky);C e=std::polar(1.f,om[q]*t),v=h0[q]*e+std::conj(h0[m])*std::conj(e);float ik=k>0?1/k:0;h[q]=v;dx[q]=(-I*kx*ik*v)+I*(-I*ky*ik*v);sx[q]=I*kx*v+I*(I*ky*v);}
  fft2(h);fft2(dx);fft2(sx);for(int q=0;q<N*N;q++){H[q]=h[q].real();X[q]=dx[q].real();Y[q]=dx[q].imag();SX[q]=sx[q].real();SY[q]=sx[q].imag();}
  float s=N/(2*L);for(int j=0;j<N;j++)for(int i=0;i<N;i++){int l=j*N+(i+N-1)%N,r=j*N+(i+1)%N,u=((j+N-1)%N)*N+i,d=((j+1)%N)*N+i;float a=(X[r]-X[l])*s,b=(Y[d]-Y[u])*s,c=(X[d]-X[u])*s;float J=(1+lam*a)*(1+lam*b)-lam*lam*c*c;float f=sat((foamAt-J)*1.6f);float&o=F[j*N+i];o=std::max(o*std::exp(-dt/decay),f);}}
 inline void at(float x,float y,float*o,int n)const{float u=x/L*N,v=y/L*N;float fu=std::floor(u),fv=std::floor(v);int i=(int)fu&(N-1),j=(int)fv&(N-1),i1=(i+1)&(N-1),j1=(j+1)&(N-1);u-=fu;v-=fv;const float*T[6]={H.data(),X.data(),Y.data(),SX.data(),SY.data(),F.data()};int a=j*N+i,b=j*N+i1,c=j1*N+i,d=j1*N+i1;for(int k=0;k<n;k++){const float*t=T[k];o[k]=(t[a]*(1-u)+t[b]*u)*(1-v)+(t[c]*(1-u)+t[d]*u)*v;}}
};
struct Noise{std::vector<float> t;Noise(){t.resize(256*256);std::mt19937 g(5);std::uniform_real_distribution<float>u;for(float&x:t)x=u(g);}
 float at(float x,float y)const{float fx=std::floor(x),fy=std::floor(y);int i=(int)fx&255,j=(int)fy&255;x-=fx;y-=fy;x=x*x*(3-2*x);y=y*y*(3-2*y);int i1=(i+1)&255,j1=(j+1)&255;return(t[j*256+i]*(1-x)+t[j*256+i1]*x)*(1-y)+(t[j1*256+i]*(1-x)+t[j1*256+i1]*x)*y;}
 float fbm(float x,float y,int o)const{float a=.5f,s=0;for(int k=0;k<o;k++){s+=a*at(x,y);x=x*2.03f+17;y=y*2.03f+9;a*=.5f;}return s;}};
struct Sea{float FA=.70f;Layer a,b;Noise n;float hmax=1;
 V3 eye{0,0,14};float pitch=.50f,fov=.62f; // looking along +y, down by pitch; fov: half width at distance 1
 V3 lamp[11];void place(const float*px,float py,float z){for(int k=0;k<11;k++){float u=(px[k]-700)/700*fov,v=(288-py)/700*fov,cp=std::cos(pitch),sp=std::sin(pitch);V3 d={u,cp+v*sp,-sp+v*cp};lamp[k]=eye+d*((z-eye.z)/d.z);}}
 void init(){a.init(256,170,13.5f,-1.05f,.62f,.02f,1.15f,1.15f,3);b.init(256,27,8.5f,-.75f,.50f,1.15f,22,1.0f,8);a.norm(1.15f);b.norm(.085f);}
 void step(float t,float dt){a.step(t,dt,FA,2.4f);b.step(t,dt,.45f,.8f);hmax=0;for(float x:a.H)hmax=std::max(hmax,std::fabs(x));hmax*=1.15f;}
 inline float height(float x,float y,float g)const{float o[3];a.at(x,y,o,3);a.at(x-a.lam*o[1],y-a.lam*o[2],o,3);float p[1];b.at(x,y,p,1);return g*(o[0]+p[0]*.8f);}
 // X,Y in 0..1400, 0..576 ; glow: the breath; g: how high the sea goes
 V3 shade(float X,float Y,float t,float g,const float*key,V3&ember,float*sl)const{
  float u=(X-700)/700*fov,v=(288-Y)/700*fov,cp=std::cos(pitch),sp=std::sin(pitch);V3 d=nrm({u,cp+v*sp,-sp+v*cp});if(d.z>-.02f)d.z=-.02f;
  float t0=(eye.z-hmax*g)/-d.z,t1=(eye.z+hmax*g)/-d.z,p=t0;const int S=22;float st=(t1-t0)/S,hit=t1,prev=t0;
  for(int i=1;i<=S;i++){p=t0+st*i;if(eye.z+d.z*p<height(eye.x+d.x*p,eye.y+d.y*p,g)){hit=p;break;}prev=p;}
  float lo=prev,hi=hit;for(int i=0;i<5;i++){float m=.5f*(lo+hi);if(eye.z+d.z*m<height(eye.x+d.x*m,eye.y+d.y*m,g))hi=m;else lo=m;}p=hi;float x=eye.x+d.x*p,y=eye.y+d.y*p;
  float o[6],q[6];a.at(x,y,o,3);float xx=x-a.lam*o[1],yy=y-a.lam*o[2];a.at(xx,yy,o,6);b.at(x,y,q,3);b.at(x-b.lam*q[1],y-b.lam*q[2],q,6);
  float far=std::exp(-p*.012f);float sx=g*(o[3]+q[3]*(.35f+.65f*far)),sy=g*(o[4]+q[4]*(.35f+.65f*far));V3 nn=nrm({-sx,-sy,1});float h=g*(o[0]+q[0]);
  V3 vv=d*-1;float c=std::max(.02f,dot(nn,vv));float fr=.02f+.98f*std::pow(1-c,5.f);fr=std::min(fr,.75f);V3 r=nn*(2*dot(nn,vv))+d;if(r.z<0)r.z=-r.z*.5f;
  // the sky: storm, one torn cold gap in the clouds far back
  float az=std::atan2(r.x,std::max(.05f,r.y));float cl=n.fbm(r.x/(r.z+.25f)*1.8f+.30f*std::cos(2*PI_*t/LOOP)+40,r.y/(r.z+.25f)*1.8f+.30f*std::sin(2*PI_*t/LOOP)+20,4);float hz=std::exp(-r.z*2.6f);
  float br=.010f+.085f*hz*(.15f+2.6f*cl*cl);float gap=std::exp(-(az+.38f)*(az+.38f)/.20f)*std::exp(-(r.z-.34f)*(r.z-.34f)/.050f)*(.35f+1.2f*cl);
  V3 sky={br*.50f+gap*.25f,br*.76f+gap*.36f,br*.96f+gap*.44f};
  V3 L=nrm({-.34f,.86f,.42f});float sp1=std::pow(std::max(0.f,dot(r,L)),220.f)*2.4f;
  float cr=sat(.5f+h/(2.2f*hmax*g+.01f));float back=std::pow(sat(dot(d,L)*.5f+.5f),2.f);
  V3 deep={.0005f,.0019f,.0028f};float ss=.017f*cr*cr*cr*(.4f+back)*sat(1.3f-nn.z*.6f);V3 col={deep.x+ss*.18f,deep.y+ss*.95f,deep.z+ss};
  col=col*(1-fr)+sky*fr;col=col+V3{.80f,.95f,1.f}*(sp1*fr*2.2f);
  // foam
  float tx=n.fbm(xx*1.7f,yy*1.7f,4),tx2=n.fbm(xx*.42f+9,yy*.42f,3);float web=1-std::fabs(2*tx-1)*1.6f;float f=sat(o[5]*1.25f+.22f*q[5]*cr);f*=sst(.18f,.62f,web*.55f+tx2*.55f+f*.35f-.22f);f=sat(f);
  float lit=.30f+.70f*sat(dot(nn,L));V3 fo={.120f*lit,.150f*lit,.172f*lit};col=col*(1-f*.9f)+fo*(f*.9f);
  // the breath glows on the water under the open keys: ember on the slopes that look up to them
  sl[0]=sx;sl[1]=sy;
  ember={0,0,0};{float e=0,q2=0;V3 n2=nrm({-g*(o[3]*1.1f+q[3]*2.3f),-g*(o[4]*1.1f+q[4]*2.3f),1});V3 r2=n2*(2*dot(n2,vv))+d;for(int k=0;k<11;k++){if(key[k]<.02f)continue;V3 w={lamp[k].x-x,lamp[k].y-y,lamp[k].z-h};float d2=dot(w,w);w=w*(1/std::sqrt(d2));float fall=26/(7+d2);e+=key[k]*std::pow(sat(dot(nn,w)),2.f)*fall;float rr=std::max(0.f,dot(r2,w));q2+=key[k]*(std::pow(rr,24.f)*.22f+std::pow(rr,95.f)*1.5f)*fall;}
   float a=q2*(fr*2.6f+.0045f)+e*(.0016f+.20f*f+.45f*ss);a*=.50f;ember={a*1.f,a*.25f,a*.026f};}
  float fog=1-std::exp(-std::max(0.f,p-24)*.0135f);V3 fc={.0018f,.0032f,.0048f};col=col*(1-fog)+fc*fog;
  float vx=(X-700)/700,vy=(Y-300)/300;float vig=1-.42f*sat((vx*vx*.75f+vy*vy*.40f)-.12f);ember=ember*((1-fog)*vig);return col*vig;}
};
inline float tone(float x){x*=2.35f;x=(x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f);return std::pow(sat(x),1/2.2f);}
