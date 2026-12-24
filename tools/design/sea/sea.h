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
constexpr float LOOP=16,SLOW=.46f,T0=4.2f; struct V3{float x,y,z;}; inline V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};} inline V3 operator*(V3 a,float s){return{a.x*s,a.y*s,a.z*s};} inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;} inline V3 nrm(V3 a){return a*(1/std::sqrt(dot(a,a)));}
struct Layer{ int N; float L,lam; std::vector<C> h0,h,dx,dy,sx,sy; std::vector<float> om; std::vector<float> H,X,Y,SX,SY,F; std::vector<C> tw;
 void init(int n,float l,float wind,float ang,float amp,float kmin,float kmax,float lambda,int seed){N=n;L=l;lam=lambda;int M=N*N;h0.resize(M);h=dx=dy=sx=sy=h0;om.resize(M);H.assign(M,0);X=Y=SX=SY=F=H;std::mt19937 g(seed);std::normal_distribution<float> d;
  for(int j=0;j<N;j++)for(int i=0;i<N;i++){float kx=2*PI_*(i<N/2?i:i-N)/L,ky=2*PI_*(j<N/2?j:j-N)/L,k=std::sqrt(kx*kx+ky*ky);C r(d(g),d(g));float P=0;if(k>kmin&&k<kmax){float Lw=wind*wind/9.81f,c=(kx*std::cos(ang)+ky*std::sin(ang))/k;P=std::exp(-1/(k*Lw*k*Lw))/(k*k*k*k)*(c*c*(c<0?.15f:1)+.03f)*std::exp(-k*k/(kmax*kmax)*1.5f);}
   h0[j*N+i]=r*std::sqrt(P)*(2*PI_/L)*amp;{const float w0=2*PI_/12;om[j*N+i]=std::max(1.f,std::round(std::sqrt(9.81f*k)*.80f/w0))*w0;}}
  tw.resize(N/2);for(int i=0;i<N/2;i++)tw[i]=std::polar(1.f,2*PI_*i/N);}
 void norm(float rms){step(0,0,-9,1);double v=0;for(float x:H)v+=x*x;float k=rms/std::sqrt(v/(N*N));for(C&c:h0)c*=k;std::fill(F.begin(),F.end(),0.f);}
 void slower(){for(int j=0;j<N;j++)for(int i=0;i<N;i++){int q=j*N+i;float kx=2*PI_*(i<N/2?i:i-N)/L,ky=2*PI_*(j<N/2?j:j-N)/L,k=std::sqrt(kx*kx+ky*ky);double w=2*M_PI/LOOP,n=std::max(1.,std::round(std::sqrt(9.81*k)*SLOW/w))*w;h0[q]*=std::polar(1.f,(float)std::fmod((om[q]-n)*T0,2*M_PI));om[q]=n;}}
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
// foam as it lies on real water: a torn net of threads, three sizes, bent by the current; tiles after 1024
struct Lace{static constexpr int M=1024;std::vector<float> t;Lace(){t.resize(M*M);std::mt19937 g(11);std::uniform_real_distribution<float>u;auto cells=[&](int n){std::vector<float> p(n*n*2);for(float&x:p)x=u(g);return p;};int n1=14,n2=37,n3=90;auto p1=cells(n1),p2=cells(n2),p3=cells(n3);
  auto edge=[&](const std::vector<float>&p,int n,float x,float y){x*=n;y*=n;int cx=(int)std::floor(x),cy=(int)std::floor(y);float f1=9,f2=9;for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){int a=((cx+i)%n+n)%n,b=((cy+j)%n+n)%n;float dx=cx+i+p[(b*n+a)*2]-x,dy=cy+j+p[(b*n+a)*2+1]-y,d=std::sqrt(dx*dx+dy*dy);if(d<f1){f2=f1;f1=d;}else if(d<f2)f2=d;}return f2-f1;};
  #pragma omp parallel for
  for(int y=0;y<M;y++)for(int x=0;x<M;x++){float X=x/(float)M,Y=y/(float)M,w=2*PI_;float wx=.016f*std::sin(w*(3*Y+X))+.008f*std::sin(w*(7*Y-4*X)+2)+.004f*std::sin(w*(17*Y+9*X)),wy=.016f*std::sin(w*(3*X-2*Y)+1)+.008f*std::sin(w*(8*X+5*Y))+.004f*std::sin(w*(19*X-6*Y)+3);
   float a=edge(p1,n1,X+wx,Y+wy),b=edge(p2,n2,X+wx*1.2f,Y+wy*1.2f),c=edge(p3,n3,X+wx,Y+wy);t[y*M+x]=.50f*std::exp(-a*7)+.32f*std::exp(-b*5)+.18f*std::exp(-c*3.5f);}}
 float at(float x,float y)const{x=(x-std::floor(x))*M;y=(y-std::floor(y))*M;int i=(int)x&(M-1),j=(int)y&(M-1),i1=(i+1)&(M-1),j1=(j+1)&(M-1);x-=std::floor(x);y-=std::floor(y);return(t[j*M+i]*(1-x)+t[j*M+i1]*x)*(1-y)+(t[j1*M+i]*(1-x)+t[j1*M+i1]*x)*y;}};
struct Sea{float FA=.70f;Lace lace;Layer a,b,c3;Noise n;float hmax=1;
 V3 eye{0,0,14};float pitch=.50f,fov=.62f; // looking along +y, down by pitch; fov: half width at distance 1
 V3 lamp[11];void place(const float*px,float py,float z){for(int k=0;k<11;k++){float u=(px[k]-700)/700*fov,v=(288-py)/700*fov,cp=std::cos(pitch),sp=std::sin(pitch);V3 d={u,cp+v*sp,-sp+v*cp};lamp[k]=eye+d*((z-eye.z)/d.z);}}
 void init(){a.init(256,170,13.5f,-1.05f,.62f,.02f,1.15f,1.15f,3);b.init(256,27,8.5f,-.75f,.50f,1.15f,22,1.0f,8);a.norm(1.15f);b.norm(.085f);c3.init(256,6.1f,5,-.6f,.5f,5.5f,125,.6f,21);c3.norm(.021f);a.slower();b.slower();c3.slower();}
 void step(float t,float dt){a.step(t,dt,FA,5.0f);b.step(t,dt,.45f,1.6f);c3.step(t,dt,-9,1);hmax=0;for(float x:a.H)hmax=std::max(hmax,std::fabs(x));hmax*=1.15f;}
 inline float height(float x,float y,float g)const{float o[3];a.at(x,y,o,3);a.at(x-a.lam*o[1],y-a.lam*o[2],o,3);float p[1];b.at(x,y,p,1);return g*(o[0]+p[0]*.8f);}
 // X,Y in 0..1400, 0..576 ; glow: the breath; g: how high the sea goes
 V3 shade(float X,float Y,float t,float g,const float*key,V3&ember,float*sl)const{
  float u=(X-700)/700*fov,v=(288-Y)/700*fov,cp=std::cos(pitch),sp=std::sin(pitch);V3 d=nrm({u,cp+v*sp,-sp+v*cp});if(d.z>-.02f)d.z=-.02f;
  float t0=(eye.z-hmax*g)/-d.z,t1=(eye.z+hmax*g)/-d.z,p=t0;const int S=34;float st=(t1-t0)/S,hit=t1,prev=t0;
  for(int i=1;i<=S;i++){p=t0+st*i;if(eye.z+d.z*p<height(eye.x+d.x*p,eye.y+d.y*p,g)){hit=p;break;}prev=p;}
  float lo=prev,hi=hit;for(int i=0;i<7;i++){float m=.5f*(lo+hi);if(eye.z+d.z*m<height(eye.x+d.x*m,eye.y+d.y*m,g))hi=m;else lo=m;}p=hi;float x=eye.x+d.x*p,y=eye.y+d.y*p;
  float o[6],q[6];a.at(x,y,o,3);float xx=x-a.lam*o[1],yy=y-a.lam*o[2];a.at(xx,yy,o,6);b.at(x,y,q,3);b.at(x-b.lam*q[1],y-b.lam*q[2],q,6);
  float far=std::exp(-p*.012f);float sx=g*(o[3]+q[3]*(.35f+.65f*far)),sy=g*(o[4]+q[4]*(.35f+.65f*far));float z[6];c3.at(x+3,y+1,z,6);float cx_=2*PI_*t/LOOP,gust=sst(.30f,.68f,n.fbm(x*.13f+.5f*std::cos(cx_)+50,y*.17f+.5f*std::sin(cx_)+50,3));float mic=(.18f+1.0f*gust)*(.25f+.75f*far);sx+=z[3]*mic;sy+=z[4]*mic;V3 nn=nrm({-sx,-sy,1});float h=g*(o[0]+q[0]);
  V3 vv=d*-1;float c=std::max(.02f,dot(nn,vv));float fr=.02f+.98f*std::pow(1-c,5.f);fr=std::min(fr,.46f);V3 r=nn*(2*dot(nn,vv))+d;if(r.z<0)r.z=-r.z*.5f;
  // the sky: storm, one torn cold gap in the clouds far back
  float az=std::atan2(r.x,std::max(.05f,r.y));float cl=n.fbm(r.x/(r.z+.25f)*1.8f+.30f*std::cos(2*PI_*t/LOOP)+40,r.y/(r.z+.25f)*1.8f+.30f*std::sin(2*PI_*t/LOOP)+20,4);float hz=std::exp(-r.z*2.6f);
  float br=.010f+.085f*hz*(.15f+2.6f*cl*cl);float gap=std::exp(-(az+.38f)*(az+.38f)/.20f)*std::exp(-(r.z-.34f)*(r.z-.34f)/.050f)*(.35f+1.2f*cl);
  V3 sky={br*.50f+gap*.27f,br*.76f+gap*.355f,br*.94f+gap*.41f};
  V3 L=nrm({-.34f,.86f,.42f});float sp1=std::pow(std::max(0.f,dot(r,L)),220.f)*2.4f;
  float cr=sat(.5f+h/(2.2f*hmax*g+.01f));float back=std::pow(sat(dot(d,L)*.5f+.5f),2.f);
  V3 deep={.0004f,.0012f,.0017f};float ss=.012f*cr*cr*cr*(.4f+back)*sat(1.3f-nn.z*.6f);V3 col={deep.x+ss*.18f,deep.y+ss*.95f,deep.z+ss};
  col=col*(1-fr)+sky*fr;col=col+V3{.80f,.95f,1.f}*(sp1*fr*2.2f);
  // foam
  float ca=std::cos(-.95f),sa=std::sin(-.95f),fx=(xx*ca+yy*sa),fy=(-xx*sa+yy*ca);   // threads drawn out along the wind
  float net=lace.at(fx/24.f,fy/15.f),net2=lace.at(fx/7.3f+.37f,fy/5.1f+.21f),old=n.fbm(xx*.16f+31,yy*.16f+7,3);
  float am=sat(o[5]*1.15f)+.62f*sst(.42f,.72f,old)*(.45f+.55f*cr);float tex=net*.62f+net2*.38f;
  float f=sst(.62f-.50f*am,.98f-.50f*am,tex)*sat(am*1.5f)*(.55f+.45f*sat(am));f=std::max(f,sst(.55f,1.f,o[5])*sst(.22f,.6f,net2)*.95f);f=sat(f)*(.35f+.65f*far)*.8f;
  float lit=.30f+.70f*sat(dot(nn,L));V3 fo={.135f*lit,.160f*lit,.174f*lit};col=col*(1-f*.9f)+fo*(f*.9f);
  // the breath glows on the water under the open keys: ember on the slopes that look up to them
  sl[0]=sx;sl[1]=sy;
  ember={0,0,0};{float e=0,q2=0;V3 n2=nrm({-g*(o[3]+q[3]*1.5f)-z[3]*mic*1.3f,-g*(o[4]+q[4]*1.5f)-z[4]*mic*1.3f,1});V3 r2=n2*(2*dot(n2,vv))+d;for(int k=0;k<11;k++){if(key[k]<.02f)continue;V3 w={lamp[k].x-x,lamp[k].y-y,lamp[k].z-h};float d2=dot(w,w);w=w*(1/std::sqrt(d2));float fall=26/(7+d2);e+=key[k]*std::pow(sat(dot(nn,w)),2.f)*fall;float rr=std::max(0.f,dot(r2,w));q2+=key[k]*(std::pow(rr,8.f)*.02f+std::pow(rr,110.f)*1.5f)*fall;}
   float a=q2*(fr*2.6f+.0045f)+e*(.0006f+.035f*f+.30f*ss);a=6.0f*a*a/(.16f+a);a=std::min(a*.55f,1.5f);ember={a,0,0};}
  float fog=1-std::exp(-std::max(0.f,p-24)*.0135f);V3 fc={.0018f,.0032f,.0048f};col=col*(1-fog)+fc*fog;
  float vx=(X-700)/700,vy=(Y-300)/300;float vig=1-.42f*sat((vx*vx*.75f+vy*vy*.40f)-.12f);ember=ember*((1-fog)*vig);return col*vig;}
};
static float EXPO=1.75f; inline float tone(float x){x=std::max(0.f,x*EXPO-.0022f);x=(x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f);return std::pow(sat(x),1/2.2f);}
