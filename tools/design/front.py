"""The front (1 unit = 100 panel units; 15 x 9.6): black piano lacquer, gold, and pearls that light up as far as a knob is turned.
   python3 front.py OUT.png PERCENT SAMPLES"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'fonts','')
CLEAN=os.environ.get('CLEAN')      # for the plugin: no light in the rings, all pointers up
s=C.reset(8); W,H=15.0,9.6; U=lambda x,y:(x/100-W/2,H/2-y/100)
lac=mat('lac',(.0060,.0060,.0072),.17,0,.006,2.2,.015,coat=.8); lac.node_tree.nodes['Principled BSDF'].inputs['Coat Roughness'].default_value=.12
cheek=mat('cheek',(.0050,.0050,.0062),.12,0,.008,2,.04,coat=1); gold=mat('gold',(.93,.61,.25),.17,1,.02,70,.05); edge=turned('edge',(.92,.60,.25),.15,.75); face=mat('face',(.02,.02,.022),.24,.55,coat=1,rvar=.04)
def nacre(m):
    nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; N=nt.nodes.new; tc=N('ShaderNodeTexCoord'); oi=N('ShaderNodeObjectInfo'); mp=N('ShaderNodeMapping'); L(tc.outputs['Object'],mp.inputs[0]); L(oi.outputs['Location'],mp.inputs['Location']); mp.inputs['Scale'].default_value=(1.6,2.3,1)
    n=N('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=1.1; n.inputs['Detail'].default_value=2.2; n.inputs['Distortion'].default_value=2.0; L(mp.outputs[0],n.inputs['Vector']); f=N('ShaderNodeMath'); f.operation='MULTIPLY'; f.inputs[1].default_value=2.3; L(n.outputs['Fac'],f.inputs[0]); g=N('ShaderNodeMath'); g.operation='FRACT'; L(f.outputs[0],g.inputs[0])
    c=N('ShaderNodeValToRGB'); e=c.color_ramp.elements; e[0].color=(.030,.060,.066,1); e[1].color=(.030,.060,.066,1)
    for p,q in ((.22,(.090,.165,.140,1)),(.42,(.045,.040,.090,1)),(.60,(.150,.075,.110,1)),(.80,(.045,.060,.090,1))): e.new(p).color=q
    L(g.outputs[0],c.inputs[0]); L(c.outputs[0],b.inputs['Base Color'])
nacre(face)
gap=mat('gap',(.0015,.0015,.002),.8); inlay=mat('inlay',(.80,.50,.19),.32,1,rvar=.06,emit=(.8,.43,.13),es=.05); ink=mat('ink',(.80,.70,.54),.5,0,rvar=0,emit=(.86,.72,.50),es=.34); glass=mat('glass',(.003,.003,.004),.06,0,rvar=0,coat=1); well=mat('well',(.010,.009,.008),.42,.6,rvar=.05)
def pearl(name,lit):
    m=bpy.data.materials.new(name); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; N=nt.nodes.new
    b.inputs['Base Color'].default_value=(.012,.0105,.0095,1); b.inputs['Roughness'].default_value=.15; b.inputs['Coat Weight'].default_value=1; b.inputs['Coat Roughness'].default_value=.04
    lw=N('ShaderNodeLayerWeight'); lw.inputs[0].default_value=.5; o=N('ShaderNodeObjectInfo'); f=N('ShaderNodeMath'); f.operation='SUBTRACT'; f.inputs[0].default_value=1; L(lw.outputs['Facing'],f.inputs[1]); p=N('ShaderNodeMath'); p.operation='POWER'; p.inputs[1].default_value=1.7; L(f.outputs[0],p.inputs[0])
    a=N('ShaderNodeMapRange'); a.inputs[3].default_value=.85; a.inputs[4].default_value=1.2; L(o.outputs['Random'],a.inputs[0]); q=N('ShaderNodeMath'); q.operation='MULTIPLY_ADD'; q.inputs[1].default_value=1.05 if lit else .012; q.inputs[2].default_value=.16 if lit else .002; L(p.outputs[0],q.inputs[0]); z=N('ShaderNodeMath'); z.operation='MULTIPLY'; L(q.outputs[0],z.inputs[0]); L(a.outputs[0],z.inputs[1]); L(z.outputs[0],b.inputs['Emission Strength'])
    c=N('ShaderNodeValToRGB'); c.color_ramp.elements[0].color=(.80,.075,.002,1); c.color_ramp.elements[1].color=(1,.27,.018,1); L(p.outputs[0],c.inputs[0]); L(c.outputs[0],b.inputs['Emission Color']); return m
point=mat('point',(.95,.70,.36),.3,1,rvar=0,emit=(1,.66,.30),es=.42); ringon=mat('ringon',(.02,.01,.004),.3,rvar=0,emit=(1,.27,.022),es=.85); ringoff=mat('ringoff',(.016,.014,.013),.18,rvar=0,coat=1)
on,off=pearl('on',1),pearl('off',0); _b={}
def bead(x,y,z,r,l):
    k=(l,); 
    if k not in _b:
        bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=4,radius=1); me=bpy.data.meshes.new('b'); bm.to_mesh(me); bm.free(); me.materials.append(on if l else off); _b[k]=me
    f=random.uniform(.94,1.05); link(_b[k],'bead',None,(x+random.gauss(0,.0016),y+random.gauss(0,.0016),z),smooth=True).scale=(r*f,)*3
    if l and random.random()<.34:
        q=bpy.data.lights.new('p','POINT'); q.energy=.055; q.color=(1,.36,.07); q.shadow_soft_size=.05; o=bpy.data.objects.new('p',q); C.sc.collection.objects.link(o); o.location=(x,y,z+.12); o.visible_glossy=False
fonts={}
def text(t,x,y,size,font='Barlow-SemiBold',m=ink,z=.003,sp=1.0,ext=0,bev=0,al='CENTER'):
    f=fonts.setdefault(font,bpy.data.fonts.load(D+font+'.ttf')); c=bpy.data.curves.new('t','FONT'); c.body=t; c.font=f; c.size=size; c.align_x=al; c.align_y='CENTER'; c.space_character=sp; c.extrude=ext; c.bevel_depth=bev
    o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); q=U(x,y); o.location=(*q,z); c.materials.append(m); return o
def rr(x,y,w,h,r,n=12):
    ps=[]
    for cx,cy,a in ((x+w/2-r,y+h/2-r,0),(x-w/2+r,y+h/2-r,90),(x-w/2+r,y-h/2+r,180),(x+w/2-r,y-h/2+r,270)):
        for i in range(n+1): t=math.radians(a+90*i/n); ps.append((cx+r*math.cos(t),cy+r*math.sin(t)))
    return ps
def pr(x,y,w,h,r): return rr(*U(x+w/2,y+h/2),w/100,h/100,r)
def slab(outer,holes,z0,z1,m,r=.03):
    cu=bpy.data.curves.new('s','CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'
    for ps in [outer]+holes:
        sp=cu.splines.new('POLY'); sp.points.add(len(ps)-1); sp.use_cyclic_u=True
        for p,q in zip(sp.points,ps): p.co=(*q,0,1)
    cu.extrude=max(.0001,(z1-z0)/2-r); cu.bevel_depth=r; cu.bevel_resolution=4; cu.offset=-r; o=bpy.data.objects.new('slab',cu); C.sc.collection.objects.link(o); o.location.z=(z0+z1)/2; cu.materials.append(m); return o
def line(xa,xb,y,w=.012): a=U(xa,y); b=U(xb,y); box((a[0]+b[0])/2,a[1],.002,b[0]-a[0],w,.005,inlay,0)
# ---- layout (panel units)
KN=[('PIPE',.62),('SUB',.55),('AIR',.46),('BITE',.38),('GLIDE',.30),('KEYS',.34),('ROOM',.42),('VOLUME',.75)]
KX=lambda i:137.5+175*i; KY=832; KR=.425; RR=.635; NB=29
def knob(x,y,v):
    if CLEAN: v=.5
    q=U(x,y); a0=math.radians(225); sw=math.radians(270)
    link(lathe([(RR+.075,.0),(RR+.072,.018),(RR+.060,.024),(RR+.050,.014),(RR+.046,-.02),(RR-.046,-.02),(RR-.050,.014),(RR-.060,.024),(RR-.072,.018),(RR-.075,0),(RR-.09,-.01)],gold,200),'ch',None,(*q,.002)); link(lathe([(RR+.047,-.001),(RR+.02,.002),(RR-.047,.003),(.01,.0032)],well,120),'w',None,(*q,0))
    for t0,t1,m,z in ((0,1,ringoff,.010),(0,v,ringon,.016))[:1 if CLEAN else 2]:              # a thread of light behind glass, as far as the knob is turned
        cu=bpy.data.curves.new('arc','CURVE'); cu.dimensions='3D'; cu.bevel_depth=.020 if m is ringon else .024; cu.bevel_resolution=8; cu.use_fill_caps=True; sp=cu.splines.new('POLY'); n=max(3,int(120*(t1-t0))); sp.points.add(n)
        for k in range(n+1): a=a0-sw*(t0+(t1-t0)*k/n); sp.points[k].co=(q[0]+RR*math.cos(a),q[1]+RR*math.sin(a),z,1)
        o=bpy.data.objects.new('arc',cu); C.sc.collection.objects.link(o); cu.materials.append(m)
    for k in range(0 if CLEAN else int(9*v)+1):
        a=a0-sw*min(v,k/9); l=bpy.data.lights.new('p','POINT'); l.energy=.10; l.color=(1,.36,.07); l.shadow_soft_size=.05; o=bpy.data.objects.new('p',l); C.sc.collection.objects.link(o); o.location=(q[0]+RR*math.cos(a),q[1]+RR*math.sin(a),.12); o.visible_glossy=False
    a=math.radians(270)                                          # below: the gap of the ring is closed with gold
    e=bpy.data.objects.new('k',None); C.sc.collection.objects.link(e); e.location=(*q,0); k=KR
    fl=lambda t,h:(.012*max(0,math.cos(2*math.pi*t*60))**1.4 if .06<h<.27 else 0)
    link(lathe([(k*1.09,.0),(k*1.09,.03),(k*1.06,.045),(k*1.03,.045)],edge,160),'b',None,par=e)
    link(lathe([(k*1.03,.04),(k*1.04,.06),(k*1.02,.27),(k*.99,.30)],cheek,600,flute=fl),'s',None,par=e)
    link(lathe([(k*1.0,.285),(k*1.012,.300),(k*1.0,.328),(k*.965,.345),(k*.925,.340),(k*.915,.325),(k*.915,.12)],edge,200),'r',None,par=e)
    link(lathe([(k*.918,.322),(k*.90,.330),(k*.6,.321),(k*.3,.316),(.004,.315)],face,200),'f',None,par=e)
    ang=a0-sw*v; px,py=k*.62*math.cos(ang),k*.62*math.sin(ang)
    o=box(k*.60*math.cos(ang),k*.60*math.sin(ang),.330,k*.46,.040,.016,point,.006,(0,0,ang),par=e)      # the pointer: gold let into the mother of pearl
    e.rotation_euler=(0,0,0); return e
for sx in (-1,1): box(sx*(W/2-.15),0,-.1,.38,H+.2,.74,cheek,.12)
slab(pr(32,6,1436,632,.12),[pr(50,44,1400,576,.14)],-.3,.18,lac,.05); slab(pr(40,34,1420,596,.24),[pr(52,46,1396,572,.13)],.10,.28,gold,.045); slab(pr(47,41,1406,582,.18),[pr(53,47,1394,570,.12)],.10,.235,cheek,.02)
slab(pr(32,644,1436,310,.12),[],-.3,.0,lac,.04)
i0=pr(44,656,1412,286,.10); i1=pr(45.4,657.4,1409.2,283.2,.09); slab(i0,[i1],-.001,.004,inlay,.0005)
# the rail: maker, SAG, the name, TAPE, sound
for x,w in ((62,300),(428,190),(882,190),(1138,300)): slab(pr(x,668,w,46,.12),[pr(x+4,672,w-8,38,.09)],-.01,.045,gold,.016); slab(pr(x+4,672,w-8,38,.09),[],-.02,.006,glass,.001)
text('Kaviar',750,690,.66,'Yellowtail-Regular',gold,.012,ext=.020,bev=.009)
def head(t,i,j):
    xa,xb=KX(i)-66,KX(j)+66; m=(xa+xb)/2; w=len(t)*6.6+14; text(t,m,735,.20,sp=1.5)
    if m-w>xa+8: line(xa,m-w,735); line(m+w,xb,735)
for h_ in (('BODY',0,2),('PLAYER',3,5),('SPACE',6,6),('OUT',7,7)): head(*h_)
for i,(t,v) in enumerate(KN): knob(KX(i),KY,v); text(t,KX(i),919,.215,'Barlow-Bold',sp=1.10)
# ---- light: the same warm lamp, top left; one soft long window for the lacquer
world((.09,.095,.105),.25)
area((-7,7.5,8.5),(-1,-1,0),4.5,3,560,(1,.92,.80)); area((8,6,6),(3,-2,0),3,6,60,(.75,.86,1)); area((0,-12,5),(0,-2.5,0),14,2.4,130,(1,.80,.58)); area((-13,-2,3.5),(0,-2,0),3,8,150,(1,.88,.72)); area((-3.6,1.5,15),(-3.0,-2.6,0),7,3.2,48,(1,.93,.84)); area((3,-7,14),(2,-3.4,0),9,3,26,(1,.86,.68))
def only(names,ls):
    c=bpy.data.collections.new('x')
    for o in C.sc.objects:
        if getattr(o.data,'materials',None) and any(m and m.name.split('.')[0] in names for m in o.data.materials): c.objects.link(o)
    for l in ls: l.light_linking.receiver_collection=c
only(('gold','edge','inlay'),(area((0,0,16),(0,0,0),16,12,150,(1,.95,.88)),area((-6,6,11),(0,0,0),6,3,620,(1,.95,.86)),area((7,-5,10),(0,0,0),4,5,260,(1,.80,.58))))
only(('face',),(area((-2.5,2.5,13),(0,-3.5,0),9,2.6,210,(1,.96,.90)),area((0,-3,16),(0,-3.5,0),15,5,60,(.85,.93,1))))
only(('cheek',),(area((-4,1,12),(0,-3,0),10,3,120,(1,.93,.84)),))
only(('on','off'),(area((-3.5,0,12),(0,-3.5,0),5,2,150,(1,.95,.88)),area((4.5,0,12),(3,-3.5,0),5,2,90,(1,.95,.88))))
only(('lac',),(area((-5.5,-1.0,13),(-4.6,-2.5,0),4.5,2.6,7,(1,.93,.84)),area((5.5,-6.8,14),(5,-4.4,0),6,1.5,30,(.80,.88,1))))
s.render.use_border=len(sys.argv)>4; s.render.border_max_y=.335; s.render.border_min_y=0; s.render.border_min_x=0; s.render.border_max_x=1
cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; cam.ortho_scale=W; co=bpy.data.objects.new('c',cam); C.sc.collection.objects.link(co); co.location=(0,0,20); s.camera=co
s.render.resolution_x=1500; s.render.resolution_y=960; s.render.resolution_percentage=int(sys.argv[2]); go(sys.argv[1],int(sys.argv[3]))
