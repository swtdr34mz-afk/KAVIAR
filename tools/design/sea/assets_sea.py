"""The flute alone, for the sea to move behind it: run once after ../assets.py, with mask.gray from prep.py in DIR.
closed/open/lit.jpg lose their old water, water.png = where the sea is seen. assets_sea.py DIR"""
import sys,os,numpy as np,cv2
D=sys.argv[1]+'/'; G=os.path.dirname(os.path.abspath(__file__))+'/../../../res/gui/'
m=np.fromfile(D+'mask.gray',np.uint8).reshape(576,1400).astype(np.float32)/255
w=np.zeros((960,1500),np.uint8); x0,y0,x1,y1,r=58,52,1441,611,8      # the rounded window
cv2.rectangle(w,(x0+r,y0),(x1-r,y1),255,-1); cv2.rectangle(w,(x0,y0+r),(x1,y1-r),255,-1)
for p in((x0+r,y0+r),(x1-r,y0+r),(x0+r,y1-r),(x1-r,y1-r)): cv2.circle(w,p,r,255,-1)
w=cv2.GaussianBlur(w,(0,0),1.2)[44:620,50:1450].astype(np.float32)/255
t=np.clip((m-.55)/.45,0,1); keep=1-t*t*(3-2*t); f=(1-w)+w*keep; sea=m*w
cv2.imwrite(G+'water.png',(sea*255+.5).astype(np.uint8))
for n in('closed','open','lit'):
    a=cv2.imread(G+n+'.jpg'); k=cv2.resize(f,(a.shape[1],a.shape[0]),interpolation=cv2.INTER_LINEAR)[...,None]; cv2.imwrite(G+n+'.jpg',np.clip(a*k,0,255).astype(np.uint8),[1,93,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
