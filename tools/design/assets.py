"""The plugin's pictures out of the renders: assets.py DIR (closed.png open.png lit.png front.png) -> res/gui"""
import sys,os; from PIL import Image,ImageDraw,ImageFilter,ImageChops
D=sys.argv[1]+'/'; H=os.path.dirname(os.path.abspath(__file__)); G=H+'/../../res/gui/'
f=Image.open(D+'front.png').convert('RGB'); k=f.width/1500; f.save(G+'panel.jpg',quality=94,subsampling=0)
for n in('closed','open','lit'):
    w=Image.open(D+n+'.png').convert('RGB'); K=w.width/1400
    if n=='lit':      # the glow of a lens
        b=w.filter(ImageFilter.GaussianBlur(22*K)); b=b.point(lambda v:max(0,int((v-60)*.42))); w=ImageChops.screen(w,b)
    m=Image.new('L',w.size,0); ImageDraw.Draw(m).rounded_rectangle((4*K,4*K,1396*K,572*K),11*K,fill=255); m=m.filter(ImageFilter.GaussianBlur(.6*K)); sh=m.filter(ImageFilter.GaussianBlur(9*K)).point(lambda v:min(255,max(0,int((v-118)*2.1))))
    w=ImageChops.multiply(w,Image.merge('RGB',[sh]*3)); back=f.crop((round(50*k),round(44*k),round(1450*k),round(620*k))).resize(w.size,Image.LANCZOS); back.paste(w,(0,0),m); back.save(G+n+'.jpg',quality=93,subsampling=0)
