"""panel picture for looking at: compose.py FRONT CONSOLE WINDOW OUT"""
import sys,os; from PIL import Image,ImageDraw,ImageFont,ImageFilter,ImageChops
H=os.path.dirname(os.path.abspath(__file__)); f=Image.open(sys.argv[1]).convert('RGB'); c=Image.open(sys.argv[2]).convert('RGB'); y=round(960*.665)+1; f.paste(c.crop((0,y,1500,960)),(0,y))
w=Image.open(sys.argv[3]).convert('RGB').resize((1400,576),Image.LANCZOS)
b=w.filter(ImageFilter.GaussianBlur(22)); b=b.point(lambda v:max(0,int((v-60)*.42))); w=ImageChops.screen(w,b)                 # the glow of a lens
S=4; m=Image.new('L',(1500*S,960*S),0); ImageDraw.Draw(m).rounded_rectangle((54*S,48*S,1446*S,616*S),11*S,fill=255); m=m.resize((1500,960),Image.LANCZOS)
sh=m.filter(ImageFilter.GaussianBlur(9)); lay=Image.new('RGB',(1500,960)); lay.paste(w,(50,44)); lay=ImageChops.multiply(lay,Image.merge('RGB',[sh.point(lambda v:min(255,max(0,int((v-118)*2.1))))]*3)); f.paste(lay,(0,0),m)
K=3; A=(236,190,122); o=Image.new('RGBA',(1500*K,960*K),(0,0,0,0)); d=ImageDraw.Draw(o); F=lambda n:ImageFont.truetype(H+'/fonts/Barlow-SemiBold.ttf',n*K)
t=Image.open(H+'/../../res/swtdr34mz-tag.png').convert('RGBA'); tw=176*K; t=t.resize((tw,round(t.height*tw/t.width)),Image.LANCZOS); yy=691; o.alpha_composite(t,(80*K,yy*K-t.height//2))
for x in(294,331): d.ellipse(((x-12)*K,(yy-12)*K,(x+12)*K,(yy+12)*K),outline=A,width=4)
d.text((294*K,yy*K),'?',fill=A,font=F(17),anchor='mm'); d.rounded_rectangle((325*K,(yy-5)*K,335*K,(yy+5)*K),2*K,fill=A); d.arc((332.5*K,(yy-3.5)*K,339.5*K,(yy+3)*K),-90,90,fill=A,width=5)
d.polygon([(1158*K,yy*K),(1167*K,(yy-6)*K),(1167*K,(yy+6)*K)],fill=A); d.polygon([(1418*K,yy*K),(1409*K,(yy-6)*K),(1409*K,(yy+6)*K)],fill=A); d.text((1265*K,yy*K),'INIT',fill=A,font=F(21),anchor='mm'); d.rounded_rectangle((1346*K,(yy-11)*K,1394*K,(yy+11)*K),4*K,outline=A,width=4); d.text((1370*K,yy*K),'SAVE',fill=A,font=F(14),anchor='mm')
g=o.filter(ImageFilter.GaussianBlur(5*K)); f=f.convert('RGBA'); f.alpha_composite(Image.blend(Image.new('RGBA',g.size,(0,0,0,0)),g,.5).resize((1500,960),Image.LANCZOS)); f.alpha_composite(o.resize((1500,960),Image.LANCZOS)); f.convert('RGB').save(sys.argv[4])
