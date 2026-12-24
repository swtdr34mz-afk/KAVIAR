import sys,numpy as np,cv2,time
bg=cv2.cvtColor(cv2.imread('/tmp/shots/still.png'),cv2.COLOR_BGR2RGB); m=np.zeros((960,1500),np.uint8)
x0,y0,x1,y1,r=58,52,1441,611,8
cv2.rectangle(m,(x0+r,y0),(x1-r,y1),255,-1); cv2.rectangle(m,(x0,y0+r),(x1,y1-r),255,-1)
for p in((x0+r,y0+r),(x1-r,y0+r),(x0+r,y1-r),(x1-r,y1-r)): cv2.circle(m,p,r,255,-1)
m=cv2.GaussianBlur(m,(0,0),1.2)[44:620,50:1450]; M=cv2.merge([m]*3); W=bg[44:620,50:1450].copy(); keep=cv2.multiply(W,255-M,scale=1/255)
n=0; dec=0; size=0; first=prev=None
while True:
    b=sys.stdin.buffer.read(1400*576*3)
    if len(b)<1400*576*3: break
    f=np.frombuffer(b,np.uint8).reshape(576,1400,3)
    ok,j=cv2.imencode('.jpg',f,[1,82]); size+=len(j); t=time.perf_counter(); cv2.imdecode(j,1); dec+=time.perf_counter()-t
    if n==0: first=f
    if n==1: print('step 0-1',cv2.absdiff(f,first).mean(),file=sys.stderr)
    bg[44:620,50:1450]=cv2.add(keep,cv2.multiply(f,M,scale=1/255)); sys.stdout.buffer.write(bg.tobytes()); n+=1; prev=f
print('step last-0',cv2.absdiff(prev,first).mean(),'frames',n,'jpeg MB',size/1e6,'decode ms',dec/n*1e3,file=sys.stderr)
