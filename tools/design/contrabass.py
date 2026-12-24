"""The window: one huge contrabass flute over black water. Its deep notes draw rings in the water, its breath glows in the tone holes.
   python3 contrabass.py OUT.png PERCENT SAMPLES GLOW(0..1) [PHASE]"""
import sys,os; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
import common as C; from common import *
out,pct,spp,glow=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]); phase=float(sys.argv[5]) if len(sys.argv)>5 else 0
STAND=os.environ.get('KEYS','note'); WATER=float(os.environ.get('WATER',glow)); MASK=os.environ.get('MASK'); LAYER='KEYS' in os.environ      # the plugin's layers: KEYS=open|closed, WATER=0 (the rings are drawn by the plugin), MASK=1: where water is seen
s=C.reset(4); s.cycles.max_bounces=8; s.cycles.sample_clamp_indirect=5
v2y=None; exec(open(HERE+'/flutelib.py').read())
black=mat('tube',(.60,.61,.63),.15,1,.010,9,rvar=.03); goldk=mat('goldk',(.95,.63,.27),.13,1,rvar=.03,cvar=.03); lip=mat('lipg',(.95,.63,.27),.16,1,.02,60,rvar=.04)
hole.node_tree.nodes['Principled BSDF'].inputs['Emission Color'].default_value=(1,.30,.035,1); hole.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value=1.0*glow
R=.52; Y0=-1.25; SEP=2.55; ZT=1.25
K=[('s',-1.72,.60),('t',-1.42,.5),('c',-1.05,1),('c',-.62,1),('o',-.19,1.02),('o',.24,1.02),('c',.67,1),('o',1.10,1.04),('o',1.53,1.04),('o',1.96,1.04),('c',2.78,1.06),('c',3.24,1.06),('c',3.70,1.06)]
flute('KB',Y0,R,2.12,-2.05,black,goldk,lipm=lip,cr=.80,keys=K,rings=(-9,2.37),end=4.02,bend=True,start=-5.05,sep=SEP,headend=3.9,lipx=1.05,ztube=ZT)
for x in (-3.2,3.05): ring(x,Y0+SEP,ZT,R*.99,.30,goldk,R*.10)
for i,(e,a) in enumerate(moving):                       # some keys stand open: the note that is being played
    if (i in (2,3,8,9,10,11,12) if STAND=='note' else i>1 and STAND=='open'): e.rotation_euler[0]=-a*1.0
if glow:
    gm=mat('airlight',(.02,.01,.005),.5,rvar=0,emit=(1,.24,.018),es=1.25*glow)
    for i,(k,u,q) in enumerate(K):
        if (i in (2,3,8,9,10,11,12) if STAND=='note' else i>1): link(lathe([(R*.80*q*.80,0),(R*.80*q*.78,.012),(.001,.016)],gm,64),'air',None,(-2.05+u*2.12,Y0,ZT+R*1.02))
    link(lathe([(R*.34,0),(R*.33,.004),(.001,.005)],gm,48),'air',None,(1.05,Y0+SEP-.01,ZT+R*1.300)).scale=(1.3,1,1)
    for i,(k,u,q) in enumerate(K):
        x=-2.05+u*2.12; on={7:1,8:1,9:1,10:.8,11:.8,12:.8,2:.6,3:.6}.get(i,.12) if STAND=='note' else (.9 if i>1 else .1)
        l=bpy.data.lights.new('g','POINT'); l.energy=9*glow*on; l.color=(1,.36,.07); l.shadow_soft_size=.10; o=bpy.data.objects.new('g',l); C.sc.collection.objects.link(o); o.location=(x,Y0-.02,ZT+R*1.14); o.visible_glossy=False
    l=bpy.data.lights.new('m','POINT'); l.energy=3*glow; l.color=(1,.40,.09); l.shadow_soft_size=.06; o=bpy.data.objects.new('m',l); C.sc.collection.objects.link(o); o.location=(1.05,Y0+SEP-.02,ZT+R*1.60); o.visible_glossy=False
# ---- black water: real waves, so the gold bends in them
nx,ny=900,560; X0,X1,YA,YB=-13,13,-6.5,11
def water(x,y):
    h=0
    for cx,cy,amp,k,ph in ((.75,Y0+.35,1,3.5,0),):
        r=math.hypot(x-cx,(y-cy)); h+=amp*.050*math.cos(r*k-phase-ph)*math.exp(-.16*r)*min(1,r/.8)
    return h*(1 if LAYER else .25+.75*glow)+.006*math.sin(x*1.7+y*2.3)+.004*math.sin(x*3.9-y*1.3)
V=[]; F=[]
for j in range(ny+1):
    for i in range(nx+1): x=X0+(X1-X0)*i/nx; y=YA+(YB-YA)*j/ny; V.append((x,y,water(x,y)))
for j in range(ny):
    for i in range(nx): a=j*(nx+1)+i; F.append((a,a+1,a+nx+2,a+nx+1))
me=bpy.data.meshes.new('water'); me.from_pydata(V,[],F); wm=mat('water',(.0022,.0030,.0040),.045,0,.02,1.4,rvar=.015); wm.node_tree.nodes['Principled BSDF'].inputs['IOR'].default_value=1.45; 
if WATER:      # the deep note glows in the water: only the crests, most under the open holes, gone before the frame
    ca=me.color_attributes.new('lit','FLOAT_COLOR','POINT'); L_=[]
    for x,y,z in V:
        a=0
        for cx,cy,amp,k,ph in ((.75,Y0+.35,1,3.5,0),):
            q=math.hypot(x-cx,y-cy); th=math.atan2(y-cy,x-cx); c=.5+.5*math.cos(q*k-phase-ph+.16*math.sin(3*th+q*.7)); a+=amp*(c**3.2)*math.exp(-.30*q)*(.72+.28*math.sin(2*th+q*.9+1))*min(1,q/.6)
        L_+= [a,a,a,1]
    ca.data.foreach_set('color',L_); nt=wm.node_tree; b=nt.nodes['Principled BSDF']; at=nt.nodes.new('ShaderNodeAttribute'); at.attribute_name='lit'; mu=nt.nodes.new('ShaderNodeMath'); mu.operation='MULTIPLY'; mu.inputs[1].default_value=.72*WATER; nt.links.new(at.outputs['Fac'],mu.inputs[0]); nt.links.new(mu.outputs[0],b.inputs['Emission Strength'])
    rp=nt.nodes.new('ShaderNodeValToRGB'); rp.color_ramp.elements[0].color=(.42,.030,.001,1); rp.color_ramp.elements[1].color=(1,.22,.018,1); nt.links.new(at.outputs['Fac'],rp.inputs[0]); nt.links.new(rp.outputs[0],b.inputs['Emission Color'])
link(me,'water',wm,smooth=True)
# ---- the lamp: warm, upper left; a cold window behind for the edges
w=bpy.data.worlds.new('w'); C.sc.world=w; w.use_nodes=True; nt=w.node_tree; bg=nt.nodes['Background']; N=nt.nodes.new; L=nt.links.new
tc=N('ShaderNodeTexCoord'); sp=N('ShaderNodeSeparateXYZ'); L(tc.outputs['Generated'],sp.inputs[0]); cr=N('ShaderNodeValToRGB'); e=cr.color_ramp.elements; e[0].position=.0; e[0].color=(.006,.010,.016,1); e[1].position=1; e[1].color=(.004,.006,.010,1)
for p,c in ((.42,(.012,.022,.036,1)),(.60,(.050,.085,.125,1)),(.74,(.115,.165,.215,1)),(.88,(.030,.045,.065,1))): q=e.new(p); q.color=c
L(sp.outputs[2],cr.inputs[0]); L(cr.outputs[0],bg.inputs[0]); bg.inputs[1].default_value=.9
area((-6,-3.0,9),(-1,0,1),4.6,2.2,620,(1,.92,.80)); area((3,-7,8),(1.5,-.5,1),8,1.2,260,(1,.90,.76)); area((0,10,4.6),(0,1,1),13,1.5,520,(.62,.80,1)); area((9.5,2,5),(2,0,1),1.4,5,190,(.70,.85,1)); area((-10,1,3),(-3,0,1),1.2,5,120,(.70,.85,1)); area((0,1,12),(0,0,0),15,5,120,(.80,.88,1))
dry=bpy.data.collections.new('dry')            # the lamps belong to the flute; the water sees the night, the flute and its glow
for o in C.sc.objects:
    if o.type in('MESH','CURVE') and o.name!='water': dry.objects.link(o)
for o in C.sc.objects:
    if o.type=='LIGHT' and o.data.type=='AREA': o.light_linking.receiver_collection=dry
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); C.sc.collection.objects.link(co); co.location=(.40,-11.6,11.0); tgt=Vector((.10,-.22,.60)); co.rotation_euler=(tgt-co.location).to_track_quat('-Z','Y').to_euler(); cam.lens=35.5; cam.dof.use_dof=True; cam.dof.focus_distance=(Vector((0,Y0,ZT+.5))-co.location).length; cam.dof.aperture_fstop=1.6; s.camera=co
if MASK:
    white=mat('white',(0,0,0),1,rvar=0,emit=(1,1,1),es=1); blk_=mat('blk_',(0,0,0),1,rvar=0)
    for o in list(C.sc.objects):
        if o.type=='LIGHT': bpy.data.objects.remove(o)
        elif o.type in('MESH','CURVE'):
            for k in range(len(o.data.materials)): o.data.materials[k]=white if o.name=='water' else blk_
    C.sc.world.node_tree.nodes['Background'].inputs[1].default_value=0; s.view_settings.view_transform='Standard'; s.view_settings.look='None'
    C.sc.view_layers[0].update(); s.render.resolution_x=1400; s.render.resolution_y=576; s.render.resolution_percentage=100
    from mathutils import Matrix
    f=cam.lens/cam.sensor_width*1400; M=co.matrix_world.to_3x3(); K_=Matrix(((1/f,0,-700/f),(0,-1/f,288/f),(0,0,-1))); A=M@K_; h=co.location.z     # window pixel -> ray; on the water: x = cx - rx*h/rz
    print('WATERMAP',[round(v,9) for row in A for v in row],[round(v,6) for v in co.location])
s.render.resolution_x=1400; s.render.resolution_y=576; s.render.resolution_percentage=pct; go(out,spp)
