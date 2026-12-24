"""How a flute is built (from PUSTEKUCHEN). Used by contrabass.py: exec with common already set up."""
silver=mat('silver',(.90,.90,.89),.09,1,.012,10,rvar=.02); satin=mat('satin',(.80,.80,.80),.22,1,.012,12,rvar=.04); gold=mat('gold',(.93,.66,.30),.10,1,.012,12,rvar=.02); rose=mat('rose',(.90,.55,.38),.10,1,.012,12,rvar=.02)
keyS=mat('keyS',(.93,.93,.93),.10,1,rvar=.03,cvar=.03); keyG=mat('keyG',(.95,.70,.34),.11,1,rvar=.03,cvar=.03); steel=mat('steel',(.55,.56,.58),.18,1,rvar=.04)
pad=mat('pad',(.62,.50,.33),.6,0,.1,90,sheen=.2); hole=mat('hole',(.004,.004,.004),.7); cork=mat('cork',(.36,.19,.08),.85,0,.7,70); pearl=mat('pearl',(.86,.85,.82),.18,0,rvar=.05,coat=.8); ivory=mat('ivory',(.80,.72,.56),.25,0,.03,30,coat=.5)
gren=wood('gren',(.0055,.0042,.004),(.021,.013,.010),.24,.55,0,2.2); maple=wood('maple',(.105,.013,.004),(.26,.046,.011),.16,1,0,1.1); cane=wood('cane',(.42,.25,.085),(.68,.46,.19),.45,.1,0,3); thread=mat('thread',(.33,.012,.02),.7,0,.8,130)
sg=lambda v,e:math.copysign(abs(v)**e,v)
KEYS={}      # instrument -> [(x on the screen, x from, x to)] of what moves
rods=[]
def v2y(v,z): return (v-z*CE)/SE
def rod(x0,x1,y,z,r,m,n=20,par=None): return link(lathe([(r,0),(r,abs(x1-x0))],m,n),'rod',None,(min(x0,x1),y,z),(0,math.radians(90),0),par=par)
def tube(prof,y,z,m,n=96,ms=None): return link(lathe([(p[1],p[0])+tuple(p[2:]) for p in prof],m,n,ms),'tube',None,(0,y,z),(0,math.radians(90),0))
def ring(x,y,z,r,w,m,k=.018):      # a turned ring round a tube
    return tube([(x-w/2,r),(x-w/2,r+k*.6),(x-w/2+k*.5,r+k),(x-w*.12,r+k*1.05),(x,r+k*1.5),(x+w*.12,r+k*1.05),(x+w/2-k*.5,r+k),(x+w/2,r+k*.6),(x+w/2,r)],y,z,m,80)
def post(x,y,z,h,r,m):
    link(lathe([(r*1.5,0),(r*1.4,r*.4),(r*.65,r*.9),(r*.55,h-r*1.1),(r*.8,h-r*.95),(r*1.05,h-r*.5),(r*1.12,h),(r*1.0,h+r*.5),(r*.6,h+r*.95),(.001,h+r*1.08)],m,24),'post',None,(x,y,z))
def bar(p,q,w0,w1,h,m,par=None,arch=0):      # an arm: tapered, rounded, a little arched
    p,q=Vector(p),Vector(q); d=q-p; L=d.length; bm=bmesh.new(); R=[]; n=12; ex=d.normalized(); ey=Vector((-ex.y,ex.x,0)).normalized(); ez=ex.cross(ey)
    for k in range(n+1):
        t=k/n; c=p+d*t+ez*arch*math.sin(math.pi*t); w=(w0+(w1-w0)*t)/2; hh=h*(1-.35*t); R.append([bm.verts.new(c+ey*w*a+ez*hh*b) for a,b in ((-1,-.5),(-1,.12),(-.72,.40),(-.3,.52),(.3,.52),(.72,.40),(1,.12),(1,-.5))])
    for a,b in zip(R,R[1:]):
        for i in range(8): bm.faces.new((a[i],a[(i+1)%8],b[(i+1)%8],b[i]))
    bm.faces.new(R[0]); bm.faces.new(R[-1][::-1]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('arm'); bm.to_mesh(me); bm.free()
    for f in me.polygons: f.use_smooth=True
    try: me.set_sharp_from_angle(angle=math.radians(50))
    except Exception: pass
    return link(me,'arm',m,par=par)
def cupmesh(r,m,kind):
    h=r*.30
    if kind=='open': pr=[(r*.94,-h,1),(r*.99,-h*.9,0),(r,-h*.2),(r*.97,h*.12),(r*.90,h*.22),(r*.80,h*.14),(r*.66,h*.02),(r*.46,-h*.04),(r*.44,h*.06),(r*.38,h*.06),(r*.36,-h*.3,2),(.001,-h*.4,2)]
    elif kind=='flat': pr=[(r*.94,-h,1),(r*.99,-h*.9,0),(r,-h*.2),(r*.97,h*.12),(r*.90,h*.22),(r*.80,h*.13),(r*.5,-h*.02),(.001,-h*.08)]
    else: pr=[(r*.94,-h,1),(r*.99,-h*.9,0),(r,-h*.3),(r*.96,h*.05),(r*.84,h*.38),(r*.62,h*.62),(r*.34,h*.76),(.001,h*.82)]
    return lathe(pr,m,72,[m,pad,hole],30)
moving=[]
def tag(i):      # whose part an object is (for the light in the plugin)
    for o in C.sc.objects:
        if 'who' not in o: o['who']=i; o.pass_index=i
def pivot(x,ry,rz,lift,dist):
    e=bpy.data.objects.new('p',None); C.sc.collection.objects.link(e); e.location=(x,ry,rz); moving.append((e,math.atan2(lift,abs(dist))*(1 if dist<0 else -1))); return e
def key(x,r,y,top,ry,rz,m,kind='flat',arm='french',lift=None,rr=.03,tilt=0,ax=None,tone=True,body=silver):
    """one key: cup over its tone hole, an arm to the hinge at (ry,rz); lift = how far it stands open"""
    lift=r*.44 if lift is None else lift; ax=x if ax is None else ax; e=pivot(x,ry,rz,lift,y-ry); h=r*.30; dy,dz=y-ry,top-rz
    if tone: link(lathe([(r*.90,-r*.9),(r*.90,-h*.2),(r*.93,0),(r*.88,h*.05),(r*.80,-h*.05),(.001,-r*.5)],body,64,[body]),'tone',None,(x,y,top-h*.9))
    link(cupmesh(r,m,kind),'cup',None,(0,dy,dz),par=e)
    w=max(.05,r*.42); link(lathe([(rr*1.02,0),(rr*1.5,.004),(rr*1.5,w-.004),(rr*1.02,w)],m,28),'hub',None,(ax-x-w/2,0,0),(0,math.radians(90),0),par=e)
    if arm=='french': bar((ax-x,0,rr*.5),(0,dy-math.copysign(r*.12,dy)*-1,dz+h*.62),r*.42,r*.10,r*.22,m,e,.02)
    elif arm=='y':
        for k in (-1,1): bar((ax-x+k*w*.3,0,rr*.4),(k*r*.45,dy+math.copysign(r*.62,-dy),dz+h*.25),r*.22,r*.14,r*.18,m,e,.015)
    else: bar((ax-x,0,rr*.4),(0,dy+math.copysign(r*.8,-dy),dz+h*.1),r*.40,r*.30,r*.18,m,e,.01)
    return e
def hinge(xs,y,z,r,m,foot,floor=0):
    """the axle in its hinge tubes, posts between"""
    for a,b in zip(xs,xs[1:]):
        rod(a+.02,b-.02,y,z,r*.8,steel); q=a+.05; e=b-.05
        while q<e:
            w=min(e-q,random.uniform(.25,.7)); 
            if e-q-w<.12: w=e-q
            link(lathe([(r*.7,0),(r,.006),(r,w-.012),(r*.7,w-.006)],m,24),'ht',None,(q,y,z),(0,math.radians(90),0)); q+=w
    for x in xs: post(x,y,floor,z-floor,r*1.15,m); 
def note(n,x,a,b): KEYS.setdefault(n,[]).append((x,a,b))
# ---------------------------------------------------------------- the flutes
FL=[('s',-2.05,.60),('t',-1.70,.5),('t',-1.44,.5),('c',-1.10,1),('c',-.68,1),('o',-.24,1.02),('o',.20,1.02),('c',.60,.96),('o',1.02,1.04),('o',1.44,1.04),('o',1.86,1.04),('c',2.94,1.06),('c',3.40,1.06),('c',3.86,1.06)]
def flute(name,v,R,kx,x0,m,mk,lipm=None,head=True,cr=.80,keys=FL,rings=(-3.05,2.42),end=4.55,bend=False,start=-8.6,sep=2.5,headend=4.4,lipx=1.4,ztube=1.2):
    z=ztube; y=v; X=lambda u:x0+u*kx
    a=X(-6.72) if head and not bend else start; b=X(end)
    tube([(a,R*.98),(b-.02,R*.98),(b-.02,R*1.08),(b,R*1.10),(b+.03,R*1.08),(b+.03,R*.9),(b-.3,R*.86,1)],y,z,m,128,[m,hole])
    if head and not bend:
        tube([(a-.10,.001),(a-.10,R*.55),(a-.085,R*.75),(a-.05,R*.9),(a,R*1.02),(a+.06,R*1.06),(a+.10,R*1.02),(a+.11,R*.96)],y,z,mk,96)
    if head:
        if bend:      # the head joint comes back over the tube, as on every bass flute
            hz=z; hy=y+sep; bx=start; e0=headend
            cu=bpy.data.curves.new('U','CURVE'); cu.dimensions='3D'; cu.bevel_depth=R*.96; cu.bevel_resolution=16; sp=cu.splines.new('POLY'); pts=[(bx-.0,y,z)]+[(bx-math.sin(t/64*math.pi)*sep/2,y+(hy-y)*(1-math.cos(t/64*math.pi))/2,z+(hz-z)*(1-math.cos(t/64*math.pi))/2) for t in range(65)]+[(bx+.01,hy,hz)]; sp.points.add(len(pts)-1)
            for p,q in zip(sp.points,pts): p.co=(*q,1)
            sp.use_smooth=True; cu.materials.append(m); o=bpy.data.objects.new('U',cu); C.sc.collection.objects.link(o)
            tube([(bx,R*.96),(e0,R*.96),(e0,R*1.05),(e0+.04,R*1.07),(e0+.08,R*.95),(e0+.12,R*.5),(e0+.125,.001)],hy,hz,m,128); ring(bx,y,z,R*.97,.16,mk,R*.09); ring(bx,hy,hz,R*.97,.16,mk,R*.09); ex=lipx; ey,ez=hy,hz
        else: ex=X(-5.72); ey,ez=y,z
        lp=lathe([(.001,.0)]+[(math.sin(t/14*math.pi/2),1-math.cos(t/14*math.pi/2)) for t in range(1,15)],lipm or mk,96)      # the lip plate, a shield bent round the tube
        bm=bmesh.new(); N=48; M=20; G=[]; L=R*2.0; wy=1.12
        for i in range(M+1):
            r=i/M; G.append([bm.verts.new((ex+L*r*sg(math.cos(t*2*math.pi/N),.72),*(lambda th:(ey+math.sin(th)*rad*-1,ez+math.cos(th)*rad))(r*sg(math.sin(t*2*math.pi/N),.80)*wy) ) if (rad:=R*(1.24-.20*r*r)) else None) for t in range(N)])
        for p,q in zip(G,G[1:]):
            for t in range(N):
                try: bm.faces.new((p[t],p[(t+1)%N],q[(t+1)%N],q[t]))
                except ValueError: pass
        bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-5); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('lip'); bm.to_mesh(me); bm.free(); o=link(me,'lip',lipm or mk,smooth=True); so=o.modifiers.new('s','SOLIDIFY'); so.thickness=R*.10; so.offset=1
        hm=lathe([(R*.46,-.02),(R*.47,.012),(R*.42,.020),(R*.36,.006),(R*.33,-.05),(.001,-.055)],None,64,[lipm or mk]*1+[hole]); 
        for p in hm.polygons:
            if p.center.xy.length<R*.35: p.material_index=1
        o=link(hm,'emb',None,(ex,ey-.02*R,ez+R*1.335)); o.scale=(1.30,1,1)
    for u in rings:
        xx=X(u)
        if -7.4<xx<7.4: ring(xx,y,z,R*1.0,R*1.5 if u==rings[0] else R*.95,mk,R*.12); ring(xx+R*.9,y,z,R,.05,mk,R*.09)
    top=z+R*1.13; ry=y+R*1.02; rz=z+R*1.02; hr=max(.022,R*.125); cup=R*cr
    ks=[(k,X(u),q) for k,u,q in keys if -7.6<X(u)<7.6]; xs=[ks[0][1]-cup*1.35]; last=xs[0]
    for (k,x,q),(k2,x2,q2) in zip(ks,ks[1:]):
        if x2-x>cup*2.7 or (k=='c' and k2=='o') or (k=='o' and k2=='c'): xs.append((x+x2)/2)
    xs.append(min(ks[-1][1]+cup*1.35,X(end)-.12))
    xs=[x for i,x in enumerate(xs) if i==0 or x-xs[i-1]>.2]
    box((xs[0]+xs[-1])/2,ry-R*.10,z+R*.56,xs[-1]-xs[0]+.2,R*.34,R*.10,mk,R*.04,(math.radians(-48),0,0)); hinge(xs,ry,rz,hr,mk,0,z+R*.5)
    for i,(k,x,q) in enumerate(ks):
        if k=='t':      # the trill keys: small cups, long levers to the right
            yy=y+R*.34; e=key(x,cup*.50,yy,top-R*.02,ry,rz,mk,'dome','plain',lift=cup*.20,rr=hr,body=m)
        elif k=='s': key(x,cup*.62,y,top,ry,rz,mk,'dome','french',rr=hr,body=m)
        else:
            e=key(x,cup*q,y,top,ry,rz,mk,'open' if k=='o' and R<.24 else 'flat','french' if k=='o' else 'y' if R>.24 else 'french',rr=hr,body=m)
            if R>.24 and k=='o': link(lathe([(cup*.24,0),(cup*.26,cup*.05),(cup*.22,cup*.08),(.001,cup*.05)],pearl,40),'pe',None,(0,y-ry,top-rz+cup*.10),par=e)
        prev=ks[i-1][1] if i else x-1; nxt=ks[i+1][1] if i+1<len(ks) else x+1; note(name,x,(prev+x)/2 if i else x-.5,(x+nxt)/2 if i+1<len(ks) else x+.6)
    # the little levers in front: G sharp, and the foot's touches with their rollers
    fy=y-R*1.0; fz=z+R*.82
    for u,l in ((.62,.52),(2.98,.46)):
        x=X(u)
        if not -7<x<6.6: continue
        e=pivot(x,fy,fz,.03,.3); q=Vector((l*kx*.75,-R*.24,R*.04)); bar((0,.0,0),q,R*.22,R*.30,R*.16,mk,e,.012); post(x,fy,z+R*.3,fz-z-R*.3,hr,mk)
        o=link(lathe([(.001,-R*.10),(R*.26,-R*.09),(R*.31,-R*.02),(R*.29,R*.07),(R*.20,R*.11),(.001,R*.12)],mk,48),'sp',None,q,(0,0,-.15),par=e); o.scale=(2.1,1,1)
    if R<.40:
        x=X(3.45)
        for k in (0,1): q=R*.13; l=.36*kx+.1; link(lathe([(.001,0),(q*.6,.004),(q,q*.5),(q,l-q*.5),(q*.6,l-.004),(.001,l)],mk,32),'ro',None,(x-.02,y-R*(1.16+.30*k),z+R*(.60-.12*k)),(0,math.radians(90),0))
