"""lut.npz of gray.py -> src/film/tint.h, the colour of every brightness"""
import numpy as np,os
z=np.load('lut.npz'); M=z['M'];N=z['N']; o='/* made by tools/design/sea/tint.py: the colour of every brightness (red, green, blue); first the sea, then the glow */\nstatic const unsigned char SEA_TINT[2][256][3] = {'
for t in(0,1):
    i=np.arange(256); m=np.zeros((256,3)); ok=N[t]>30
    for q in range(3): m[:,q]=np.interp(i,i[ok],M[t][ok,q])
    own=1 if t==0 else 0; f=i*i/255.; m[:,own]=f; last=i[ok].max(); k=np.array([1,2,3,2,1])/9.
    for q in range(3):
        if q!=own: m[last:,q]=np.minimum(255,m[last,q]+(f[last:]-f[last])); m[2:-2,q]=np.convolve(m[:,q],k,'valid')
    if t: m[:3]=0
    o+='\n{'+','.join('{%d,%d,%d}'%tuple(np.clip(r+.5,0,255).astype(int)) for r in m)+'},'
open(os.path.dirname(os.path.abspath(__file__))+'/../../../src/film/tint.h','w').write(o+'\n};\n')
