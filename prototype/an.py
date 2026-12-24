import sys,numpy as np
for f in sys.argv[1:]:
    x=np.fromfile(f,np.float32).reshape(-1,2).astype(float);n=48000;print(f,'peak %.2f'%abs(x).max(),'finite',np.isfinite(x).all())
    print(' rms/s',*np.round(20*np.log10(np.sqrt((x[:len(x)//n*n].reshape(-1,n*2)**2).mean(1))+1e-6)).astype(int))
    X=np.abs(np.fft.rfft(x[:,0]))**2;q=np.fft.rfftfreq(len(x),1/n);print(' bands',*['%d:%d'%(a,round(10*np.log10(X[(q>=a)&(q<b)].sum()/X.sum()+1e-12))) for a,b in((30,60),(60,125),(125,250),(250,500),(500,1000),(1000,2000),(2000,4000),(4000,16000))])
