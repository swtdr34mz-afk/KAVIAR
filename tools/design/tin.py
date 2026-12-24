"""The window: an open tin of caviar on crushed ice. The breath runs through the pearls as a wave and lights them from inside.
   python3 tin.py OUT.png PERCENT SAMPLES GLOW(0..1) [PHASE]"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
import numpy as np
out,pct,spp,glow=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]); phase=float(sys.argv[5]) if len(sys.argv)>5 else 0
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'fonts','')
s=C.reset(4); rng=np.random.default_rng(4)
s.cycles.max_bounces=9; s.cycles.transmission_bounces=7; s.cycles.transparent_max_bounces=12; s.cycles.sample_clamp_indirect=4
R=2.35; PR=.052; TOP=.80
def wave(x,y):
    r=np.hypot(x,y); th=np.arctan2(y,x)
    return (np.cos(r*6.4-phase)+.75*np.cos(6*th)*(r/R)**1.5*np.cos(r*3.2))*.72
def surf(x,y):
    r=np.hypot(x,y); return TOP-.10+.24*(1-(r/R)**2)+.075*wave(x,y)*np.clip((R-.15-r)/.4,0,1)
# ---- pearls
def nodes(m): return m.node_tree,m.node_tree.nodes['Principled BSDF'],m.node_tree.links.new
pm=bpy.data.materials.new('pearl'); pm.use_nodes=True; nt,b,L=nodes(pm); N=nt.nodes.new
b.inputs['Roughness'].default_value=.16; b.inputs['Coat Weight'].default_value=1; b.inputs['Coat Roughness'].default_value=.035; b.inputs['Coat IOR'].default_value=1.5; b.inputs['Specular IOR Level'].default_value=.45
oi=N('ShaderNodeObjectInfo'); cr=N('ShaderNodeValToRGB'); e=cr.color_ramp.elements; e[0].color=(.0045,.0042,.0045,1); e[1].color=(.030,.022,.014,1); x=e.new(.6); x.color=(.010,.0085,.0075,1); L(oi.outputs['Random'],cr.inputs[0]); L(cr.outputs[0],b.inputs['Base Color'])
def M(op,a,bb=None,clamp=False):
    n=N('ShaderNodeMath'); n.operation=op; n.use_clamp=clamp
    for i,v in enumerate((a,bb)):
        if v is None: continue
        if isinstance(v,(int,float)): n.inputs[i].default_value=v
        else: L(v,n.inputs[i])
    return n.outputs[0]
sx=N('ShaderNodeSeparateXYZ'); L(oi.outputs['Location'],sx.inputs[0]); X,Y=sx.outputs[0],sx.outputs[1]
rr_=M('SQRT',M('ADD',M('MULTIPLY',X,X),M('MULTIPLY',Y,Y)))
w=M('COSINE',M('SUBTRACT',M('MULTIPLY',rr_,6.4),phase)); th=M('ARCTAN2',Y,X)
w2=M('MULTIPLY',M('MULTIPLY',M('COSINE',M('MULTIPLY',th,6)),M('POWER',M('DIVIDE',rr_,R),1.5)),M('COSINE',M('MULTIPLY',rr_,3.2)))
w=M('MULTIPLY',M('ADD',w,M('MULTIPLY',w2,.75)),.72); w=M('POWER',M('ADD',M('MULTIPLY',w,.46),.5,True),3.4)
fall=M('EXPONENT',M('MULTIPLY',rr_,-.50)); lit=M('MULTIPLY',w,fall); lit=M('MULTIPLY',lit,M('ADD',.42,M('MULTIPLY',M('POWER',oi.outputs['Random'],1.6),1.15)))
lw=N('ShaderNodeLayerWeight'); lw.inputs[0].default_value=.5; face=M('POWER',M('SUBTRACT',1,lw.outputs['Facing'],True),1.7)
em=M('MULTIPLY',M('ADD',M('MULTIPLY',lit,glow*2.6),.006),M('ADD',.10,face))
ec=N('ShaderNodeValToRGB'); q=ec.color_ramp.elements; q[0].color=(.75,.075,.003,1); q[1].color=(1,.33,.045,1); L(M('MULTIPLY',lit,1.0,True),ec.inputs[0]); L(ec.outputs[0],b.inputs['Emission Color']); L(em,b.inputs['Emission Strength'])
def ball(r,m,n=3):
    bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=n,radius=r); me=bpy.data.meshes.new('b'); bm.to_mesh(me); bm.free(); me.materials.append(m)
    for p in me.polygons: p.use_smooth=True
    return me
def scatter(pts,r,name):
    """instances on the points: three sizes, so no two neighbours are quite alike"""
    pts=np.asarray(pts); k=rng.integers(0,4,len(pts))
    for j,f in enumerate((.93,.98,1.02,1.07)):
        me=bpy.data.meshes.new(name); me.from_pydata([tuple(p) for p in pts[k==j]],[],[]); par=link(me,name,None); par.instance_type='VERTS'; par.show_instancer_for_render=False
        c=link(ball(r*f,pm),name+'b',None); c.scale=(1,1,.96); c.parent=par
P=[]
for lay in range(3):
    d=2*PR*.985; ro=0
    for yy in np.arange(-R,R,d*.866):
        ro+=1
        for xx in np.arange(-R,R,d):
            a=xx+(ro%2)*d/2+lay*d*.5+rng.normal(0,.008); c=yy+lay*d*.29+rng.normal(0,.008)
            if math.hypot(a,c)<R-.10-PR: P.append((a,c,float(surf(a,c))-lay*d*.80+rng.normal(0,.011)))
for i in range(150):                                                             # some lie on top
    a=rng.uniform(0,6.283); r=(R-.3)*math.sqrt(rng.random()); P.append((r*math.cos(a),r*math.sin(a),float(surf(r*math.cos(a),r*math.sin(a)))+PR*1.45))
scatter(P,PR,'roe')
# ---- the tin
lac=mat('lac',(.0045,.0045,.0055),.09,0,.006,3,.03,coat=1); gold=mat('gold',(.93,.60,.24),.14,1,.02,90,.05); goldt=mat('goldt',(.95,.62,.25),.24,1,rvar=.02,emit=(.90,.46,.13),es=.16); goldb=turned('goldb',(.90,.57,.22),.17,.8); inside=mat('ins',(.75,.47,.18),.22,1,rvar=.04)
link(lathe([(R*.93,-.42),(R*.985,-.40),(R*1.0,-.36),(R*1.0,.62),(R*1.0,.70)],lac,256),'tin',None)
link(lathe([(R*1.0,.66),(R*1.012,.665),(R*1.018,.69),(R*1.012,.715),(R*1.004,.72),(R*1.004,.80),(R*1.018,.805),(R*1.030,.835),(R*1.026,.875),(R*1.005,.892),(R*.982,.885),(R*.970,.86),(R*.968,.40)],gold,320),'rim',None)
for z in (-.16,.54): link(lathe([(R*1.001,z-.014),(R*1.005,z),(R*1.001,z+.014)],gold,256),'line',None)
F={k:bpy.data.fonts.load(D+k+'.ttf') for k in('Barlow-Bold','Yellowtail-Regular')}
def around(txt,cen,size,z,step):
    for i,ch in enumerate(txt):
        if ch==' ': continue
        a=math.radians(cen)+(i-(len(txt)-1)/2)*step; c=bpy.data.curves.new('t','FONT'); c.body=ch; c.font=F['Barlow-Bold']; c.size=size; c.align_x='CENTER'; c.align_y='CENTER'; c.extrude=.008; c.bevel_depth=.004
        o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); c.materials.append(goldt); o.location=(R*1.004*math.cos(a),R*1.004*math.sin(a),z); o.rotation_euler=(math.pi/2,0,a+math.pi/2)
around('EXTRA DEEP',-90,.34,.19,.118); around('33 HZ',-148,.20,.19,.080); around('PURE AIR',-32,.20,.19,.072)
# ---- the lid leans behind
lid=bpy.data.objects.new('lid',None); C.sc.collection.objects.link(lid); lid.location=(3.95,1.62,.72); lid.rotation_euler=(math.radians(66),0,math.radians(-22)); LR=1.60
link(lathe([(LR,-.25),(LR*1.012,-.24),(LR*1.015,-.02),(LR*1.0,.03),(LR*.965,.045)],gold,256),'lr',None,par=lid)
lac2=mat('lac2',(.004,.004,.005),.22,0,.006,3,.05,coat=.5); lac2.node_tree.nodes['Principled BSDF'].inputs['Coat Roughness'].default_value=.30
link(lathe([(LR*.966,.02),(LR*.955,.05),(LR*.90,.052),(LR*.885,.030),(LR*.80,.028),(LR*.785,.046),(.004,.066)],lac2,256),'ld',None,par=lid)
for r in (.925,.842): link(lathe([(LR*r-.012,.03),(LR*r,.060),(LR*r+.012,.03)],gold,256),'lg',None,par=lid)
def ltext(t,y,size,f,ext=.012):
    c=bpy.data.curves.new('t','FONT'); c.body=t; c.font=F[f]; c.size=size; c.align_x='CENTER'; c.align_y='CENTER'; c.extrude=ext; c.bevel_depth=.006; c.bevel_resolution=3; o=bpy.data.objects.new('lt',c); C.sc.collection.objects.link(o); c.materials.append(goldt); o.parent=lid; o.location=(0,y,.066); return o
ltext('Kaviar',.05,1.08,'Yellowtail-Regular'); 
# ---- the spoon of mother of pearl
mop=bpy.data.materials.new('mop'); mop.use_nodes=True; nt,b,L=nodes(mop); N=nt.nodes.new
tc=N('ShaderNodeTexCoord'); nz=N('ShaderNodeTexNoise'); nz.inputs['Scale'].default_value=1.6; nz.inputs['Detail'].default_value=3; nz.inputs['Distortion'].default_value=2.2; L(tc.outputs['Object'],nz.inputs['Vector']); lw2=N('ShaderNodeLayerWeight'); lw2.inputs[0].default_value=.35
ad=N('ShaderNodeMath'); ad.operation='ADD'; L(nz.outputs['Fac'],ad.inputs[0]); L(lw2.outputs['Facing'],ad.inputs[1]); fr=N('ShaderNodeMath'); fr.operation='FRACT'; mu=N('ShaderNodeMath'); mu.operation='MULTIPLY'; mu.inputs[1].default_value=1.7; L(ad.outputs[0],mu.inputs[0]); L(mu.outputs[0],fr.inputs[0])
rp=N('ShaderNodeValToRGB'); el=rp.color_ramp.elements; el[0].color=(.62,.58,.55,1); el[1].color=(.62,.58,.55,1)
for p_,c_ in ((.25,(.50,.62,.60,1)),(.5,(.70,.55,.58,1)),(.75,(.55,.56,.70,1))): el.new(p_).color=c_
L(fr.outputs[0],rp.inputs[0]); L(rp.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.2; b.inputs['Coat Weight'].default_value=1; b.inputs['Coat Roughness'].default_value=.05; b.inputs['Metallic'].default_value=.25
def spoon(loc,rot):
    n,mm=90,28; V=[]; Fc=[]
    for i in range(n+1):
        u=i/n; x_=u*4.0
        wd=.56*math.sqrt(max(0,1-((x_-.72)/.74)**2)) if x_<1.30 else 0
        hd=.085+.075*max(0,(x_-1.3)/2.7)**1.5; t=min(1,max(0,(x_-1.0)/.5)); wd=max(wd,hd*t*t*(3-2*t)) if x_<3.93 else hd*math.sqrt(max(0,1-((x_-3.93)/.07)**2)); dep=.24*max(0,1-((x_-.72)/.80)**2)
        lift=.20*math.sin(min(1,max(0,(x_-1.1)/2.9))*math.pi*.55)
        for j in range(mm+1): v=j/mm*2-1; V.append((x_,wd*v,lift-dep*(1-v*v)))
    for i in range(n):
        for j in range(mm): a=i*(mm+1)+j; Fc.append((a,a+1,a+mm+2,a+mm+1))
    me=bpy.data.meshes.new('sp'); me.from_pydata(V,[],Fc); o=link(me,'sp',mop,loc,rot,True); so=o.modifiers.new('s','SOLIDIFY'); so.thickness=.05; so.offset=0; be=o.modifiers.new('b','BEVEL'); be.width=.018; be.segments=3; return o
so=spoon((-2.95,-1.15,.62),(math.radians(-6),math.radians(-5),math.radians(166))); C.sc.view_layers[0].update()
Q=[]
for lay in range(3):
    for i in range(44-lay*14):
        a=rng.uniform(0,6.283); r=math.sqrt(rng.random()); u=.72+r*(.50-.13*lay)*math.cos(a); v=r*(.36-.10*lay)*math.sin(a)
        if all((u-q[0])**2+(v-q[1])**2>(1.75*PR)**2 for q in Q if q[3]==lay): Q.append((u,v,-.24*max(0,1-((u-.72)/.8)**2)*(1-(v/.56)**2)+.07+lay*PR*1.5,lay))
scatter([tuple(so.matrix_world@Vector(q[:3])) for q in Q],PR,'sr')
# ---- crushed ice
ice=bpy.data.materials.new('ice'); ice.use_nodes=True; nt,b,L=nodes(ice); N=nt.nodes.new; b.inputs['Base Color'].default_value=(.80,.86,.90,1); b.inputs['Transmission Weight'].default_value=1; b.inputs['IOR'].default_value=1.31; b.inputs['Roughness'].default_value=.05
tc=N('ShaderNodeTexCoord'); n1=N('ShaderNodeTexNoise'); n1.inputs['Scale'].default_value=3.2; n1.inputs['Detail'].default_value=6; L(tc.outputs['Object'],n1.inputs['Vector']); mr=N('ShaderNodeMapRange'); mr.inputs[1].default_value=.45; mr.inputs[2].default_value=.72; mr.inputs[3].default_value=.02; mr.inputs[4].default_value=.42; L(n1.outputs['Fac'],mr.inputs[0]); L(mr.outputs[0],b.inputs['Roughness'])
bp=N('ShaderNodeBump'); bp.inputs['Strength'].default_value=.25; bp.inputs['Distance'].default_value=.04; L(n1.outputs['Fac'],bp.inputs['Height']); L(bp.outputs[0],b.inputs['Normal'])
o_=nt.nodes['Material Output']; mx=N('ShaderNodeMixShader'); tr=N('ShaderNodeBsdfTransparent'); tr.inputs[0].default_value=(.42,.50,.58,1); lp=N('ShaderNodeLightPath'); L(lp.outputs['Is Shadow Ray'],mx.inputs[0]); L(b.outputs[0],mx.inputs[1]); L(tr.outputs[0],mx.inputs[2]); L(mx.outputs[0],o_.inputs[0])
chunks=[]
for k in range(14):
    bm=bmesh.new(); 
    for i in range(15): v=Vector(rng.normal(0,1,3)); v.normalize(); bm.verts.new(v*rng.uniform(.75,1)*Vector((1,rng.uniform(.6,1),rng.uniform(.5,.9))).length/1.5)
    r=bmesh.ops.convex_hull(bm,input=bm.verts[:]); bmesh.ops.delete(bm,geom=[g for g in r['geom_interior'] if isinstance(g,bmesh.types.BMVert)],context='VERTS'); bmesh.ops.bevel(bm,geom=bm.edges[:],offset=.045,segments=2,affect='EDGES',profile=.6)
    me=bpy.data.meshes.new('i'); bm.to_mesh(me); bm.free(); me.materials.append(ice); chunks.append(me)
def on_ice(x_,y_): return -.06+.10*math.sin(x_*1.3+.4)*math.cos(y_*1.1)+.04*max(0,y_)
n=0
for i in range(5200):
    x_=rng.uniform(-8.4,8.4); y_=rng.uniform(-4.4,6.4); r=math.hypot(x_,y_)
    if r<R*1.0: continue
    near=max(0,1-(r-R)/.9); dip=.30*max(0,1-abs(math.atan2(x_,-y_))/1.2)*max(0,1-(r-R)/1.6); sz=float(rng.choice([.13,.19,.26,.36],p=[.36,.34,.21,.09])); z=on_ice(x_,y_)-rng.uniform(0,.34)+.10*near*rng.random()-dip
    if r<R+sz*.85: continue
    if n>2300: break
    n+=1; link(chunks[rng.integers(14)],'ic',None,(x_,y_,z),tuple(rng.uniform(0,6.28,3))).scale=(sz,)*3
bed=mat('bed',(.010,.014,.020),.35,0,.3,6,.1); box(0,1,-.72,60,40,.3,bed,0)
back=mat('back',(.0035,.005,.008),.6); box(0,13,3,60,.2,16,back,0)
# ---- light: one warm lamp, one cold window behind
world((.10,.12,.15),.05)
area((-5.5,-1.5,7.5),(0,0,.6),2.6,2.6,520,(1,.90,.76)); area((0,7.5,5.2),(0,0,.6),9,1.2,330,(.72,.85,1)); area((8.5,1,4),(1,0,.5),1.4,5,120,(.70,.85,1)); area((-9,2,2.6),(-1,0,.3),1.2,5,75,(.65,.82,1)); area((0,-8,3.2),(0,0,.1),7,.8,70,(1,.86,.68))
area((2.2,-9.5,5.6),(1.5,0,.6),7,2.6,120,(1,.88,.70)); area((-1,-9,1.2),(0,-2,.2),9,1.6,60,(1,.80,.55))
if glow: 
    l=bpy.data.lights.new('g','POINT'); l.energy=9*glow; l.color=(1,.42,.10); l.shadow_soft_size=.9; o=bpy.data.objects.new('g',l); C.sc.collection.objects.link(o); o.location=(0,0,1.75); o.visible_glossy=False
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); C.sc.collection.objects.link(co); co.location=(0,-10.6,5.7); tgt=Vector((.05,.10,.50)); co.rotation_euler=(tgt-co.location).to_track_quat('-Z','Y').to_euler(); cam.lens=43; cam.sensor_width=36; cam.dof.use_dof=True; cam.dof.focus_distance=(Vector((0,-.7,.8))-co.location).length; cam.dof.aperture_fstop=1.1; s.camera=co
s.render.resolution_x=1400; s.render.resolution_y=576; s.render.resolution_percentage=pct
print('pearls',len(P),'ice',n); go(out,spp)
