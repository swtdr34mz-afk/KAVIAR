import numpy as np,wave,subprocess,sys
from PIL import Image
f,name=sys.argv[1:3];n=48000
x=np.fromfile(f,np.float32).reshape(-1,2).astype(float)[:int(37.5*n)];k=int(1.5*n);x[-k:]*=np.linspace(1,0,k)[:,None]**2
def lu(x):return float(subprocess.run(['ffmpeg','-f','f32le','-ar','48000','-ac','2','-i','-','-af','ebur128','-f','null','-'],input=x.astype(np.float32).tobytes(),capture_output=True).stderr.decode().split('Integrated loudness:')[1].split('I:')[1].split('LUFS')[0])
x=x/abs(x).max()*.5;x*=10**((-19-lu(x))/20);pk=abs(x).max()
if pk>.7:x*=.7/pk
print('LUFS',lu(x),'peak dB %.1f'%(20*np.log10(abs(x).max())),'corr %.2f'%np.corrcoef(x.T)[0,1])
d=np.diff(x[:,0],4);m=len(d)//240;e=10*np.log10((d[:m*240].reshape(m,240)**2).mean(1)+1e-13);b=np.array([np.median(e[max(0,i-20):i+20]) for i in range(m)]);print('spikes',[(round(i*.005,2),round(e[i]-b[i])) for i in np.where(e-b>12)[0]])
r=np.random.default_rng(1);q=np.clip(np.round(x*32767+r.random(x.shape)-r.random(x.shape)),-32768,32767).astype('<i2')
w=wave.open(name,'wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(n);w.writeframes(q.tobytes());w.close()
subprocess.run(['ffmpeg','-v','error','-y','-i',name,'-lavfi','aresample=8000,showspectrumpic=s=1300x600:scale=log:fscale=log:start=20:stop=3000:drange=80','spec.png'])
