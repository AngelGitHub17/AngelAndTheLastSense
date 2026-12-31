#!/usr/bin/env python3
"""Personnages et décors nouveaux d'« Angel and the Last Sense » (jeu et univers : DidiKaria). Tout est créé de zéro.
Produit gfx/atlas.png, romfs/m_*.bin et source/genere.h. La maison et les autres personnages viennent de maison.py."""
from maison import *
# ---------------------------------------------------------------- visages
def v_angelf(inquiet=False):                                                   # œil droit orange, œil gauche électronique (à droite sur l'image), lunettes
    im=Image.new("RGBA",(32,32),PEAU); d=ImageDraw.Draw(im); d.rectangle((0,0,31,4),fill=(196,30,48,255)); CI=(40,14,26,255); BL=(255,251,250,255)
    for x0,s in((4,1),(19,-1)):
        X=lambda i:x0+i if s>0 else x0+8-i
        R=lambda i0,y0,i1,y1,c:d.rectangle((min(X(i0),X(i1)),y0,max(X(i0),X(i1)),y1),fill=c)
        R(1,12,7,20,BL); R(0,13,8,19,BL); R(1,11,7,11,CI); d.point((X(0),12),fill=CI); d.point((X(-1),11),fill=CI); d.point((X(0),13),fill=CI)
        if inquiet: R(3,14,6,18,(238,132,30,255)); R(4,15,5,17,(70,24,8,255))
        else: R(2,12,7,20,(214,104,20,255)); R(3,17,6,19,(255,178,70,255)); R(4,13,6,17,(70,24,8,255))
        d.point((X(3) if s>0 else X(5),13),fill=BL); d.point((X(4),13),fill=BL)
        d.rectangle((x0-1,10,x0+9,22),outline=(62,54,72,255))
        h=(9,8,7,7,6,6) if inquiet else (8,7,7,7,7,8)
        for i,y in enumerate(h): d.point((X(1+i),y),fill=(150,28,46,255))
    for q in((21,14),(26,14),(21,19),(26,19)): d.point(q,fill=(255,230,170,255))   # fin anneau de l'œil électronique
    d.rectangle((23,16,24,16),fill=(236,252,255,255)); d.line((14,15,17,15),fill=(62,54,72,255)); d.point((16,22),fill=(226,170,152,255))
    for x in(3,26): d.rectangle((x,23,x+2,24),fill=(252,190,180,255))
    if inquiet: d.line((14,26,18,26),fill=(160,66,74,255))
    else: d.line((14,26,18,26),fill=(170,60,70,255)); d.point((13,25),fill=(170,60,70,255)); d.point((19,25),fill=(170,60,70,255))
    return im
PC5=(226,222,230,255)
def v_cinq(ferme=False):                                                       # la Cinquième : pâle, grands yeux gris, presque pas de bouche
    im=Image.new("RGBA",(32,32),PC5); d=ImageDraw.Draw(im); d.rectangle((0,0,31,4),fill=(206,204,214,255))
    for x0 in(4,19):
        if ferme: d.line((x0,17,x0+8,17),fill=(96,92,112,255)); d.point((x0,16),fill=(96,92,112,255)); d.point((x0+8,16),fill=(96,92,112,255)); continue
        d.rectangle((x0,12,x0+8,20),fill=(250,250,253,255)); d.rectangle((x0+2,12,x0+6,20),fill=(120,124,146,255)); d.rectangle((x0+3,14,x0+5,18),fill=(34,34,48,255)); d.point((x0+3,13),fill=(255,255,255,255)); d.line((x0,11,x0+8,11),fill=(70,66,84,255)); d.line((x0+1,21,x0+7,21),fill=(196,190,206,255))
        d.line((x0+1,8,x0+7,8),fill=(176,172,186,255))
    d.line((15,26,17,26),fill=(160,136,150,255)); return im
va=v_angelf(); case("v_angelf",va); case("vs_angelf",v_angelf(True))
q_=va.copy(); d_=ImageDraw.Draw(q_)
for x0 in(4,19): d_.rectangle((x0,11,x0+8,21),fill=PEAU); d_.line((x0+1,17,x0+7,17),fill=(40,14,26,255)); d_.point((x0,16),fill=(40,14,26,255)); d_.point((x0+8,16),fill=(40,14,26,255))
d_.point((12,14),fill=PEAU); case("vf_angelf",q_); case("v_cinq",v_cinq()); case("vf_cinq",v_cinq(True))
im,d=T32(52,140,6); [d.line((4+(k*5)%3,6+k*5,26-(k*7)%9,6+k*5),fill=(196,200,206,255)) for k in range(5)]; [d.point((x,y),fill=(52,54,60,255)) for x in range(5,28,4) for y in range(6,28,5)]; d.rectangle((0,0,31,31),outline=(120,84,56,255)); case("ardoise",im)
im,d=T32(236,141,7)
for a_ in((3,0,7,9),(7,9,5,17),(7,9,13,13),(24,31,21,22),(21,22,26,15),(21,22,14,24)): d.line(a_,fill=(120,122,130,255))
case("platre",im)
print("cases d'atlas",len(T)); assert len(T)<=64
atlas.save(R+"/gfx/atlas.png")
# ---------------------------------------------------------------- Angel, forme féminine : 1,64 m, long manteau sombre sur une tenue de maison (PROPOSITION)
RO,RO2,VIO=(.78,.13,.20),(.62,.08,.16),(.56,.25,.76); MANT,MANT2=(.20,.075,.13),(.135,.05,.09); BLC=(.92,.90,.93)
def tete_f(face):                                                              # reprise d'« Angel, Echoes of Oblivion »
    h=loft([(0,.115,.105,0,.0),(.06,.165,.15,0,.01),(.24,.19,.175,0,0),(.40,.185,.17,0,0)],.5,"blanc",SK,face=face); r=random.Random(9)
    loft([(-.06,.055,.055,0,-.01),(.03,.055,.055,0,-.01)],.5,"blanc",SK,m=h,bas=False,haut=False)
    loft([(.08,.186,.10,0,-.09),(.17,.208,.135,0,-.062),(.27,.216,.165,0,-.036),(.36,.218,.20,0,-.012),(.44,.18,.17,0,-.01),(.49,.09,.09,0,-.01)],.55,"cheveux",RO,m=h)
    loft([(-.74,.11,.030,0,-.205),(-.55,.185,.045,0,-.205),(-.28,.215,.055,0,-.188),(-.02,.215,.06,0,-.155),(.20,.210,.09,0,-.10)],.5,"cheveux",RO,m=h)
    for i in range(8): x=-.17+i*.049; pointe(h,(x,-.62+.02*(i%2),-.21),(x*.15,-.19-.06*((i*3)%4)/3,-.012),.045,VIO if i>=6 else RO2 if i%3==1 else RO)
    for i in range(6): x=-.15+i*.06; pointe(h,(x,.42,.155),(r.uniform(-.03,.03),-.125-(i%2)*.035,.04),.043,VIO if i==5 else RO)
    for s in(-1,1):
        c=VIO if s>0 else RO; loft([(-.42,.020,.040,s*.188,.075),(-.14,.030,.060,s*.206,.06),(.32,.036,.078,s*.196,.05)],.4,"cheveux",c,m=h); pointe(h,(s*.188,-.41,.075),(0,-.15,0),.034,c)
    for i in range(7): a=r.uniform(-2.6,2.6)+math.pi; pointe(h,(.15*math.sin(a),.43,.14*math.cos(a)),(.03*math.sin(a),.035,.03*math.cos(a)-.03),.045,RO)
    return h
t=loft([(-.08,.168,.120,0,-.004),(.12,.142,.104,0,-.004),(.31,.178,.134,0,.004),(.41,.188,.130,0,0),(.52,.172,.104,0,0),(.58,.078,.07,0,0)],.5,"tissu",MANT)
boite(-.062,-.06,.08,.062,.50,.150,"tissu",BLC,t); boite(-.064,.075,.08,.064,.125,.157,"blanc",(.55,.25,.73),t)
for s in(-1,1):
    boite(min(s*.062,s*.082),-.07,.08,max(s*.062,s*.086),.50,.162,"tissu",MANT2,t)
    t.quad((s*.03,.49,-.10),(s*.155,.49,.05),(s*.18,.64,.035),(s*.045,.67,-.13),"tissu",MANT2); t.quad((s*.155,.49,.05),(s*.03,.49,-.10),(s*.045,.67,-.13),(s*.18,.64,.035),"tissu",(.30,.12,.19))
perso("f_",SK,t,MANT,SK,(.60,.48,.76),(.84,.80,.86),MANT2,tete_f("v_angelf"),.84,.016)
f2=lambda f_:M().add(tete_f(f_),mat(s=1.24)).contour(.016)
MOD["f_tete"]=f2("v_angelf"); MOD["f_tetef"]=f2("vf_angelf"); MOD["f_tetes"]=f2("vs_angelf")
c=M(); loft([(-.72,.225,.022,0,-.115),(-.40,.215,.036,0,-.075),(0,.162,.05,0,-.02)],.2,"tissu",MANT,m=c); boite(-.008,-.70,-.145,.008,-.30,-.09,"blanc",MANT2,c); MOD["f_pan"]=c.contour(.013)
c=M(); loft([(-.66,.066,.090,.03,0),(0,.046,.090,0,0)],.2,"tissu",MANT,m=c); MOD["f_cote"]=c.contour(.013)
# ---------------------------------------------------------------- la Cinquième : une silhouette pâle dans un vieux pull de Blue (PROPOSITION)
PP,CB,CB2=(.885,.87,.905),(.82,.81,.86),(.70,.69,.76); PB,PB2=(.15,.18,.36),(.105,.125,.27)
def tete_c(face):
    h=loft([(0,.105,.100,0,.0),(.06,.158,.145,0,.01),(.24,.184,.170,0,0),(.40,.180,.165,0,0)],.5,"blanc",PP,face=face); r=random.Random(5)
    loft([(-.06,.048,.048,0,-.01),(.03,.048,.048,0,-.01)],.5,"blanc",PP,m=h,bas=False,haut=False)
    loft([(-.24,.150,.035,0,-.135),(-.05,.200,.07,0,-.120),(.10,.205,.11,0,-.09),(.27,.212,.165,0,-.036),(.36,.214,.198,0,-.012),(.44,.178,.168,0,-.01),(.485,.09,.09,0,-.01)],.55,"cheveux",CB,m=h)
    for i in range(7): x=-.15+i*.05; pointe(h,(x,-.20,-.14),(x*.1,-.12-.03*(i%2),0),.040,CB2 if i%2 else CB)
    for i in range(6): x=-.15+i*.06; pointe(h,(x,.42,.150),(.004*(i-3),-.155-(i%2)*.03,.036),.042,CB2 if i in(1,4) else CB)
    for s in(-1,1): loft([(-.26,.018,.035,s*.180,.05),(-.05,.028,.055,s*.200,.05),(.32,.034,.074,s*.193,.05)],.4,"cheveux",CB,m=h); pointe(h,(s*.180,-.25,.05),(0,-.11,0),.032,CB2)
    return h
t=loft([(-.20,.215,.158,0,0),(.0,.205,.150,0,0),(.20,.188,.132,0,0),(.38,.190,.128,0,0),(.52,.165,.10,0,0),(.58,.078,.07,0,0)],.5,"tissu",PB)
loft([(-.215,.208,.150,0,0),(-.15,.218,.160,0,0)],.5,"tissu",PB2,m=t); loft([(.52,.120,.095,0,0),(.585,.105,.088,0,0)],.5,"tissu",PB2,m=t,haut=False)
perso("c_",PP,t,PB,PP,(.27,.27,.33),PP,PB2,tete_c("v_cinq"),.84,.016)
f2=lambda f_:M().add(tete_c(f_),mat(s=1.20)).contour(.016)
MOD["c_tete"]=f2("v_cinq"); MOD["c_tetef"]=f2("vf_cinq"); MOD["c_tetes"]=MOD["c_tete"]
a=loft([(-.345,.070,.074,0,0,PB2),(-.29,.072,.076,0,0,PB),(.02,.058,.062,0,0)],.5,"tissu",PB); loft([(-.385,.024,.034,0,.01),(-.33,.038,.044,0,.01)],.5,"blanc",PP,m=a); MOD["c_avant"]=a.contour(.016)
c=M(); loft([(-.18,.214,.156,0,0),(0,.200,.146,0,0)],.5,"tissu",PB,bas=False,m=c); MOD["c_pan"]=c.contour(.013)
# ---------------------------------------------------------------- l'Incomplet : une statue jamais terminée, sans visage
PL,PL2=(.56,.585,.62),(.46,.48,.52)
def lisse(an,col=PL): return loft(an,.60,"platre",col)
t=lisse([(-.08,.150,.110,0,0),(.06,.128,.098,0,0),(.24,.150,.112,0,0),(.42,.196,.120,0,0),(.52,.176,.10,0,0),(.60,.060,.060,0,0)])
h=lisse([(-.08,.050,.050,0,0),(.02,.058,.060,0,.004),(.07,.110,.115,0,.012),(.17,.148,.150,0,.008),(.30,.158,.168,0,0),(.42,.128,.140,0,-.006),(.48,.060,.068,0,-.006)])
MOD["i_torse"]=t.contour(.014); MOD["i_tete"]=h.contour(.014); MOD["i_tetef"]=MOD["i_tetes"]=MOD["i_tete"]
o=M().add(MOD["i_tete"])                                                      # après le vol : les oreilles de Niko, sur sa tête lisse
for s_ in(-1,1):
    e=loft([(-.055,.010,.020,0,.010),(-.030,.017,.034,0,.006),(.012,.021,.046,0,-.004),(.045,.018,.040,0,-.010),(.066,.008,.018,0,-.012)],.5,"blanc",(.93,.70,.60)); boite(.012 if s_>0 else -.024,-.024,-.022,.024 if s_>0 else -.012,.036,.020,"blanc",(.60,.34,.30),e); o.add(e.contour(.007),mat(s_*.158,.225,.0,s_*.42,1.12))
MOD["i_tetef"]=o
def yeux_(base,c):                                                             # des yeux volés : trop grands, et qui ne regardent pas ensemble
    o=M().add(base)
    for s_,y,dx,dy in((-1,.262,.010,.006),(1,.238,-.013,-.009)):
        q=M(); boite(-.040,-.026,-.02,.040,.026,.010,"blanc",(.30,.24,.25),q); boite(-.034,-.021,-.01,.034,.021,.016,"blanc",(1,1,1),q); boite(-.015+dx,-.017+dy,0,.015+dx,.015+dy,.020,"blanc",c,q); boite(-.006+dx,-.007+dy,0,.006+dx,.006+dy,.023,"blanc",(.03,.03,.05),q); o.add(q,mat(s_*.060,y,.142,s_*.16))
    return o
MOD["i_tetes"]=yeux_(MOD["i_tetef"],(.36,.66,.92)); MOD["i_tetey"]=yeux_(MOD["i_tete"],(.44,.36,.26))
MOD["i_bras"]=lisse([(-.31,.044,.048,0,0),(-.10,.056,.060,0,0),(.0,.072,.076,0,0),(.05,.045,.05,0,0)]).contour(.012)
MOD["i_avant"]=lisse([(-.62,.010,.026,0,.02),(-.52,.030,.050,0,.012),(-.44,.034,.044,0,.004),(-.40,.026,.030,0,0),(-.10,.044,.048,0,0),(.03,.040,.044,0,0)]).contour(.012)      # trop long, une main sans doigts
MOD["i_cuisse"]=lisse([(-.46,.060,.066,0,0),(-.14,.082,.092,0,0),(.05,.080,.09,0,0)]).contour(.012)
MOD["i_tibia"]=lisse([(-.47,.052,.120,0,.05),(-.43,.050,.095,0,.03),(-.38,.040,.046,0,0),(-.14,.062,.070,0,-.006),(.03,.056,.062,0,0)]).contour(.012)
MOD["i_pan"]=lisse([(-.10,.135,.10,0,0),(.0,.148,.108,0,0)],PL2)
# ---------------------------------------------------------------- petits objets
q=M(); cone(8,.10,0,.05,"metal",(.62,.48,.26),r1=.12,m=q); cone(8,.028,.05,.075,"blanc",(.90,.86,.76),r1=.022,m=q); q.contour(.007); MOD["veilleuse"]=q
q=M(); cone(4,.022,.075,.17,"blanc",(1,.86,.52),m=q); MOD["flamme"]=q
q=M(); boite(-.018,-.44,-.018,.018,0,.018,"metal",(.50,.40,.28),q); loft([(-.60,.030,.030,0,0),(-.54,.068,.068,0,0),(-.46,.060,.060,0,0),(-.42,.024,.024,0,0)],.5,"metal",(.62,.50,.32),m=q); MOD["marteau"]=q.contour(.010)      # le battant de cloche
CL,CLS=(.52,.44,.27),(.34,.29,.19)
q=M(); loft([(-.98,.42,.42,0,0),(-.88,.37,.37,0,0),(-.60,.28,.28,0,0),(-.28,.23,.23,0,0),(-.14,.15,.15,0,0),(-.10,.05,.05,0,0)],.58,"metal",CL,m=q,bas=False); boite(-.05,-.12,-.05,.05,.02,.05,"metal",CLS,q)
q.contour(.014); cone(8,.38,-.97,-.30,"blanc",(.05,.045,.04),r1=.18,m=q,base=False); MOD["gcloche"]=q
BA=(.24,.20,.18)
q=M()
for z in(-1.05,1.05): boite(-.11,0,z-.11,.11,3.05,z+.11,"ecorce",BA,q,1); boite(-.20,0,z-.20,.20,.14,z+.20,"pierre",(.42,.43,.47),q)
boite(-.10,2.86,-1.35,.10,3.06,1.35,"ecorce",BA,q,1)
for s in(-1,1): q.quad((-.03,2.45,s*1.0),(-.03,2.86,s*.62),(-.03,2.90,s*.72),(-.03,2.35,s*1.0),"ecorce",BA); q.quad((-.03,2.35,s*1.0),(-.03,2.90,s*.72),(-.03,2.86,s*.62),(-.03,2.45,s*1.0),"ecorce",BA)
MOD["portique"]=q.contour(.014)
q=M(); boite(-.64,0,-.10,-.50,2.36,.10,"bois",(.36,.21,.13),q); boite(.50,0,-.10,.64,2.36,.10,"bois",(.36,.21,.13),q); boite(-.64,2.22,-.10,.64,2.36,.10,"bois",(.36,.21,.13),q); boite(-.70,-.02,-.30,.70,.02,.30,"pierre",(.46,.47,.53),q)
boite(-.50,.02,-.03,.50,2.22,.03,"boiserie",(.36,.17,.12),q)
for y0,y1 in((.15,.98),(1.12,2.06)):
    for z in(-.045,.03): boite(-.36,y0,z,.36,y1,z+.015,"bois",(.42,.21,.14),q)
for z in(-.10,.03): boite(.36,1.0,z,.43,1.14,z+.07,"metal",(.82,.64,.30),q)
MOD["porte_seule"]=q.contour(.012)
q=M(); q.quad((5.97,.32,5.68),(5.97,.32,3.32),(5.97,3.72,3.32),(5.97,3.72,5.68),"tissu",(.42,.42,.47))
for i in range(5): z=3.45+i*.5; q.quad((5.93,.30,z+.14),(5.93,.30,z),(5.95,3.70,z+.03),(5.95,3.70,z+.09),"tissu",(.33,.33,.39))
MOD["drap"]=q                                                                  # le grand miroir est resté couvert depuis Stolen Voices
# ---------------------------------------------------------------- la forêt aux cloches : chemins (x0,z0,x1,z1,rayon,groupe) ; groupe 1 : ouvert par la cloche
CHEMINS=[(0,3,0,3,3.2,0),(0,3,0,14,1.75,0),(0,14,0,14,3.4,0),(0,14,8,20,1.75,0),(8,20,10,28,1.75,0),(10,28,8,32,1.85,0),(8,32,8,32,4.3,0),(8,32,-2,38,1.75,0),(-2,38,-10,34,1.75,0),(-10,34,-12,27,1.85,0),(-12,27,-12,27,5.5,0),(-12,27,-7,18,1.75,0),(-7,18,0,14,1.75,0),
 (8,32,14,40,1.75,1),(14,40,14,40,3.0,1),(14,40,12,48.6,1.75,1)]
def ecart(x,z,g=2):                                                            # distance au bord du chemin le plus proche (< 0 : dessus)
    b=1e9
    for x0,z0,x1,z1,r,k in CHEMINS:
        if k>=g: continue
        L=(x1-x0)**2+(z1-z0)**2; u=max(0,min(1,((x-x0)*(x1-x0)+(z-z0)*(z1-z0))/L)) if L else 0; b=min(b,math.hypot(x-x0-u*(x1-x0),z-z0-u*(z1-z0))-r)
    return b
rf=random.Random(77); CA=10; blocs={}
def bloc(x,z): return blocs.setdefault((math.floor(x/CA),math.floor(z/CA)),M())
TE,TE2,HE,HE2=(.40,.33,.30),(.33,.28,.27),(.20,.27,.21),(.15,.21,.18)
for i in range(-26,26):
    for j in range(-8,60):
        e=ecart(i+.5,j+.5)
        if e>7: continue
        m=bloc(i+.5,j+.5)
        if e>1.6: m.quad((i,0,j+1),(i+1,0,j+1),(i+1,0,j),(i,0,j),"herbe",coul(HE2,rf.uniform(.85,1.05))); continue
        for a in(0,.5):
            for b in(0,.5):
                v=ecart(i+a+.25,j+b+.25)+rf.uniform(-.16,.16); tx,c=("gravier",TE if v<-.7 else TE2) if v<-.25 else("herbe",HE if v<.4 else HE2)
                m.quad((i+a,0,j+b+.5),(i+a+.5,0,j+b+.5),(i+a+.5,0,j+b),(i+a,0,j+b),tx,coul(c,rf.uniform(.92,1.06)),(a,.5-b,a+.5,1-b))
def clochette(m,x,y,z,l,s=1.):
    cone(3,.010,y-l,y,"blanc",(.30,.25,.20),x,z,r1=.010,m=m,base=False); y-=l; c=rf.choice(((.50,.42,.25),(.44,.38,.26),(.40,.40,.36)))
    p=[(.125*s,-.26*s),(.088*s,-.16*s),(.066*s,-.03*s)]
    for (r0,y0),(r1,y1) in zip(p,p[1:]): cone(5,r0,y+y0,y+y1,"metal",c,x,z,r1=r1,m=m,base=False)
    cone(5,.066*s,y-.03*s,y+.01*s,"metal",c,x,z,m=m,base=False)
    cone(5,.118*s,y-.258*s,y-.06*s,"blanc",(.03,.03,.03),x,z,m=m)                                                          # le dessous, noir et vide
def branche(m,p,dv,w,w2,col):
    p,dv=np.array(p,float),np.array(dv,float); e=p+dv; u=np.cross(dv,(0,0,1.) if abs(dv[2])<.8*np.linalg.norm(dv) else (1.,0,0)); u/=np.linalg.norm(u)+1e-6; v=np.cross(u,dv); v/=np.linalg.norm(v)+1e-6
    A=[p+u*w,p+v*w,p-u*w,p-v*w]; B=[e+u*w2,e+v*w2,e-u*w2,e-v*w2]
    for i in range(4):
        j=(i+1)%4; n=np.cross(A[j]-A[i],B[i]-A[i]); m.quad(*((A[i],A[j],B[j],B[i]) if np.dot(n,(A[i]+A[j])/2-p)>0 else (A[j],A[i],B[i],B[j])),"ecorce",col)
    return e
def grand_arbre(m,x,z,pres,cible=None):
    k=rf.uniform(.8,1.15); col=coul((.30,.27,.29),k); r0=rf.uniform(.17,.30) if pres else rf.uniform(.14,.26); H=rf.uniform(7.5,9); px,pz=rf.uniform(-.35,.35),rf.uniform(-.35,.35); a0=rf.random()*6; n=6 if pres else 4
    niv=[(-.1,r0*1.7,0),(.35,r0*1.05,.04),(2.4,r0*.85,.35),(H,r0*.45,1.)] if pres else [(-.1,r0*1.2,0),(H,r0*.5,1.)]
    P=[[(x+px*q+r*math.sin(a0+2*math.pi*i/n),y,z+pz*q+r*math.cos(a0+2*math.pi*i/n)) for i in range(n)] for y,r,q in niv]
    for i in range(len(P)-1):
        for j in range(n): m.quad(P[i][j],P[i][(j+1)%n],P[i+1][(j+1)%n],P[i+1][j],"ecorce",col,(0,0,1,1))
    if not pres: return
    for b in range(rf.choice((1,2,2,3))):
        y=rf.uniform(2.5,4.4); a=(math.atan2(cible[0]-x,cible[1]-z)+rf.uniform(-.9,.9)) if cible and b==0 else rf.random()*6.28; l=rf.uniform(1.0,2.0); f=.2+.3*y/6
        e=branche(m,(x+px*f,y,z+pz*f),(math.sin(a)*l,rf.uniform(-.05,.7),math.cos(a)*l),r0*.38,r0*.16,col); branche(m,e,(math.sin(a+.7)*l*.5,rf.uniform(-.1,.4),math.cos(a+.7)*l*.5),r0*.16,.01,col)
        if rf.random()<(.8 if b==0 else .35): clochette(m,*e,rf.uniform(.12,.75),rf.uniform(.8,1.35))
def proche(x,z):
    b=None
    for x0,z0,x1,z1,r,k in CHEMINS:
        L=(x1-x0)**2+(z1-z0)**2; u=max(0,min(1,((x-x0)*(x1-x0)+(z-z0)*(z1-z0))/L)) if L else 0; q=(x0+u*(x1-x0),z0+u*(z1-z0)); d=math.hypot(x-q[0],z-q[1])
        if b is None or d<b[0]: b=(d,q)
    return b[1]
MAISONS=[(-17.9,27.,math.pi/2),(-14.6,20.4,0.),(-15.,33.6,math.pi)]            # x, z, orientation de la porte (0 : +z)
def pris(x,z,r): return any(math.hypot(x-a,z-b)<2.9+r for a,b,_ in MAISONS) or math.hypot(x-11.6,z-31)<1.9 or (abs(x-12)<5.5 and 48.4<z<59) or (abs(x)<1.2 and abs(z)<1.2)
pl=[]; n0=0
for essai in range(26000):
    x,z=rf.uniform(-25,24),rf.uniform(-7,58); e=ecart(x,z)
    if e<.38 or e>6 or pris(x,z,.3): continue
    d=.95 if e<1.6 else 1.35 if e<3 else 1.7
    if any((x-a)**2+(z-b)**2<d*d for a,b in pl): continue
    pl.append((x,z)); pr=e<1.7; n0+=pr; grand_arbre(bloc(x,z),x,z,pr,proche(x,z))
print(len(pl),"arbres dont",n0,"proches")
for _ in range(900):                                                           # fougères et racines
    x,z=rf.uniform(-22,20),rf.uniform(-2,52); e=ecart(x,z)
    if not .0<e<1.6 or pris(x,z,0): continue
    m=bloc(x,z)
    for k in range(4): a=k*1.57+rf.random(); l=rf.uniform(.22,.48); pointe(m,(x,0,z),(math.sin(a)*l,l*.8,math.cos(a)*l),.035,coul((.17,.26,.20),rf.uniform(.8,1.2)),"blanc")
def maison_():
    m=M(); PM=(.42,.41,.45); boite(-1.7,-.05,-1.5,1.7,2.25,1.5,"pierre",PM,m,1); TT=(.22,.18,.19)
    for s in(-1,1): a=[(-1.95,2.05,s*1.85),(1.95,2.05,s*1.85),(1.95,3.6,0),(-1.95,3.6,0)]; m.quad(*(a if s>0 else [a[1],a[0],a[3],a[2]]),"bois",TT); a=[(x_,y_-.12,z_*.98) for x_,y_,z_ in a]; m.quad(*([a[1],a[0],a[3],a[2]] if s>0 else a),"bois",coul(TT,.6))
    z_=uv("blanc",.5,.5); u_=lambda *p:[uv("pierre",(q[2]+1.5)/3,(q[1]-2.2)/1.4) for q in p]
    for s in(-1,1): a=[(s*1.7,2.25,s*1.5),(s*1.7,2.25,-s*1.5),(s*1.7,3.42,0)]; m.tri(*a,*u_(*a),PM)
    boite(-.46,0,1.48,.46,1.98,1.56,"bois",(.24,.15,.12),m); boite(-.54,0,1.46,-.46,2.06,1.60,"bois",(.18,.12,.10),m); boite(.46,0,1.46,.54,2.06,1.60,"bois",(.18,.12,.10),m); boite(-.54,1.98,1.46,.54,2.06,1.60,"bois",(.18,.12,.10),m); boite(.28,.95,1.56,.38,1.05,1.62,"metal",(.55,.45,.28),m)
    a=[(.80,1.0,1.52),(1.35,1.0,1.52),(1.35,1.62,1.52),(.80,1.62,1.52)]; m.quad(*a,"ardoise",(1,1,1)); boite(.74,.94,1.48,1.41,1.0,1.56,"bois",(.30,.20,.14),m)
    a=[(-1.40,1.0,1.51),(-.80,1.0,1.51),(-.80,1.6,1.51),(-1.40,1.6,1.51)]; m.quad(*a,"vitre",(.5,.5,.55)); boite(-.01,2.02,1.6,.01,2.04,4.6,"blanc",(.55,.50,.42),m)      # la ficelle qui prévient
    return m.contour(.016)
for x,z,a in MAISONS: bloc(x,z).add(maison_(),mat(x,0,z,a))
m=M(); cone(10,.75,-.05,.62,"pierre",(.44,.44,.48),r1=.72,m=m,base=False); cone(10,.72,.60,.62,"pierre",(.52,.52,.56),r1=.52,m=m,base=False); cone(10,.55,.615,.62,"blanc",(.01,.01,.015),r1=.02,m=m,base=False)
for s in(-1,1): boite(s*.66-.05,.5,-.05,s*.66+.05,1.9,.05,"bois",BA,m)
boite(-.75,1.82,-.05,.75,1.94,.05,"bois",BA,m); m.contour(.012); clochette(m,0,1.82,0,.18,1.1); bloc(-12.6,26.4).add(m,mat(-12.6,0,26.4,.5))
# --- la barrière : des arbres serrés que la cloche écarte
B=M()
for i in range(9):
    u=(i-4)*.52; x,z=11.6+u*.8+rf.uniform(-.1,.1),36.8-u*.6+rf.uniform(-.25,.25); grand_arbre(B,x,z,True,(8,32))
MOD["barriere"]=B
# --- la chapelle
S=lot(); q=M(); PCH=(.38,.39,.45)
for s in(-1,1): boite(12+s*1.35-.28,-.05,49.5,12+s*1.35+.28,2.6,50.1,"pierre",PCH,q,1); cone(4,.42,2.6,3.2,"pierre",coul(PCH,1.1),12+s*1.35,49.8,rot=.785,m=q); x0,x1_=(12+s*1.6,12+s*7); boite(min(x0,x1_),-.05,49.6,max(x0,x1_),1.9,50.0,"pierre",PCH,q,1)
for i in range(8): x=10.98+i*.29; boite(x-.02,0,49.78,x+.02,2.2+.25*math.sin(math.pi*i/7),49.82,"metal",(.14,.14,.17),q)
for y in(.35,1.9): boite(10.9,y,49.77,13.1,y+.05,49.83,"metal",(.14,.14,.17),q)
boite(9.4,-.05,54,14.6,4.2,60,"pierre",PCH,q,1); boite(10.7,-.05,53,13.3,7.6,55.2,"pierre",coul(PCH,.95),q,1); cone(4,2.1,7.6,11,"bois",(.18,.16,.19),12,54.1,rot=.785,m=q); boite(11.4,0,52.9,12.6,2.2,53.05,"bois",(.14,.09,.08),q); boite(11.45,5.2,52.96,12.55,6.8,53.02,"blanc",(.015,.015,.02),q)
q.contour(.02); clochette(q,12,6.8,52.9,.05,3.); MOD["chapelle"]=q
NB=[]
for (i,j),m in sorted(blocs.items()):
    if m.t: MOD["fo%d"%len(NB)]=m; NB.append((i*CA+CA/2,j*CA+CA/2))
print(len(NB),"blocs,",sum(len(MOD["fo%d"%i].t) for i in range(len(NB))),"triangles, max",max(len(MOD["fo%d"%i].t) for i in range(len(NB))))
# --- ce qu'on voit par la porte de la maison, à la fin du prologue
rf=random.Random(31); L=M()
for i in range(-9,9):
    for j in range(-17,0): c_=abs(i+.5+.8*math.sin(j*.4))<1.6; L.quad((i,0,j+.7),(i+1,0,j+.7),(i+1,0,j-.3),(i,0,j-.3),"gravier" if c_ else "herbe",TE if c_ else HE2)
pl=[]
for _ in range(900):
    x,z=rf.uniform(-8.5,8.5),rf.uniform(-16.5,-1.4)
    if abs(x+.8*math.sin(z*.4))<1.75 or any((x-a)**2+(z-b)**2<1.5 for a,b in pl): continue
    pl.append((x,z)); grand_arbre(L,x,z,z>-10,(0,z))
MOD["lisiere"]=L
# ---------------------------------------------------------------- l'intérieur de la chapelle : x de -4,2 à 4,2, z de 0 à 18
S=lot(); PN,PN2=(.50,.50,.56),(.44,.44,.51); NX,NZ,NH=4.2,18.,5.6; BN,BN2=(.34,.22,.16),(.27,.17,.13)
sol_(S,-NX,0,2*NX,NZ,"carrelage",(.46,.45,.50)); plaf(S,-NX,0,2*NX,NZ,NH,"boiserie",(.22,.18,.18),2)
mur(S,-NX,0,2*NX,(0,1),NH,("pierre",PN2),("pierre",PN)); mur(S,NX,NZ,2*NX,(0,-1),NH,("pierre",PN2),("pierre",PN)); mur(S,-NX,NZ,NZ,(1,0),NH,("pierre",PN2),("pierre",PN)); mur(S,NX,0,NZ,(-1,0),NH,("pierre",PN2),("pierre",PN))
for i in range(11): z=2.9+i; m=M(); [m.quad((x,.012,z+.5),(x+.6,.012,z+.5),(x+.6,.012,z),(x,.012,z),"tapis",(.34,.13,.16)) for x in(-.6,0)]; [m.quad((x,.012,z+1),(x+.6,.012,z+1),(x+.6,.012,z+.5),(x,.012,z+.5),"tapis",(.34,.13,.16)) for x in(-.6,0)]; S.append((m,1,0))
q=M()
for z in(2.9,6.5,10.1,13.7):                                                    # piliers et poutres
    for s_ in(-1,1): boite(min(s_*3.98,s_*4.2),0,z-.2,max(s_*3.98,s_*4.2),4.5,z+.2,"pierre",coul(PN,1.05),q,1); boite(min(s_*3.9,s_*4.2),4.5,z-.26,max(s_*3.9,s_*4.2),4.72,z+.26,"pierre",coul(PN,1.15),q)
    boite(-4.2,4.72,z-.16,4.2,5.05,z+.16,"bois",BN2,q,1.4)
    q.quad((-4.2,4.72,z-.16),(4.2,4.72,z-.16),(4.2,4.72,z+.16),(-4.2,4.72,z+.16),"bois",coul(BN2,.7))
met(S,q,cont=.012)
b_=M(); L0,L1=1.05,3.2                                                          # un banc : le dossier du côté de la porte
boite(L0,.38,-.22,L1,.44,.24,"bois",BN,b_,1.1); boite(L0,.44,-.30,L1,.98,-.23,"bois",BN,b_,1.1); boite(L0,.98,-.33,L1,1.03,-.20,"bois",coul(BN,1.15),b_)
for x in(L0,L1-.07): boite(x,0,-.32,x+.07,1.08,.28,"boiserie",BN2,b_)
bg=M().add(b_,mat(-(L0+L1),0,0))
for z in(4.0,6.1,8.2,10.3,12.4):
    met(S,b_,0,0,z,cont=.010); met(S,bg,0,0,z,cont=.010)
q=M()                                                                          # au premier rang : cinq coussins
for i in range(5): boite(1.22+i*.38,.44,12.25,1.52+i*.38,.50,12.55,"tissu",((.62,.16,.20),(.55,.42,.26),(.24,.36,.58),(.24,.48,.36),(.52,.50,.58))[i],q)
met(S,q,cont=.008)
q=M(); boite(-.95,0,15.0,.95,.82,15.5,"pierre",coul(PN,1.15),q,.8); boite(-1.06,.82,14.92,1.06,.92,15.58,"pierre",coul(PN,1.3),q,.8)      # la table du carillon
for x in(-.90,.86): boite(x,.92,15.23,x+.04,1.62,15.27,"metal",(.40,.36,.34),q)
boite(-.94,1.60,15.225,.94,1.645,15.275,"metal",(.46,.42,.38),q); met(S,q,cont=.010)
q=M()                                                                          # le bâti de la grande cloche
for s_ in(-1,1): boite(s_*1.25-.12,3.2,16.38,s_*1.25+.12,4.75,16.62,"bois",BN2,q); boite(s_*1.25-.16,0,17.45,s_*1.25+.16,5.6,17.95,"pierre",PN2,q,1); boite(s_*1.25-.12,3.2,16.38,s_*1.25+.12,3.44,17.6,"bois",BN2,q)
boite(-1.4,4.70,16.36,1.4,4.95,16.64,"bois",BN,q); met(S,q,cont=.012)
met(S,porte_(1.5,2.5,(.26,.16,.14)),0,0,.01,0,.012); met(S,porte_(.95,2.05,(.20,.17,.18)),-4.19,0,15.2,math.pi/2,.012)
for z in(1.25,15.2):                                                            # deux grandes ardoises
    q=M(); boite(-.62,1.02,0,.62,1.98,.04,"bois",BN2,q); q.quad((-.55,1.09,.045),(.55,1.09,.045),(.55,1.91,.045),(-.55,1.91,.045),"ardoise",(1,1,1)); boite(-.4,.98,0,.4,1.02,.12,"bois",BN,q); met(S,q,4.19,0,z,-math.pi/2,.008)
MOD["nef"]=piece(S,(-NX,0,NX,NZ),[],(1,1,1))
q=M()                                                                          # les vitraux : hauts, étroits, sans image
for s_ in(-1,1):
    for z in(4.7,8.3,11.9):
        a=[(s_*4.17,2.0,z-.38),(s_*4.17,2.0,z+.38),(s_*4.17,4.1,z+.38),(s_*4.17,4.1,z-.38)]; q.quad(*(a if s_>0 else [a[1],a[0],a[3],a[2]]),"vitre",(.42,.52,.78))
        for x0,x1_,y0,y1 in((-.44,-.38,1.94,4.16),(.38,.44,1.94,4.16),(-.38,.38,1.94,2.0),(-.38,.38,4.1,4.16),(-.02,.02,2.0,4.1),(-.38,.38,3.0,3.04)): boite(min(s_*4.12,s_*4.2),y0,z+x0,max(s_*4.12,s_*4.2),y1,z+x1_,"blanc",(.05,.05,.07),q)
MOD["vitraux"]=q
q=M(); boite(-.012,-.10,-.012,.012,.0,.012,"metal",(.36,.32,.30),q); loft([(-.33,.105,.105,0,0),(-.30,.092,.092,0,0),(-.20,.070,.070,0,0),(-.12,.054,.054,0,0),(-.095,.018,.018,0,0)],.58,"metal",(.66,.54,.32),m=q,bas=False); q.contour(.007); cone(8,.090,-.325,-.14,"blanc",(.05,.045,.04),r1=.05,m=q,base=False); cone(5,.018,-.35,-.31,"metal",(.40,.34,.26),r1=.012,m=q); MOD["clochet"]=q
# ---------------------------------------------------------------- le sanatorium, aujourd'hui et il y a soixante ans
def sale(p,n):                                                                 # taches d'humidité, plus fortes en haut et dans les coins
    k=math.sin(p[0]*1.7+p[2]*.9)*math.sin(p[1]*2.1+p[2]*1.3)+.6*math.sin(p[0]*4.1-p[1]*3.3+p[2]*2.7); g=.86-.16*max(0,k); return (g*.98,g,g*.97)
def jour(p,n): g=.84+.10*n[1]+.05*n[0]+.03*n[2]; return (g*1.02,g,g*.94)
def murs_s(S,x,z,h,v):
    c=((.50,.57,.55),(.44,.46,.45)) if not v else ((.80,.94,.90),(.96,.92,.82))
    for o in((-x,0,2*x,(0,1)),(x,z,2*x,(0,-1)),(-x,z,z,(1,0)),(x,0,z,(-1,0))): mur(S,o[0],o[1],o[2],o[3],h,("faience",c[0]),("neige" if v else "platre",c[1]))
    sol_(S,-x,0,2*x,z,"carrelage",(.46,.48,.47) if not v else (.92,.92,.88)); plaf(S,-x,0,2*x,z,h,"neige" if v else "platre",(.30,.32,.32) if not v else (.96,.95,.90),2)
def fen_s(S,x,z,v,s_):                                                         # une fenêtre : condamnée, ou grande ouverte sur le jour
    q=M(); a=[(x,1.45,z-.55),(x,1.45,z+.55),(x,3.05,z+.55),(x,3.05,z-.55)]; a=a if s_>0 else [a[1],a[0],a[3],a[2]]
    a=[(p_[0]-s_*.02,)+p_[1:] for p_ in a]; q.quad(*a,"blanc" if v else "vitre",(1.,.98,.86) if v else (.10,.13,.17)); S.append((q,0 if v else 1,0)); q=M(); c=(.96,.95,.92) if v else (.40,.42,.40)
    for z0,z1,y0,y1 in((-.62,-.55,1.38,3.12),(.55,.62,1.38,3.12),(-.55,.55,1.38,1.45),(-.55,.55,3.05,3.12),(-.025,.025,1.45,3.05)): boite(min(x-s_*.07,x),y0,z+z0,max(x-s_*.07,x),y1,z+z1,"bois",c,q)
    if not v:
        for i,y in enumerate((1.62,2.12,2.66)): boite(min(x-s_*.10,x-s_*.06),y,z-.72+.05*i,max(x-s_*.10,x-s_*.06),y+.24,z+.70,"bois",(.28,.21,.17),q)
    met(S,q,cont=.010)
def fichier_(v,ouvert):
    c=(.72,.78,.70) if v else (.30,.35,.32); q=M(); boite(-.34,0,-.46,.34,1.32,.46,"metal",c,q)
    for i in range(4):
        y=.08+i*.31; o=.30 if ouvert and i==2 else 0; boite(.34,y,-.42,.36+o,y+.27,.42,"metal",coul(c,1.12),q); boite(.36+o,y+.11,-.07,.39+o,y+.15,.07,"blanc",(.80,.66,.34) if v else (.34,.26,.18),q); boite(.36+o,y+.18,-.10,.365+o,y+.24,.10,"blanc",(.96,.94,.84) if v else (.50,.47,.38),q)
    return q
FIC=[(-5.62,3.0,1),(-5.62,5.2,1),(-5.62,9.6,1),(5.62,2.8,-1),(5.62,5.0,-1)]; CLEF=2
for v in(0,1):
    S=lot(); murs_s(S,6,12,4,v); bo=(.62,.42,.26) if v else (.26,.20,.17)
    q=M(); boite(1.6,0,7.4,5.0,1.02,8.1,"boiserie",bo,q,1); boite(1.5,1.02,7.3,5.1,1.09,8.2,"bois",coul(bo,1.2),q,1); boite(2.7,1.09,7.5,3.4,1.13,7.98,"blanc",(.94,.92,.84) if v else (.56,.52,.42),q); boite(3.03,1.13,7.5,3.06,1.135,7.98,"blanc",(.3,.2,.2),q)      # le comptoir et son registre
    cone(8,.09,1.09,1.14,"metal",(.90,.74,.34) if v else (.40,.33,.20),4.2,7.7,r1=.03,m=q); met(S,q,cont=.012)
    for s_ in(-1,1): q=M(); boite(-1.4,.40,-.25,1.4,.46,.25,"bois",bo,q,1); boite(-1.4,.46,-.25,1.4,1.0,-.20,"bois",bo,q,1); [boite(x,0,-.22,x+.08,.40,.22,"bois",coul(bo,.8),q) for x in(-1.3,1.22)]; met(S,q,s_*2.7,0,.42,0,.010)
    for i,(x,z,s_) in enumerate(FIC): met(S,fichier_(v,v and i==CLEF),x,0,z,0 if s_>0 else math.pi,.010)
    met(S,porte_(1.7,2.6,(.60,.68,.62) if v else (.28,.33,.31)),0,0,11.99,math.pi,.012); met(S,porte_(1.0,2.15,(.60,.68,.62) if v else (.28,.33,.31)),-5.99,0,7.3,math.pi/2,.012)
    for x in(-3.2,3.2): fen_s(S,6 if x>0 else -6,10.6 if x>0 else 1.2,v,1 if x>0 else -1)
    q=M(); cone(14,.34,0,.05,"blanc",(.95,.94,.90) if v else (.46,.46,.42),m=q); boite(-.012,.05,-.02,.012,.06,.24,"blanc",(.1,.1,.1),q); boite(-.02,.05,-.012,.17,.06,.012,"blanc",(.1,.1,.1),q); q2=M().add(q,mat(3.4,2.9,11.98,0,1,-math.pi/2)); S.append((q2,1,0))      # l'horloge, arrêtée à trois heures
    q=M(); g=(.70,.72,.74) if v else (.30,.30,.30)                             # le fauteuil roulant
    boite(-.24,.44,-.24,.24,.50,.24,"tissu",(.42,.30,.26) if v else (.20,.15,.14),q); boite(-.24,.50,-.27,.24,1.02,-.21,"tissu",(.42,.30,.26) if v else (.20,.15,.14),q)
    for s_ in(-1,1): boite(s_*.30-.02,.02,-.34,s_*.30+.02,.62,.26,"barbele",g,q); boite(s_*.27-.02,.66,-.22,s_*.27+.02,.70,.22,"metal",g,q); boite(s_*.2-.03,0,.34,s_*.2+.03,.12,.44,"blanc",(.1,.1,.1),q)
    boite(-.22,.12,.30,.22,.15,.52,"metal",g,q); met(S,q,-2.6,0,8.6,2.3 if not v else .4,.008)
    MOD["hall_p" if v else "hall"]=cuit(S,jour if v else sale,[])
    S=lot(); murs_s(S,4.6,27,3.7,v)
    for i in range(6):
        for s_ in(-1,1): fen_s(S,s_*4.6,3.7+i*4.4,v,s_)
    met(S,porte_(1.7,2.6,(.60,.68,.62) if v else (.28,.33,.31)),0,0,.01,0,.012); met(S,porte_(1.3,2.3,(.52,.56,.58) if v else (.26,.27,.29)),0,0,26.99,math.pi,.012)
    q=M()
    for z in(5.9,12.5,19.1): cone(8,.24,3.05,3.22,"metal",(.92,.92,.86) if v else (.30,.31,.30),0,z,r1=.06,m=q); boite(-.012,3.2,z-.012,.012,3.7,z+.012,"blanc",(.12,.12,.12),q)
    met(S,q,cont=.010); MOD["dort_p" if v else "dort"]=cuit(S,jour if v else sale,[])
    fe=(.90,.92,.90) if v else (.44,.47,.45); q=M()                            # un lit : la tête en -x, la plaque au pied en +x
    for x,h in((-1.0,1.12),(.96,.84)):
        for z in(-.45,.41): boite(x,0,z,x+.04,h,z+.04,"metal",fe,q)
        boite(x,h-.04,-.41,x+.04,h,.41,"metal",fe,q); [boite(x+.01,.44,z,x+.03,h-.04,z+.02,"blanc",fe,q) for z in(-.23,-.01,.21)]
    boite(-.96,.36,-.44,.96,.42,.44,"metal",coul(fe,.8),q); boite(-.95,.42,-.42,.95,.56,.42,"tissu",(.95,.94,.90) if v else (.50,.47,.41),q); boite(1.0,.62,-.16,1.012,.76,.16,"metal",(.92,.86,.62) if v else (.44,.40,.32),q)
    boite(-.93,.56,-.30,-.55,.66,.30,"tissu",(1,1,.97) if v else (.56,.54,.48),q)
    if v: boite(-.40,.56,-.45,.95,.60,.45,"tissu",(.44,.62,.78),q)
    MOD["lit_p" if v else "lit"]=q.contour(.010)
    c=(.90,.94,.96) if v else (.47,.48,.47); q=M(); boite(-.52,.0,-.27,-.05,.20,.27,"tissu",c,q); boite(-.05,0,-.24,.55,.15,.24,"tissu",c,q); boite(.55,0,-.20,.90,.21,.20,"tissu",c,q); MOD["corps_p" if v else "corps"]=q.contour(.010)      # posé à y = 0,56 : il respire
pe=(.80,.79,.75); q=loft([(-.135,.050,.060,0,.03),(-.105,.078,.090,0,.018),(-.03,.104,.112,0,.004),(.06,.112,.118,0,-.004),(.135,.096,.100,0,-.012),(.165,.050,.055,0,-.02)],.55,"blanc",pe)      # la tête, debout, puis couchée le visage au plafond
loft([(.02,.116,.075,0,-.055),(.10,.119,.110,0,-.030),(.165,.082,.085,0,-.022),(.182,.040,.045,0,-.022)],.55,"cheveux",(.50,.49,.49),m=q)
for s_ in(-1,1): boite(s_*.047-.030,-.012,.098,s_*.047+.030,.036,.116,"blanc",(.24,.19,.20),q); boite(s_*.047-.022,-.004,.112,s_*.047+.022,.028,.122,"blanc",(1,1,1),q)
boite(-.012,-.045,.105,.012,-.005,.128,"blanc",coul(pe,.92),q); boite(-.036,-.086,.092,.036,-.066,.106,"blanc",(.16,.07,.08),q)
q.contour(.008); A_=np.eye(4); A_[:3,:3]=np.array([[0,-1,0],[0,0,1],[-1,0,0]]); MOD["mtete"]=M().add(q,A_)
# ---------------------------------------------------------------- les sous-sols et la salle d'examen
RAY=[(-6,-2.4,3.6),(-.8,3.6,3.6),(-3.8,1.0,6.8),(2.6,6,6.8),(-6,-1.2,10),(.6,4.0,10),(-4.2,2.2,13.2),(3.8,6,13.2),(-6,-3.0,16.4),(-1.4,6,16.4)]
TAB=[(-5.98,5.2,1),(5.98,8.4,-1),(-5.98,11.6,1)]; VER=[(-1.4,5.1,.85),(3.4,5.5,.7),(-1.9,8.2,.8),(2.2,8.6,.75),(.2,11.4,.9),(-3.2,11.9,.6),(-2.3,14.8,.85),(1.6,15.0,.7),(-.4,18.4,.9)]
rr=random.Random(505)
def rayon_(L,v):                                                               # une étagère d'archives, de 0 à L
    q=M(); c=(.62,.66,.60) if v else (.27,.30,.28)
    for x in(0,L-.05): [boite(x,0,z,x+.05,2.05,z+.05,"metal",c,q) for z in(-.24,.19)]
    for y in(.18,.78,1.38,2.0): boite(0,y,-.24,L,y+.04,.24,"metal",c,q)
    for y in(.22,.82,1.42):
        x=.10
        while x<L-.3:
            w=rr.uniform(.22,.55); h=rr.uniform(.26,.48)
            if v or rr.random()<.62: boite(x,y,-.19,min(x+w,L-.08),y+h,.19,"papier" if "papier" in T else "tissu",((.86,.74,.52),(.70,.78,.80),(.88,.84,.72))[rr.randrange(3)] if v else ((.36,.30,.23),(.30,.31,.30),(.33,.27,.24))[rr.randrange(3)],q)
            x+=w+rr.uniform(.03,.3)
    return q
def romain(n):
    q=M()
    for i in range(n): boite(-.05*n+.10*i+.02,0,0,-.05*n+.10*i+.05,.20,.01,"blanc",(.92,.92,.88),q)
    return q
for v in(0,1):
    S=lot(); c=((.38,.42,.41),(.33,.34,.34)) if not v else ((.80,.92,.88),(.92,.90,.82)); X,Zf,Hh=6,20,2.8
    for o_ in((-X,0,2*X,(0,1)),(X,Zf,2*X,(0,-1)),(-X,Zf,Zf,(1,0)),(X,0,Zf,(-1,0))): mur(S,o_[0],o_[1],o_[2],o_[3],Hh,("pierre",c[0]),("neige" if v else "pierre",c[1]))
    sol_(S,-X,0,2*X,Zf,"pierre" if not v else "carrelage",(.34,.36,.36) if not v else (.88,.88,.84)); plaf(S,-X,0,2*X,Zf,Hh,"pierre" if not v else "neige",(.24,.25,.26) if not v else (.92,.90,.84),2)
    for x0,x1_,z in RAY: met(S,rayon_(x1_-x0-.02,v),x0+.01,0,z,0,.010)
    q=M()
    for x,y in((-4.6,2.55),(-4.3,2.62),(4.9,2.52)): boite(x-.06,y-.06,0,x+.06,y+.06,Zf,"metal",(.44,.33,.25) if not v else (.80,.80,.76),q,1)
    met(S,q,cont=.010)
    for i,(x,z,s_) in enumerate(TAB):                                          # trois tableaux noirs : le numéro reste, le chiffre s'est effacé
        q=M(); boite(-.62,1.0,0,.62,1.95,.04,"bois",(.50,.34,.22) if v else (.24,.18,.14),q); q.quad((-.55,1.07,.045),(.55,1.07,.045),(.55,1.88,.045),(-.55,1.88,.045),"ardoise",(1,1,1)); q.add(romain(i+1),mat(-.36,1.62,.046)); met(S,q,x,0,z,math.pi/2 if s_>0 else -math.pi/2,.008)
    q=M(); boite(-.75,0,-.02,-.62,2.3,.10,"metal",(.30,.28,.26),q); boite(.62,0,-.02,.75,2.3,.10,"metal",(.30,.28,.26),q); boite(-.75,2.2,-.02,.75,2.34,.10,"metal",(.30,.28,.26),q); [boite(x-.018,0,.02,x+.018,2.2,.056,"metal",(.46,.42,.38),q) for x in np.linspace(-.52,.52,7)]; boite(-.62,1.0,.01,.62,1.07,.066,"metal",(.46,.42,.38),q)
    q.quad((-.62,0,0),(.62,0,0),(.62,2.2,0),(-.62,2.2,0),"blanc",(.02,.02,.03)); boite(.95,1.10,0,1.25,1.42,.12,"metal",(.60,.48,.26),q); [boite(1.0+.075*i,1.2,.12,1.055+.075*i,1.32,.14,"blanc",(.90,.88,.80),q) for i in range(3)]
    met(S,q,3.0,0,19.96,math.pi,.010)
    q=M(); q.quad((-.8,0,.02),(.8,0,.02),(.8,2.4,.02),(-.8,2.4,.02),"blanc",(.03,.03,.04)); [boite(-.8,0,-.0,.8,.17*(3-i),.02+.26*(i+1)-.26*0,"pierre",(.40,.42,.42),q,1) for i in range(1)]; boite(-.9,0,0,-.8,2.5,.08,"bois",(.26,.20,.16),q); boite(.8,0,0,.9,2.5,.08,"bois",(.26,.20,.16),q); boite(-.9,2.4,0,.9,2.5,.08,"bois",(.26,.20,.16),q); met(S,q,0,0,.0,0,.010)
    MOD["sous_p" if v else "sous"]=cuit(S,jour if v else sale,[])
    S=lot(); X,Zf,Hh=2.8,6.4,3.1
    c=((.50,.57,.55),(.44,.46,.45)) if not v else ((.80,.94,.90),(.96,.92,.82))
    for o_ in((-X,0,2*X,(0,1)),(X,Zf,2*X,(0,-1)),(-X,Zf,Zf,(1,0)),(X,0,Zf,(-1,0))): mur(S,o_[0],o_[1],o_[2],o_[3],Hh,("faience",c[0]),("neige" if v else "platre",c[1]))
    sol_(S,-X,0,2*X,Zf,"carrelage",(.46,.48,.47) if not v else (.92,.92,.88)); plaf(S,-X,0,2*X,Zf,Hh,"neige" if v else "platre",(.30,.32,.32) if not v else (.96,.95,.90),2)
    met(S,porte_(1.0,2.15,(.60,.68,.62) if v else (.28,.33,.31)),0,0,.01,0,.012); met(S,porte_(.95,2.1,(.52,.56,.58) if v else (.26,.27,.29)),-2.79,0,1.6,math.pi/2,.012)
    fen_s(S,2.8,1.5,v,1)
    q=M(); boite(-.62,1.0,0,.62,2.35,.07,"metal",(.80,.78,.72) if v else (.40,.40,.38),q); q.quad((-.55,1.07,.075),(.55,1.07,.075),(.55,2.28,.075),(-.55,2.28,.075),"blanc",(1,.98,.90) if v else (.78,.76,.66))
    for i in range(6):
        h=.20*.74**i; y=2.18-sum(.20*.74**k*1.25 for k in range(i+1)); n_=i+1
        for k in range(n_): x=(k-(n_-1)/2)*h*1.7; boite(x-h*.42,y,.076,x-h*.22,y+h,.080,"blanc",(.10,.10,.12),q); boite(x-h*.42,y+h*.78,.076,x+h*.42,y+h,.080,"blanc",(.10,.10,.12),q); boite(x-h*.42,y+h*.36,.076,x+h*.25,y+h*.56,.080,"blanc",(.10,.10,.12),q)
    met(S,q,0,0,6.39,math.pi,.008)
    q=M(); boite(-.27,.44,-.25,.27,.52,.27,"tissu",(.42,.22,.18) if v else (.24,.15,.13),q); boite(-.25,.52,-.30,.25,1.25,-.22,"tissu",(.42,.22,.18) if v else (.24,.15,.13),q); boite(-.05,.08,-.05,.05,.44,.05,"metal",(.7,.7,.7) if v else (.32,.32,.32),q); cone(10,.30,0,.08,"metal",(.7,.7,.7) if v else (.32,.32,.32),r1=.10,m=q)
    for s_ in(-1,1): boite(s_*.30-.03,.68,-.22,s_*.30+.03,.73,.24,"tissu",(.42,.22,.18) if v else (.24,.15,.13),q)
    met(S,q,0,0,3.0,0,.010)
    q=M(); cone(8,.20,0,.05,"metal",(.62,.62,.60) if v else (.34,.34,.33),m=q); boite(-.02,.05,-.02,.02,1.7,.02,"metal",(.62,.62,.60) if v else (.34,.34,.33),q); boite(-.02,1.66,-.02,.34,1.70,.02,"metal",(.62,.62,.60) if v else (.34,.34,.33),q); cone(10,.17,1.42,1.62,"metal",(.86,.86,.82) if v else (.46,.46,.44),.36,0,r1=.06,m=q); met(S,q,-1.2,0,4.6,-.4,.008)      # la lampe d'examen
    MOD["exam_p" if v else "exam"]=cuit(S,jour if v else sale,[])
q=loft([(0,.36,.40,0,.10),(.30,.35,.42,0,.10),(.50,.33,.40,0,.08),(.60,.28,.26,0,-.02),(.95,.27,.21,0,-.08),(1.14,.20,.17,0,-.08),(1.20,.13,.13,0,-.04),(1.36,.13,.14,0,-.02),(1.47,.07,.08,0,-.03)],.5,"tissu",(.60,.60,.56)); MOD["assis_drap"]=q.contour(.012)      # quelqu'un, assis, sous un drap
# ---------------------------------------------------------------- le grand hôtel : la réception, le troisième étage, une chambre et la cabine d'ascenseur
def chic(p,n):                                                                 # tout est propre : un seul dégradé, plus sombre vers le plafond
    g=.80+.10*n[1]+.05*n[0]+.04*n[2]-.05*max(0,p[1]-1.6); return (g*1.02,g*.99,g*.96)
HB,HP,HT,HO,HN=(.40,.23,.15),(.30,.42,.38),(.56,.12,.15),(.82,.64,.32),(.28,.16,.11)      # boiserie, papier, tapis, laiton, bois sombre
SEG=(0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f)
def numero(n,q=None,c=(.10,.08,.06)):                                           # un numéro en relief, lisible de près
    q=q or M(); P=((0,.045,1),(.022,.022,0),(.022,-.022,0),(0,-.045,1),(-.022,-.022,0),(-.022,.022,0),(0,0,1))
    for i,ch in enumerate(str(n)):
        if ch=='_': continue
        for k,(x,y,h) in enumerate(P):
            if SEG[int(ch)]>>k&1: x+=(i-(len(str(n))-1)/2)*.068; boite(x-(.022 if h else .005),y-(.005 if h else .022),0,x+(.022 if h else .005),y+(.005 if h else .022),.008,"blanc",c,q)
    return q
def tapis_(S,x0,x1_,z0,z1_,c=HT,y=.012):
    n=max(1,round((z1_-z0)/1.)); d=(z1_-z0)/n; m=M()
    for i in range(n):
        for a,b in((x0,(x0+x1_)/2),((x0+x1_)/2,x1_)): m.quad((a,y,z0+d*(i+1)),(b,y,z0+d*(i+1)),(b,y,z0+d*i),(a,y,z0+d*i),"tapis",c)
    for x in(x0,x1_-.05): m.quad((x,y+.004,z1_),(x+.05,y+.004,z1_),(x+.05,y+.004,z0),(x,y+.004,z0),"blanc",HO)
    S.append((m,1,0))
def fleurs(h=.0,g=5):                                                          # un vase, des fleurs fraîches
    q=loft([(h,.05,.05,0,0),(h+.10,.085,.085,0,0),(h+.22,.045,.045,0,0),(h+.26,.055,.055,0,0)],.5,"blanc",(.80,.84,.88))
    for i in range(g): a=i*2.4; x,z=.09*math.sin(a),.09*math.cos(a); pointe(q,(0,h+.24,0),(x*1.4,.24+.03*(i%3),z*1.4),.012,(.22,.40,.24),"blanc"); boite(x*1.4-.045,h+.44+.03*(i%3),z*1.4-.045,x*1.4+.045,h+.53+.03*(i%3),z*1.4+.045,"blanc",((.94,.92,.88),(.80,.20,.26))[i%2],q)
    return q
def applique():                                                                # éteinte
    q=boite(-.04,1.72,0,.04,1.95,.05,"metal",HO); cone(6,.05,1.90,2.08,"tissu",(.80,.74,.60),0,.11,r1=.09,m=q); boite(-.012,1.86,.03,.012,1.90,.12,"metal",HO,q); return q
def fen_h(S,x,z,s_,y1=2.4,l=.55):                                              # la nuit, et de longs rideaux
    a=[(x-s_*.02,.8,z-l),(x-s_*.02,.8,z+l),(x-s_*.02,y1,z+l),(x-s_*.02,y1,z-l)]; a=a if s_>0 else [a[1],a[0],a[3],a[2]]; q=M(); q.quad(*a,"vitre",(.34,.44,.66)); S.append((q,0,0)); q=M()
    for z0,z1_,y0,y2 in((-l-.06,-l,.74,y1+.06),(l,l+.06,.74,y1+.06),(-l,l,.74,.80),(-l,l,y1,y1+.06),(-.02,.02,.8,y1),(-l,l,1.58,1.62)): boite(min(x-s_*.06,x),y0,z+z0,max(x-s_*.06,x),y2,z+z1_,"bois",(.86,.82,.74),q)
    for s in(-1,1):
        for k in range(3): z0=z+s*(l+.02+k*.12); boite(min(x-s_*(.10+.03*(k%2)),x-s_*.02),.02,z0-.06,max(x-s_*(.10+.03*(k%2)),x-s_*.02),y1+.16,z0+.06,"tissu",coul((.46,.12,.16),1-.16*(k%2)),q)
    boite(min(x-s_*.12,x),y1+.14,z-l-.36,max(x-s_*.12,x),y1+.20,z+l+.36,"metal",HO,q); met(S,q,cont=.008)
# --- la réception : x de -6 à 6, z de 0 à 13
S=lot(); X,Z_,H_=6,13,4.
mur(S,-X,0,2*X,(0,1),H_,("boiserie",HB),("papier",HP)); mur(S,X,Z_,2*X,(0,-1),H_,("boiserie",HB),("papier",HP),[(7,9,0,2.5),(1.5,3.5,0,3)]); mur(S,-X,Z_,Z_,(1,0),H_,("boiserie",HB),("papier",HP)); mur(S,X,0,Z_,(-1,0),H_,("boiserie",HB),("papier",HP))
sol_(S,-X,0,2*X,Z_,"carrelage",(.72,.70,.66)); plaf(S,-X,0,2*X,Z_,H_,"neige",(.44,.42,.38),2)
tapis_(S,-.8,.8,.4,9.6); tapis_(S,2.6,5.2,3.2,7.2,(.20,.30,.44))
met(S,porte_(1.9,2.7,(.30,.17,.12)),0,0,.01,0,.012)
q=M(); boite(-4.3,0,5,-3.6,1.04,9,"boiserie",HB,q,1); boite(-4.4,1.04,4.9,-3.5,1.10,9.1,"bois",coul(HN,1.3),q,1); boite(-3.62,.06,5,-3.58,.10,9,"metal",HO,q)      # le comptoir
boite(-4.1,1.10,8.05,-3.6,1.15,8.65,"blanc",(.92,.88,.78),q); boite(-3.86,1.15,8.05,-3.84,1.156,8.65,"blanc",(.3,.2,.2),q); cone(8,.08,1.10,1.12,"metal",HO,-3.8,5.6,r1=.08,m=q); cone(8,.065,1.12,1.18,"metal",HO,-3.8,5.6,r1=.02,m=q); met(S,q,cont=.012); met(S,fleurs(1.10),-3.95,0,7.4,0,.008)
q=M(); boite(-5.98,1.2,5.4,-5.86,2.7,8.6,"bois",HN,q)                          # le tableau des clés : tous les crochets sont vides, sauf cinq
for j in range(3):
    for i in range(8): z=5.62+i*.39; boite(-5.86,1.30+j*.46,z-.15,-5.845,1.68+j*.46,z+.15,"blanc",(.12,.07,.05),q); boite(-5.86,1.62+j*.46,z-.012,-5.80,1.64+j*.46,z+.012,"metal",HO,q)
for i in range(5):
    z=5.62+(i+1)*.39; c=HO if i<4 else (.46,.24,.13); boite(-5.81,1.94,z-.012,-5.80,2.08,z+.012,"metal",c,q); boite(-5.81,1.94,z-.012,-5.80,1.97,z+.035,"metal",c,q); boite(-5.812,1.80,z-.05,-5.80,1.93,z+.05,"blanc",(.92,.88,.78) if i<4 else (.52,.40,.30),q); [boite(-5.80,1.84+.035*k,z-.03,-5.796,1.852+.035*k,z+.03-.012*k,"blanc",(.16,.12,.10),q) for k in range(2)]
met(S,q,cont=.008)
for x,z,a in((3.1,4.0,.9),(4.7,6.4,-2.3),(3.0,6.3,2.2)):                        # les fauteuils : personne ne s'y est assis
    q=boite(-.40,.10,-.36,.40,.44,.40,"tissu",(.34,.10,.14)); boite(-.40,.44,-.42,.40,1.02,-.24,"tissu",(.38,.12,.16),q); [boite(min(s*.32,s*.46),.10,-.36,max(s*.32,s*.46),.66,.40,"tissu",(.30,.09,.12),q) for s in(-1,1)]; met(S,q,x,0,z,a,.012)
q=M(); cone(10,.42,.46,.50,"bois",coul(HN,1.3),r1=.42,m=q); boite(-.04,0,-.04,.04,.46,.04,"bois",HN,q); met(S,q,3.9,0,5.2,0,.010); met(S,fleurs(.50),3.9,0,5.2,0,.008)
q=boite(-.30,0,-.30,.30,.78,.30,"boiserie",HB); boite(-.24,.78,-.24,.24,.92,.24,"bois",coul(HN,1.4),q); cone(10,.19,.92,.935,"blanc",(.08,.07,.08),r1=.19,m=q); cone(9,.05,1.0,1.42,"metal",HO,-.10,-.16,r1=.30,m=q,base=False); cone(9,.29,1.41,1.12,"blanc",(.16,.10,.05),-.10,-.16,r1=.05,m=q,base=False); boite(.14,.94,-.02,.18,1.02,.18,"metal",HO,q); met(S,q,5.45,0,8.8,-1.2,.010)      # le gramophone
for x in(-2.0,2.0):
    for z in(3.5,9.5): q=loft([(0,.30,.30,0,0),(.22,.30,.30,0,0),(.24,.21,.21,0,0),(3.5,.19,.19,0,0),(3.52,.29,.29,0,0),(3.75,.32,.32,0,0)],.5,"neige",(.78,.74,.68)); met(S,q,x,0,z,0,.012)
    for z in(1.2,11.8): q=boite(-.22,0,-.22,.22,.80,.22,"boiserie",HB); q.add(fleurs(.80,7)); met(S,q,x*2.6 if x<0 or z<5 else 1.6,0,z,0,.010)
for z in(2.0,8.0): fen_h(S,6,z+(3 if z>5 else 0),1,3.0,.7)
fen_h(S,-6,2.4,-1,3.0,.7)
q=M(); boite(-.015,3.0,-.015,.015,4.,.015,"metal",HO,q); cone(10,.62,2.94,3.02,"metal",HO,r1=.62,m=q)
for i in range(10): a=i*.628; cone(5,.03,3.02,3.16,"blanc",(.92,.90,.84),.58*math.sin(a),.58*math.cos(a),r1=.03,m=q); boite(.44*math.sin(a)-.02,2.72,.44*math.cos(a)-.02,.44*math.sin(a)+.02,2.92,.44*math.cos(a)+.02,"vitre",(.90,.94,1.),q)
met(S,q,0,0,6.4,0,.008)
q=M()                                                                          # l'escalier, qui monte dans le noir
for i in range(10): y=(i+1)*.24; z=13+i*.28; q.quad((2.5,y-.24,z),(2.5,y,z),(4.5,y,z),(4.5,y-.24,z),"bois",coul(HN,1.1)); q.quad((2.5,y,z+.28),(4.5,y,z+.28),(4.5,y,z),(2.5,y,z),"tapis",HT)
q.t=[t if (t[3][2]<-.5 or t[3][1]>.5) else [t[0],t[2],t[1],-t[3],t[4]] for t in q.t]
S.append((q,1,0)); mur(S,2.5,15.8,2.8,(1,0),5,("boiserie",HB),("papier",coul(HP,.7))); mur(S,4.5,13,2.8,(-1,0),5,("boiserie",HB),("papier",coul(HP,.7))); q=M(); q.quad((4.5,0,15.8),(2.5,0,15.8),(2.5,5,15.8),(4.5,5,15.8),"blanc",(.01,.01,.02)); S.append((q,0,0))
q=M()
for a,b,h in((-3,-1,2.5),(2.5,4.5,3.)): boite(a-.14,0,12.90,a,h+.14,13.02,"metal" if h<3 else "bois",HO if h<3 else HN,q); boite(b,0,12.90,b+.14,h+.14,13.02,"metal" if h<3 else "bois",HO if h<3 else HN,q); boite(a,h,12.90,b,h+.14,13.02,"metal" if h<3 else "bois",HO if h<3 else HN,q)
boite(-.80,1.05,12.94,-.62,1.35,13.0,"metal",HO,q); met(S,q,cont=.010); met(S,applique(),-3.6,0,12.99,math.pi,.008); met(S,applique(),.4,0,12.99,math.pi,.008)
MOD["recep"]=cuit(S,chic,[((0,2.9,6.4),(.10,.08,.05),7)])
# --- le troisième étage : un couloir droit, x de -1,5 à 1,5, z de 0 à 33 ; quatre chambres de chaque côté
CH=[5,12.5,20,27.5]; PD=[(3,4),(10.5,11.5),(18,19),(25.5,26.5)]; PG=[(6,7),(13.5,14.5),(21,22),(28.5,29.5)]; ZF=33.
for b in range(4):                                                             # quatre tronçons, pour ne dessiner que ce qu'on voit
    z0=b*8.; z1_=ZF if b==3 else z0+8; L_=z1_-z0; S=lot()
    mur(S,1.5,z0,L_,(-1,0),3,("boiserie",HB),("papier",HP),[(a-z0,c-z0,0,2.0+.5) for a,c in PD]); mur(S,-1.5,z1_,L_,(1,0),3,("boiserie",HB),("papier",HP),[(z1_-c,z1_-a,0,2.5) for a,c in PG])
    sol_(S,-1.5,z0,3,L_,"parquet",(.50,.32,.22)); plaf(S,-1.5,z0,3,L_,3,"neige",(.36,.35,.32),1.5); tapis_(S,-.85,.85,z0,z1_)
    for s_,PP_ in((1,PD),(-1,PG)):
        for i,(a,c) in enumerate(PP_):
            if not z0<=a<z1_: continue
            zm=(a+c)/2; q=M()
            for u0,u1,y0,y1 in((-.62,-.5,0,2.6),(.5,.62,0,2.6),(-.5,.5,2.5,2.62)): boite(u0,y0,-.03,u1,y1,.05,"bois",HN,q)
            boite(.70,1.42,0,1.04,1.60,.02,"metal",HO,q); q.add(numero('_0%d'%(1+2*i+(0 if s_>0 else 1))),mat(.87,1.51,.02)); boite(.74,.98,0,1.0,1.34,.012,"blanc",(.93,.90,.80),q); [boite(.78,1.08+.05*k,.012,.96-.04*(k%2),1.09+.05*k,.015,"blanc",(.25,.20,.18),q) for k in range(4)]
            met(S,q,s_*1.5,0,zm,-math.pi/2 if s_>0 else math.pi/2,.008)
    for i in range(2): z=z0+1.4+i*4.1; [met(S,applique(),s_*1.49,0,z+(0 if s_>0 else 1.0),-math.pi/2 if s_>0 else math.pi/2,.008) for s_ in(-1,1)]
    if b<3: q=boite(-.18,0,-.18,.18,.72,.18,"boiserie",HB); q.add(fleurs(.72,5)); met(S,q,1.28,0,z0+8.6-.2,0,.010)
    if b==0: mur(S,-1.5,0,3,(0,1),3,("boiserie",HB),("papier",HP)); met(S,porte_(1.1,2.2,(.34,.20,.14)),0,0,.01,0,.012)
    if b==3:
        mur(S,1.5,ZF,3,(0,-1),3,("boiserie",HB),("papier",HP),[(.5,2.5,0,2.5)]); q=M(); boite(-1.12,0,ZF-.10,-1,2.62,ZF+.02,"metal",HO,q); boite(1,0,ZF-.10,1.12,2.62,ZF+.02,"metal",HO,q); boite(-1,2.5,ZF-.10,1,2.62,ZF+.02,"metal",HO,q); boite(1.18,1.05,ZF-.06,1.34,1.35,ZF,"metal",HO,q); met(S,q,cont=.010)
    MOD["etage%d"%b]=cuit(S,chic,[])
# --- une chambre : x de 0 (le couloir) à 4,5, z de -2,5 à 2,5 ; la porte en z = -1,5, l'armoire au fond en +z, le miroir en face
S=lot(); CPA=(.42,.32,.36)
mur(S,4.5,-2.5,5,(-1,0),3,("boiserie",HB),("papier",CPA)); mur(S,0,-2.5,4.5,(0,1),3,("boiserie",HB),("papier",CPA),[(1.5,3,.5,2.)]); mur(S,4.5,2.5,4.5,(0,-1),3,("boiserie",HB),("papier",CPA)); mur(S,0,2.5,5,(1,0),3,("boiserie",HB),("papier",CPA),[(3.5,4.5,0,2.5)])
sol_(S,0,-2.5,4.5,5,"parquet",(.50,.32,.22)); plaf(S,0,-2.5,4.5,5,3,"neige",(.36,.35,.33),1.5); tapis_(S,.5,2.2,-.9,1.5,(.24,.28,.40))
q=M(); [boite(*k,"bois",HN,q) for k in((-.02,0,-2.1,.05,2.6,-2.0),(-.02,0,-1.0,.05,2.6,-.9),(-.02,2.5,-2.,.05,2.62,-1.))]; met(S,q,cont=.008)
q=boite(0,0,0,1.0,2.45,.05,"bois",(.36,.21,.14)); [boite(.14,y0,.05,.86,y1,.07,"boiserie",(.42,.25,.17),q) for y0,y1 in((.12,1.0),(1.15,2.3))]; boite(.88,1.0,.05,.94,1.14,.12,"metal",HO,q); met(S,q,.05,0,-2.06,.06,.010)      # la porte, restée ouverte
q=boite(4.30,.0,-.90,4.45,1.25,.70,"bois",HN); boite(2.45,.16,-.85,4.30,.36,.65,"bois",coul(HN,1.2),q); boite(2.42,.36,-.86,4.32,.58,.66,"tissu",(.92,.90,.86),q); boite(2.40,.30,-.89,3.75,.61,.69,"tissu",(.42,.14,.18),q); [boite(3.88,.58,z,4.28,.70,z+.62,"tissu",(.97,.96,.93),q) for z in(-.78,-.06)]; [boite(x,0,z,x+.08,.16,z+.08,"bois",HN,q) for x in(2.5,4.2) for z in(-.84,.56)]; met(S,q,cont=.012)
q=boite(4.02,0,.86,4.44,.58,1.26,"boiserie",HB); cone(6,.07,.58,.62,"metal",HO,4.23,1.06,r1=.02,m=q); boite(4.22,.6,1.05,4.24,.82,1.07,"metal",HO,q); cone(8,.13,.80,.98,"tissu",(.84,.76,.60),4.23,1.06,r1=.08,m=q); met(S,q,cont=.010)
fen_h(S,4.5,-1.7,1,2.3,.42)
q=M()                                                                          # le cadre du grand miroir
for u0,u1,y0,y1 in((1.40,1.52,.40,2.10),(2.98,3.10,.40,2.10),(1.52,2.98,.40,.52),(1.52,2.98,1.98,2.10)): boite(u0,y0,-2.50,u1,y1,-2.43,"metal",HO,q)
met(S,q,cont=.008); MOD["chambre"]=cuit(S,chic,[])
q=M(); [boite(*k,"boiserie",HB,q,1) for k in((-.72,0,-.02,-.66,2.1,.64),(.66,0,-.02,.72,2.1,.64),(-.66,0,.58,.66,2.1,.64),(-.66,0,-.02,.66,.10,.62))]; boite(-.78,2.1,-.08,.78,2.22,.66,"bois",coul(HN,1.2),q); MOD["armoire"]=q.contour(.012)
q=boite(0,.10,-.04,.655,2.1,0,"bois",(.38,.22,.15)); [boite(.08,y0,-.055,.575,y1,-.04,"boiserie",(.44,.26,.18),q) for y0,y1 in((.20,.98),(1.10,2.0))]; boite(.57,1.0,-.10,.61,1.10,-.04,"metal",HO,q); MOD["arporte"]=q.contour(.010)
q=boite(-.655,.10,-.04,0,2.1,0,"bois",(.38,.22,.15)); [boite(-.575,y0,-.055,-.08,y1,-.04,"boiserie",(.44,.26,.18),q) for y0,y1 in((.20,.98),(1.10,2.0))]; boite(-.61,1.0,-.10,-.57,1.10,-.04,"metal",HO,q); MOD["arported"]=q.contour(.010)
q=boite(-.42,.72,-.28,.42,.76,.28,"metal",(.80,.80,.82)); [boite(x,0,z,x+.03,.72,z+.03,"metal",(.62,.62,.64),q) for x in(-.40,.37) for z in(-.26,.23)]; boite(-.42,.26,-.28,.42,.28,.28,"metal",(.70,.70,.72),q)      # le petit déjeuner : cinq tasses
for i in range(5): x,z=-.30+.15*i,.12 if i%2 else -.02; cone(8,.055,.76,.77,"blanc",(.95,.94,.90),x,z,r1=.055,m=q); cone(8,.026,.77,.83,"blanc",(.95,.94,.90),x,z,r1=.038,m=q); cone(8,.034,.822,.824,"blanc",(.16,.09,.05),x,z,r1=.0,m=q)
loft([(.76,.05,.05,.28,-.18),(.86,.065,.065,.28,-.18),(.98,.03,.03,.28,-.18)],.5,"metal",(.84,.84,.86),m=q); MOD["chariot"]=q.contour(.007)
q=boite(-.012,-.10,-.006,.012,.06,.006,"metal",HO); boite(-.012,-.10,-.006,.045,-.075,.006,"metal",HO,q); boite(-.012,-.055,-.006,.035,-.035,.006,"metal",HO,q); cone(8,.035,-.007,.007,"metal",HO,r1=.035,m=(c_:=M())); q.add(c_,mat(0,.085,0,0,1,math.pi/2)); boite(-.05,-.26,-.01,.05,-.13,.01,"blanc",(.70,.12,.14),q); MOD["cleasc"]=q.contour(.005)
for i in(1,2,3): MOD["chf%d"%i]=numero("%d__"%i).contour(.002)      # le premier chiffre change avec l'étage
S=lot(); a=1.; mur(S,-a,1.7,1.7,(1,0),2.5,("boiserie",HB),("glace",(.60,.58,.54))); mur(S,a,0,1.7,(-1,0),2.5,("boiserie",HB),("glace",(.60,.58,.54))); mur(S,a,1.7,2,(0,-1),2.5,("boiserie",HB),("glace",(.60,.58,.54))); sol_(S,-a,0,2,1.7,"tapis",HT); plaf(S,-a,0,2,1.7,2.5,"boiserie",(.40,.30,.22))
q=boite(-.17,.95,0,.17,1.80,.03,"metal",HO)
for i in range(5): y=1.05+.15*i; cone(8,.045,0,.02,"blanc",(.90,.86,.74),r1=.045,m=(c_:=M())); q.add(c_,mat(-.06,y,.03,0,1,math.pi/2)); q.add(numero(i),mat(.07,y,.03,0,.8))
met(S,q,-.99,0,.55,math.pi/2,.006); q=M(); q.quad((-.5,2.49,1.3),(.5,2.49,1.3),(.5,2.49,.4),(-.5,2.49,.4),"blanc",(1,.92,.74)); q.t=[[t[0],t[2],t[1],-t[3],t[4]] if t[3][1]>0 else t for t in q.t]; S.append((q,0,0)); MOD["cabine"]=cuit(S,chic,[((0,2.4,.85),(.42,.34,.22),3)])
q=boite(0,0,-.03,1.0,2.5,.0,"metal",(.62,.50,.30)); [boite(.08+.30*k,.10,-.045,.12+.30*k,2.4,-.03,"metal",HO,q) for k in range(4)]; boite(0,1.2,-.045,1.0,1.26,-.03,"metal",HO,q); MOD["asporte"]=q.contour(.008)
# ---------------------------------------------------------------- écriture
def ecrit(fichier,noms):
    buf=bytearray(); tab=[]; n=0
    def sv(p,u,no,c): buf.extend(struct.pack("<8f4B",*map(float,p),*map(float,u),*map(float,no),*[max(0,min(255,int(x*255))) for x in c],255))
    for nom in noms:
        m=MOD[nom]; d0=n
        if isinstance(m,tuple):
            for tr,cs in m[1]:
                for p,c in zip(tr,cs): sv(p,uv("blanc",.5,.5),(0,1,0),c); n+=1
        else:
            for t_ in m.t:
                n+=3
                if isinstance(t_[0],str):
                    for k in range(3): sv(t_[1][k],t_[2][k],t_[3][k],t_[4][k])
                else:
                    for p,u in t_[:3]: sv(p,u,t_[3],t_[4])
        tab.append((nom,d0,n-d0))
    with open(R+"/romfs/"+fichier,"wb") as f:
        f.write(struct.pack("<II",len(tab),n))
        for nom,a,k in tab: f.write(struct.pack("<16sII",nom.encode(),a,k))
        f.write(buf)
    print(fichier,n//3,"triangles")
for k in("k_x",)+tuple(k for k in list(MOD) if k[:2]=="a_")+("dehors","cles_","montre_"): MOD.pop(k,None)
LIEUX={"m_maison.bin":["cuisine","assiette","pile","verre","couvert","bouteille","repas","tarte","restes"],"m_entree.bin":["dedans","battant","balancier","drap","lisiere"],"m_ciel.bin":["ciel"],"m_chapelle.bin":["nef","vitraux","clochet"],"m_sana.bin":["hall","hall_p","dort","dort_p","lit","lit_p","corps","corps_p","mtete"],"m_sous.bin":["sous","sous_p","exam","exam_p","assis_drap"],"m_hotel.bin":["recep","etage0","etage1","etage2","etage3","chambre","armoire","arporte","arported","chariot","cleasc","cabine","asporte","chf1","chf2","chf3"],
"m_foret.bin":["fo%d"%i for i in range(len(NB))]+["barriere","chapelle","portique","gcloche","marteau","porte_seule"]}
ecrit("m_personnages.bin",[k for k in MOD if not any(k in v for v in LIEUX.values())])
for f_,v in LIEUX.items(): ecrit(f_,v)
F_=lambda *a:"{"+",".join("%.3ff"%x for x in a)+"}"
open(R+"/source/genere.h","w").write("// Généré par outils/modeles.py — ne pas modifier\n#pragma once\nstatic const float TUV[][2]={"+",".join("{%.5ff,%.5ff}"%uv(t,0,0) for t in T)+"};\nenum{"+",".join("T_"+t.upper() for t in T)+"};\n#define TUVL %.5ff\n"%(30.8/256)
 +"static const float CHEM[][6]={"+",".join(F_(*c) for c in CHEMINS)+"};\nenum{NCHEM=%d,NBLOC=%d};\nstatic const float BLOC[][2]={"%(len(CHEMINS),len(NB))+",".join(F_(*c) for c in NB)+"};\nstatic const float MAIS[][3]={"+",".join(F_(*c) for c in MAISONS)+"};\n")
