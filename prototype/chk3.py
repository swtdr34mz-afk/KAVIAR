import numpy as np,sys
n=48000;K=list(range(18,50,2))
for f in sys.argv[1:]:
    x=np.fromfile(f,np.float32).reshape(-1,2).astype(float).mean(1);t=0;print(f)
    for v in(.3,.65,1):
        print(' breath',v)
        for k in K:
            f0=440*2**((k-69)/12);s=x[int((t+.6)*n):int((t+1.6)*n)];t+=1.9;S=abs(np.fft.rfft(s*np.hanning(len(s)),1<<19));q=np.fft.rfftfreq(1<<19,1/n);l=[];c=[]
            for m in(.5,1,2,3,4,5,6,8):
                w=(q>f0*(m-.2))&(q<f0*(m+.2));j=S[w].argmax();l.append(S[w][j]);c.append(1200*np.log2(q[w][j]/f0/m))
            l=np.array(l)/480000*40;d=20*np.log10(l+1e-9);u=np.argsort(-d)[:4];print('  %d %5.1fHz rms %.1f'%(k,f0,20*np.log10(s.std()+1e-9)),d.round().astype(int).tolist(),'cent',[round(float(c[z]),1) for z in u])
