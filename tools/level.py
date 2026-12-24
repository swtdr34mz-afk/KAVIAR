"""Every key as loud as its neighbours -> dsp/level.inc.  level.py  (builds, measures keys 22..60 at three strengths of breath, corrects, twice)"""
import subprocess,numpy as np,os
H=os.path.dirname(os.path.abspath(__file__))+'/..'; os.chdir(H); K=list(range(22,61))
F=np.array([20,25,31.5,40,50,63,80,100,125,160,200,250,315,400,500,630,800,1000,1600,2500,4000,8000,16000]); D=np.array([113.,104,96.,88.5,82.5,77.5,73.,69.5,66.5,64,62.5,61.5,61,61,61.5,62.5,63.5,65,67,61.5,60.5,74,80])-65
def save(e): open('dsp/level.inc','w').write('/* made by tools/level.py: what makes every key as loud as its neighbours, dB, keys 22..60 */\nstatic const float EVEN[39] = {'+', '.join('%.1ff'%v for v in e)+'};\n')
def build(): subprocess.run('g++ -std=c++17 -O3 -march=x86-64-v3 -ffast-math -fno-finite-math-only tools/render.cpp dsp/sn/engine.cpp dsp/sn/presets.cpp -o /tmp/kr',shell=True,check=True)
def measure():
    o=[];b=[];t=0; import random; Q=[(v,k) for v in(.4,.65,.9) for k in random.Random(3).sample(K,len(K))]
    for v,k in Q: o.append(f'{t:g} 2 {k} .7'); b+=[f'b{t:g} {v}',f'b{t+2.75:g} {v}']; t+=2.8
    open('/tmp/lv','w').write('\n'.join(o+b)+'\n'); subprocess.run(['/tmp/kr','/tmp/lv','/tmp/lv.f32','1','48000','keys=0','room=0'],check=True,capture_output=True); x=np.fromfile('/tmp/lv.f32',np.float32).reshape(-1,2).mean(1).astype(float); R={}
    for i,(v,k) in enumerate(Q):
        s=x[int((i*2.8+.8)*48000):int((i*2.8+1.95)*48000)]; X=abs(np.fft.rfft(s*np.hanning(len(s))))**2; f=np.fft.rfftfreq(len(s),1/48000); w=10**(-np.interp(np.log(f[1:]),np.log(F),D)/10)
        R.setdefault(k,[]).append((10*np.log10((X[1:]*w).sum()),20*np.log10(s.std()+1e-9)))
    return np.array([R[k] for k in K])
e=np.zeros(39)
for turn in range(3):
    save(e); build(); m=measure(); q=.35*m[:,:,0].mean(1)+.65*m[:,:,1].mean(1)      # mostly the plain level: small keys must not lose their weight
    sm=np.array([np.average(q,weights=np.exp(-.5*((np.arange(39)-i)/5.)**2)) for i in range(39)]); d=q-sm; print(turn,'spread %.2f'%d.std(),'worst',[(K[i],round(d[i],1)) for i in np.argsort(-abs(d))[:6]],'rms by key',np.round(m[:,1,1][::3],1))
    if turn<2: e=np.clip(e-.9*d,-4,4.5)
