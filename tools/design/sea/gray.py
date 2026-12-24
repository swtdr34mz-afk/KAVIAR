"""loop.mkv -> gray film (sea: root of green, glow: root of red) and its colour tables"""
import subprocess,numpy as np,cv2,sys
P=1408*816*3; p=subprocess.Popen(['ffmpeg','-v','error','-i','loop.mkv','-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE)
o=open('gray.yuv','wb'); c=np.full(1408*816//2,128,np.uint8).tobytes(); S=np.zeros((2,256,3)); Q=np.zeros((2,256,3)); N=np.zeros((2,256)); n=0
while True:
    b=p.stdout.read(P)
    if len(b)<P: break
    a=np.frombuffer(b,np.uint8).reshape(816,1408,3); g=np.vstack([a[:576,:,1],a[576:,:,0]]); o.write(g.tobytes()); o.write(c)
    if n%20==0:
        f=(a.astype(np.float64)**2)/255
        for t,(u,v) in enumerate(((0,576),(576,816))):
            k=g[u:v].ravel(); N[t]+=np.bincount(k,minlength=256)
            for q in range(3): w=f[u:v,:,q].ravel(); S[t,:,q]+=np.bincount(k,w,256); Q[t,:,q]+=np.bincount(k,w*w,256)
    n+=1
M=S/np.maximum(N,1)[...,None]; D=np.sqrt(np.maximum(Q/np.maximum(N,1)[...,None]-M*M,0)); print(n)
for t in(0,1):
    for i in(5,20,40,60,90,120,160,200,240): print(t,i,int(N[t,i]),M[t,i].round(1),D[t,i].round(1))
np.savez('lut.npz',M=M,N=N)
