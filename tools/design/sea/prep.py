import cv2,numpy as np,os
for n in('closed','open','lit'): cv2.cvtColor(cv2.resize(cv2.imread(f'/tmp/lay/{n}.png'),(1400,576),interpolation=cv2.INTER_AREA),cv2.COLOR_BGR2RGB).tofile(n+'.rgb')
m=cv2.imread('/tmp/lay/mask.png',0).astype(np.float32)
if os.path.exists('mask_open.png'): m=np.minimum(m,cv2.imread('mask_open.png',0).astype(np.float32))
m=np.clip((m-75)/(250-75),0,1); (m*255).astype(np.uint8).tofile('mask.gray')
s=1-m; s=np.roll(s,55,0); s[:55]=0; s=np.maximum(s,.8*(1-m)); s=cv2.GaussianBlur(s,(0,0),26); (np.clip(s*1.1,0,1)*255).astype(np.uint8).tofile('shade.gray')
