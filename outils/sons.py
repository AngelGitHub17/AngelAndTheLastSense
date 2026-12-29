#!/usr/bin/env python3
"""Ambiances et bruitages originaux de « Personne », synthétisés de zéro. PCM16, 22050 Hz."""
import numpy as np, os
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); F=22050; rng=np.random.RandomState(3)
def f(n): return 440*2**((n-69)/12)
def boucle(L,evts,rev=2.6,mix=.28):
    N=int(L*F); b=np.zeros((2,N))
    for t,s,pan in evts:
        i=(int(t*F)+np.arange(len(s)))%N; np.add.at(b[0],i,s*np.sqrt(1-pan)); np.add.at(b[1],i,s*np.sqrt(pan))
    n=int(rev*F); out=[]
    for c in b:
        ir=rng.randn(n)*np.exp(-np.arange(n)/F*3.2/rev*2); ir=np.convolve(ir,np.ones(6)/6,'same'); ir/=np.sqrt((ir**2).sum())
        w=np.fft.irfft(np.fft.rfft(c)*np.fft.rfft(ir,N),N); out.append(c*(1-mix)+w*mix)
    return np.array(out)
def ecrit(nom,b,niv=.85):
    b=b/np.abs(b).max()*niv; (b.T*32767).astype('<i2').tofile(f"{R}/romfs/{nom}.raw")
def piano(n,d,v):
    d2=min(5,d+2.2); t=np.arange(int(d2*F))/F; fr=f(n); s=np.zeros_like(t)
    for k in range(1,12):
        fk=fr*k*np.sqrt(1+.0004*k*k)
        if fk>9500: break
        s+=np.sin(2*np.pi*fk*t+k)*(v**(.35*k))/k**1.15*np.exp(-t*(.55+.33*k)*(fr/220)**.45)
    e=np.minimum(1,t/.004)*np.where(t>d,np.exp(-(t-d)*3.5),1); m=int(.02*F); s[:m]+=rng.randn(m)*.03*v*np.linspace(1,0,m)
    return s*e*v
def cordes(n,d,v,att=.9):
    t=np.arange(int((d+1.2)*F))/F; s=np.zeros_like(t)
    for det in(-.12,.02,.13):
        fr=f(n+det*.5); vib=.0035*np.sin(2*np.pi*(5.1+det)*t)/5.1*fr
        for k in range(1,9):
            if fr*k>7000: break
            s+=np.sin(2*np.pi*(fr*k*t+vib*k)+k*det*9)/k**1.5
    return s*np.minimum(1,t/att)*np.where(t>d,np.maximum(0,1-(t-d)/1.2),1)*v
# --- jeu : ambiance de la maison (32 s)
L=32; N=L*F; t=np.arange(N)/F; X=np.fft.rfft
def bruit_bande(f0,f1,seed):
    r=np.random.RandomState(seed); S=X(r.randn(N)); q=np.fft.rfftfreq(N,1/F); S*=np.exp(-((np.log(q+1)-np.log((f0*f1)**.5))/(np.log(f1/f0)/2))**2); s=np.fft.irfft(S,N); return s/s.std()
def lfo(k,p=0): return .5+.5*np.sin(2*np.pi*k*t/L+p)
def q(fr): return round(fr*L)/L
# maison : souffle grave, bois qui travaille
m=np.zeros((2,N))
for c in(0,1):
    m[c]=bruit_bande(60,170,30+c)*(.35+.4*lfo(2,c))+bruit_bande(300,620,40+c)*lfo(3,c+1)**2*.10
    for n,a in((33,.55),(40,.20),(45,.10)):
        fr=q(f(n)+.2*c); m[c]+=a*sum(np.sin(2*np.pi*fr*k*t+k+c)/k**1.7 for k in range(1,6))*(.5+.5*lfo(1,n))
def craque(v,s):
    r=np.random.RandomState(s); u=np.arange(int(.5*F))/F; o=np.zeros_like(u)
    for _ in range(9): i=int(r.uniform(0,.4)*F); k=np.arange(int(.05*F))/F; e=min(len(o)-i,len(k)); o[i:i+e]+=(np.sin(2*np.pi*r.uniform(180,520)*k)*np.exp(-k*90))[:e]*r.uniform(.3,1)
    return o*v
ecrit("maison",m*.5+boucle(L,[(5.2,craque(.7,1),.2),(14.6,craque(.5,2),.8),(26.1,craque(.8,3),.4)],2.6,.45)[:,:N],.62)
# la forêt : le vent, les cordes qui grincent, aucune cloche
m=np.array([bruit_bande(180,900,50+c)*(.25+.75*lfo(2,c*.7)**2)*.55+bruit_bande(1400,4200,54+c)*(.1+.9*lfo(3,1+c)**3)*.16+bruit_bande(38,90,60+c)*.55 for c in(0,1)])
for n,a in((26,.30),(27,.13)): m+=a*np.sin(2*np.pi*q(f(n))*t)*(.4+.6*lfo(1,n))
def grince(v,s,fr):
    r=np.random.RandomState(s); u=np.arange(int(1.5*F))/F; w=2*np.pi*np.cumsum(fr+fr*.22*np.sin(2*np.pi*.6*u+s))/F; return np.clip(np.sin(w*.12),0,1)**4*np.sin(w)*np.sin(np.pi*u/1.5)**2*v
ecrit("foret",m*.6+boucle(L,[(3.1,grince(.8,1,310),.15),(9.4,grince(.5,2,260),.8),(16.8,grince(.9,3,350),.35),(22.2,grince(.5,4,280),.65),(28.7,grince(.7,5,240),.1)],3.2,.5)[:,:N],.55)
def T_(d): return np.arange(int(d*F))/F
def sfx(nom,s,v=.9): s=s/np.abs(s).max()*v; (np.append(s*np.minimum(1,np.arange(len(s))[::-1]/60),0)*32767).astype('<i2').tofile(f"{R}/romfs/{nom}.raw")
def filtre(s,a):
    o=np.zeros_like(s); y=0.
    for i,x in enumerate(s): y+=a[i]*(x-y); o[i]=y
    return o
def tinte(t0,fr,v,n): k=np.maximum(0,n-t0); return sum(np.sin(2*np.pi*fr*p*k)/j for j,p in enumerate((1,2.32,4.25,6.6),1))*np.exp(-k*17)*(n>=t0)*v
t=T_(1.7); sfx("s_cles",sum(tinte(rng.uniform(0,1.15)**1.2,rng.uniform(2300,4600),rng.uniform(.2,1),t) for _ in range(22)),.5)
t=T_(2.6); e=np.sin(np.pi*np.clip(t/2.5,0,1))**.7; ph=2*np.pi*np.cumsum(190+70*np.sin(2*np.pi*.55*t)+34*np.sin(2*np.pi*2.3*t))/F
g=np.clip(np.sin(2*np.pi*np.cumsum(26+16*np.sin(2*np.pi*.6*t+1))/F),0,1)**3; sfx("s_grince",(np.sign(np.sin(ph))*.4+np.sin(2.7*ph)*.6)*g*e+filtre(rng.randn(len(t)),.08+0*t)*e*.35,.6)
t=T_(1.1); sfx("s_claque",np.sin(2*np.pi*(62*t-14*t*t))*np.exp(-t*7)+filtre(rng.randn(len(t)),.10+.4*np.exp(-t*50))*np.exp(-t*10)*2+.3*tinte(.09,900,1,t),.95)
t=T_(4.2); sfx("s_tonnerre",filtre(rng.randn(len(t)),.018+.10*np.exp(-t*3))*np.minimum(1,t/.06)*np.exp(-t*.9)*(1+.6*np.sin(2*np.pi*(1.7*t+.5*np.sin(5*t)))),.8)
for n_,fr in(("s_tic",1500),("s_tac",1180)): t=T_(.09); sfx(n_,(np.sin(2*np.pi*fr*t)+.6*np.sin(2*np.pi*fr*2.7*t))*np.exp(-t*85)+np.sin(2*np.pi*210*t)*np.exp(-t*50)*.6,.5)
t=T_(.13); sfx("s_pierre",filtre(rng.randn(len(t)),.42+0*t)*np.exp(-t*34)+np.sin(2*np.pi*95*t)*np.exp(-t*40)*.6,.36)
t=T_(.16); sfx("s_bois",np.sin(2*np.pi*(118*t-90*t*t))*np.exp(-t*30)+filtre(rng.randn(len(t)),.16+0*t)*np.exp(-t*42)*1.4,.42)
t=T_(.75); sfx("s_focus",np.sin(2*np.pi*np.cumsum(np.where(t<.32,1500+2600*t,2330-900*(t-.32)))/F)*.22*np.exp(-((t-.32)/.22)**2)+np.sign(np.sin(2*np.pi*74*t))*.12*(t<.6)*np.sin(np.pi*np.clip(t/.6,0,1))+sum(tinte(x,3300,.35,t) for x in(.02,.62)),.42)
t=T_(.05); sfx("s_bip",np.sin(2*np.pi*430*t)*np.exp(-t*60),.20)
def cloche(n,d): t=T_(d); return sum(a*np.sin(2*np.pi*f(n)*k*t)*np.exp(-t*(1.2+k*.9)/d*1.6) for k,a in((.5,.5),(1,1),(1.19,.55),(1.5,.35),(2,.6),(2.74,.3),(4.1,.15)))*np.minimum(1,t/.002)
sfx("s_cloche",cloche(50,3.4),.7)
# la comptine que Blue fredonne sans s'en rendre compte (mélodie originale, 3 temps, la mineur)
MEL=[(69,1),(72,1),(71,1),(69,2),(64,1),(65,1),(69,1),(68,1),(69,3),(69,1),(72,1),(76,1),(74,2),(72,1),(71,1),(68,1),(71,1),(69,3)]
o=np.zeros(int((sum(d for _,d in MEL)*.42+1)*F)); p=0
for n,d in MEL:
    k=np.arange(int((d*.42+.10)*F))/F; fr=f(n-12); fz=fr*(1+.006*np.sin(2*np.pi*5.2*k)*np.minimum(1,k/.3)-.03*np.exp(-k*28)); w=2*np.pi*np.cumsum(fz)/F
    s=(np.sin(w)+.34*np.sin(2*w)+.13*np.sin(3*w)+.04*np.sin(4*w)+.02*rng.randn(len(k)))*np.minimum(1,k/.05)*np.minimum(1,(k[-1]-k)/.09); i=int(p*F); o[i:i+len(s)]+=s*(.8+.2*(d>1)); p+=d*.42
sfx("s_comptine",o,.5)
# --- scènes 3 et 4 : la cuisine, la clé, la cave
def pose(s,t0,o,v=1.): i=int(t0*F); e=min(len(o)-i,len(s)); o[i:i+e]+=s[:e]*v
def porcel(fr,v,d=.7): t=T_(d); return v*sum(np.sin(2*np.pi*fr*k*t)*np.exp(-t*(9+5*k))/k for k in(1,1.52,2.61,3.9))
o=np.zeros(int(2.0*F)); [pose(porcel(fr,v),t0,o) for t0,fr,v in((0,1900,1),(.11,2140,.6),(.19,1980,.4),(.25,2210,.25))]; [pose(tinte(0,fr,v,T_(.4)),t0,o) for t0,fr,v in((0,3900,.5),(.12,4300,.35),(.20,3700,.25))]; sfx("s_porcelaine",o,.6)
o=np.zeros(int(1.5*F)); pose(porcel(1700,.35),.05,o); [pose(tinte(0,fr,v,T_(.4)),t0,o) for t0,fr,v in((.0,3600,.6),(.16,4200,.8),(.34,3900,.5),(.5,4500,.3))]; sfx("s_prend",o,.5)
o=np.zeros(int(1.4*F)); [pose(tinte(0,fr,v,T_(.5)),t0,o) for t0,fr,v in((0,3300,.6),(.30,2700,1),(.42,3500,.6),(.55,3300,.35),(.70,3250,.2))]; sfx("s_accroche",o,.5)
t=T_(3.4); g=np.clip(np.sin(2*np.pi*np.cumsum(15+7*np.sin(2*np.pi*.31*t)+3*np.sin(2*np.pi*1.1*t))/F),0,1)**2; e=np.where((t<1.3)|((t>1.75)&(t<3.1)),1,0.); e=filtre(e,.004+0*t); w=2*np.pi*np.cumsum(150+40*np.sin(2*np.pi*.45*t+1))/F
sfx("s_chaise",(filtre(rng.randn(len(t)),.12+0*t)*1.4+np.sin(w)*.5+.4*np.sign(np.sin(1.98*w)))*g*e,.62)
def bande(s,fc,q):                                                             # résonateur à fréquence mobile
    o=np.zeros_like(s); a=b=0.
    for i,x in enumerate(s): w0=2*np.sin(np.pi*fc[i]/F); a+=w0*b; h=x-a-q*b; b+=w0*h; o[i]=b
    return o
SY=[(.00,.34,760,1250),(.50,.13,420,1500),(.64,.20,600,950),(.90,.20,330,800),(1.10,.20,680,1300),(1.31,.16,420,1900),(1.48,.42,560,1800)]      # « Là, je m'en souviendrai »
t=T_(2.4); e=np.zeros_like(t); f1=np.full_like(t,600.); f2=np.full_like(t,1300.)
for t0,d,a,b in SY: k=(t>=t0)&(t<t0+d); e[k]+=np.sin(np.pi*(t[k]-t0)/d)**.6; f1[t>=t0]=a; f2[t>=t0]=b
f1,f2=filtre(f1-600,.004+0*t)+600,filtre(f2-1300,.004+0*t)+1300; src=(rng.randn(len(t))*.7+np.sign(np.sin(2*np.pi*np.cumsum(98-9*t)/F))*.10)*e; sfx("s_murmure",bande(src,f1,.16)+.7*bande(src,f2,.14)+.25*bande(src,0*t+2700,.2),.5)
t=T_(.55); sfx("s_goupille",(np.sin(2*np.pi*880*t)+.5*np.sin(2*np.pi*880*2.76*t)*np.exp(-t*14)+.25*np.sin(2*np.pi*880*5.4*t)*np.exp(-t*30))*np.exp(-t*8)*np.minimum(1,t/.001)+rng.randn(len(t))*np.exp(-t*260)*.4,.5)
o=np.zeros(int(.9*F)); [pose(np.sin(2*np.pi*fr*T_(.25))*np.exp(-T_(.25)*38)+filtre(rng.randn(int(.25*F)),.4+0*T_(.25))*np.exp(-T_(.25)*60),t0,o,v) for t0,fr,v in((0,420,.6),(.16,260,1),(.21,150,1),(.48,330,.4))]; sfx("s_ouvre",o,.7)
t=T_(.62); sfx("s_crayon",filtre(rng.randn(len(t)),.55+0*t)*np.clip(np.sin(2*np.pi*6.4*t+.6*np.sin(17*t)),0,1)**.7*np.minimum(1,(t[-1]-t)/.08),.16)
o=np.zeros(int(1.0*F)); [pose(porcel(fr,v,.4),t0,o) for t0,fr,v in((0,1300,1),(.13,1420,.8),(.27,1360,.7),(.40,1500,.6))]; sfx("s_vaisselle",o,.4)
o=np.zeros(int(.8*F)); [pose(porcel(fr,v,.5),t0,o) for t0,fr,v in((0,2500,.8),(.09,2850,.5))]; sfx("s_verre",o,.35)
# --- scènes 5 à 7 : la photo, le dîner, le noir
t=T_(2.3); a=np.where(t<.95,np.sin(np.pi*np.clip(t/.95,0,1))**1.4*.7,0)+np.where(t>1.12,np.sin(np.pi*np.clip((t-1.12)/1.15,0,1)**.7),0); fc=np.where(t<1.05,900+500*t,1250-420*(t-1.05)); n_=rng.randn(len(t))
sfx("s_souffle",(bande(n_*a,fc,.55)+.35*bande(n_*a,fc*2.1,.4))*np.minimum(1,t/.05),.5)
SB=[(.02,.34,480,900,1),(.36,.16,330,1100,.25),(.50,.62,560,1050,1)]             # « Bonsoir », une voix sans souffle
t=T_(1.9); e=np.zeros_like(t); f1=np.full_like(t,460.); f2=np.full_like(t,900.)
for t0,d,a,b,v in SB: k=(t>=t0)&(t<t0+d); e[k]+=np.sin(np.pi*(t[k]-t0)/d)**.55*v; f1[t>=t0]=a; f2[t>=t0]=b
e=filtre(e,.01+0*t); f1,f2=filtre(f1-460,.003+0*t)+460,filtre(f2-900,.003+0*t)+900; fr=104-13*t+1.6*np.sin(2*np.pi*4.3*t); w=2*np.pi*np.cumsum(fr)/F
g=sum(np.sin(k*w+.3*k*k)/k**.8 for k in range(1,28)); g=g+.8*sum(np.sin(k*w*1.012+k)/k**.8 for k in range(1,28))+rng.randn(len(t))*.5
v=bande(g*e,f1,.13)+.55*bande(g*e,f2,.12)+.16*bande(g*e,0*t+2450,.16); r=np.zeros(len(v)+int(.5*F)); r[:len(v)]+=v
for d_,k_ in((.031,.35),(.067,.28),(.121,.2),(.19,.13)): i=int(d_*F); r[i:i+len(v)]+=v*k_
sfx("s_voix",r,.75)
t=T_(.32); sfx("s_declic",filtre(rng.randn(len(t)),.6+0*t)*(np.exp(-t*150)+.8*np.exp(-np.maximum(0,t-.085)*120)*(t>.085))+.3*np.sin(2*np.pi*640*t)*np.exp(-t*70),.6)
t=T_(1.3); g=np.where(np.sin(2*np.pi*7*t+4*np.sin(2*np.pi*2.3*t))>.1,1,.12); sfx("s_ampoule",(np.sign(np.sin(2*np.pi*100*t))*.5+np.sin(2*np.pi*300*t)*.4+rng.randn(len(t))*.35)*g*np.minimum(1,(t[-1]-t)/.2),.28)
t=T_(1.6); sfx("s_coupure",np.sin(2*np.pi*np.cumsum(120*np.exp(-t*1.6)+18)/F)*np.exp(-t*2.4)+filtre(rng.randn(len(t)),.5+0*t)*np.exp(-t*70),.8)

# --- Last Sense : l'Incomplet, la forêt, la cloche
t=T_(.42); sfx("s_pas",np.sin(2*np.pi*(70*t-48*t*t))*np.exp(-t*13)+filtre(rng.randn(len(t)),.07+0*t)*np.exp(-t*20)*2.6+filtre(rng.randn(len(t)),.4+0*t)*np.exp(-np.maximum(0,t-.05)*60)*(t>.05)*.25,.8)
t=T_(.8); sfx("s_choc",np.sin(2*np.pi*(98*t-60*t*t))*np.exp(-t*10)+filtre(rng.randn(len(t)),.12+0*t)*np.exp(-t*24)*2.4+.25*np.sin(2*np.pi*233*t)*np.exp(-t*16),.9)
t=T_(.62); sfx("s_coeur",np.sin(2*np.pi*52*t)*np.exp(-t*22)+.7*np.sin(2*np.pi*46*np.maximum(0,t-.21))*np.exp(-np.maximum(0,t-.21)*20)*(t>.21),.85)
t=T_(6.5); sfx("s_gcloche",sum(a*np.sin(2*np.pi*f(38)*k*t+k)*np.exp(-t*d) for k,a,d in((.5,.75,.32),(1,1,.5),(1.003,.5,.5),(1.19,.6,.7),(1.5,.35,.9),(2,.7,1.0),(2.51,.3,1.6),(2.99,.25,2.0),(4.1,.22,3.0),(5.4,.12,5)))*np.minimum(1,t/.002)+rng.randn(len(t))*np.exp(-t*70)*.8,.92)
t=T_(1.3); w=2*np.pi*np.cumsum(210+60*np.sin(2*np.pi*.7*t))/F; sfx("s_corde",(np.clip(np.sin(w*.16),0,1)**3*np.sin(w)+filtre(rng.randn(len(t)),.25+0*t)*.5*np.clip(np.sin(w*.16),0,1))*np.sin(np.pi*t/1.3)**.6,.4)
def cri(sy,fr0,T,seed,sourd):                                                  # des gens derrière une porte
    r=np.random.RandomState(seed); t=T_(T); e=np.zeros_like(t); f1=np.full_like(t,600.); f2=np.full_like(t,1300.)
    for t0,d,a,b,v in sy: k=(t>=t0)&(t<t0+d); e[k]+=np.sin(np.pi*(t[k]-t0)/d)**.5*v; f1[t>=t0]=a; f2[t>=t0]=b
    f1,f2=filtre(f1-600,.004+0*t)+600,filtre(f2-1300,.004+0*t)+1300; w=2*np.pi*np.cumsum(fr0*(1+.12*e+.012*np.sin(2*np.pi*5.5*t)))/F; g=sum(np.sin(k*w)/k**.7 for k in range(1,24))+r.randn(len(t))*.6
    v=bande(g*e,f1,.16)+.6*bande(g*e,f2,.15); return filtre(v,sourd+0*t)
V1=[(.0,.35,620,1200,.35),(.45,.3,420,1700,.4),(1.0,.4,700,1250,.6),(1.6,.5,560,1000,.9),(2.3,.6,750,1300,1.2),(3.1,.8,800,1350,1.6)]; V2=[(.25,.4,500,1500,.3),(.9,.35,640,1150,.5),(1.4,.45,420,1800,.7),(2.0,.6,720,1200,1.1),(2.8,1.0,780,1400,1.6)]
a,b=cri(V1,128,4.2,1,.13),cri(V2,205,4.2,2,.13); r=np.zeros(len(a)+int(.6*F)); r[:len(a)]+=a+.8*b
for d_,k_ in((.05,.4),(.11,.3),(.19,.22)): i=int(d_*F); r[i:i+len(a)]+=(a+b)*k_
sfx("s_cris",r,.6)
t=T_(2.6); sfx("s_prise",np.sin(2*np.pi*np.cumsum(64*np.exp(-t*.9)+22)/F)*np.exp(-t*1.1)+.16*np.sin(2*np.pi*3120*t)*np.minimum(1,t/.5)*np.exp(-np.maximum(0,t-1.2)*2.2)+filtre(rng.randn(len(t)),.03+0*t)*np.exp(-t*1.6)*3,.85)
t=T_(1.4); sfx("s_feuilles",filtre(rng.randn(len(t)),.5+0*t)*np.clip(np.sin(2*np.pi*3.1*t+2*np.sin(5*t)),0,1)**1.4*np.sin(np.pi*t/1.4),.4)
t=T_(5.0); e=np.minimum(1,t/1.2)*np.exp(-np.maximum(0,t-3.2)*1.6); sfx("s_deplace",(filtre(rng.randn(len(t)),.05+0*t)*2.2+sum(np.sin(2*np.pi*np.cumsum(fr*(1+.05*np.sin(2*np.pi*.4*t+fr)))/F)*.3 for fr in(41,58,87)))*e+sum(craque_ for craque_ in [0*t]),.8)
t=T_(.9); sfx("s_oeil",(np.sin(2*np.pi*np.cumsum(420+900*np.clip(t/.25,0,1))/F)*.25+np.sign(np.sin(2*np.pi*61*t))*.07)*np.minimum(1,t/.01)*np.exp(-t*4.5),.35)

# --- la chapelle : l'air derrière la porte, les quatre petites cloches, et ce qui reste quand on n'entend plus rien
o=np.zeros(int(6.2*F)); p=.15
for n,d in MEL[:5]:
    k=np.arange(int((d*.55+.16)*F))/F; fr=f(n-12); fz=fr*(1+.007*np.sin(2*np.pi*4.9*k)*np.minimum(1,k/.3)-.03*np.exp(-k*22)); w=2*np.pi*np.cumsum(fz)/F
    pose((np.sin(w)+.30*np.sin(2*w)+.10*np.sin(3*w)+.03*rng.randn(len(k)))*np.minimum(1,k/.06)*np.minimum(1,(k[-1]-k)/.14),p,o); p+=d*.55
r=o.copy()
for d_,k_ in((.13,.42),(.29,.30),(.47,.20),(.71,.12)): i=int(d_*F); r[i:]+=o[:-i]*k_
sfx("s_fredon",filtre(r,.32+0*r),.75)
sfx("s_note",cloche(69,2.4),.62)
t=T_(5.); sfx("s_siffle",(np.sin(2*np.pi*3140*t)+.5*np.sin(2*np.pi*3171*t))*np.minimum(1,t/.02)*np.exp(-t*.9),.30)

# --- le sanatorium : ils murmurent dans leur sommeil (boucle de 9 s), et le lit qu'on pousse
Lm=9; nm=Lm*F; mg=np.zeros(nm); md=np.zeros(nm); rm=np.random.RandomState(1906); VO=((560,1050),(330,1500),(480,900),(620,1500),(300,2000),(700,1200))
for qui in range(11):
    pan=rm.rand(); fo=rm.uniform(.35,1.); hau=rm.uniform(.86,1.2); p=rm.uniform(0,1)
    while p<Lm:
        for _ in range(rm.randint(3,8)):                                       # une phrase : des syllabes soufflées
            d=rm.uniform(.10,.21); k=np.arange(int(d*F)); e=np.sin(np.pi*k/len(k))**.8; a,b_=VO[rm.randint(len(VO))]; src=rm.randn(len(k))*e
            sy=bande(src,0*k+a*hau,.16)+.8*bande(src,0*k+b_*hau,.13)+.10*src; sy=sy/np.abs(sy).max()*fo*rm.uniform(.5,1); i=(int(p*F)+k)%nm; mg[i]+=sy*(1-pan)**.5; md[i]+=sy*pan**.5; p+=d*rm.uniform(.8,1.1)
        p+=rm.uniform(.25,1.3)
mm=max(np.abs(mg).max(),np.abs(md).max()); (np.stack([mg,md],1)/mm*.85*32767).astype('<i2').tofile(R+"/romfs/murmure.raw")
t=T_(.62); fz=210+70*np.sin(2*np.pi*3.1*t)+40*t; w=2*np.pi*np.cumsum(fz)/F
sfx("s_roule",(sum(np.sin(w*k)/k**.8 for k in(1,2.03,3.1,5.2))*(.5+.5*np.sin(2*np.pi*31*t))*.55+filtre(rng.randn(len(t)),.10+0*t)*1.5)*np.sin(np.pi*t/t[-1])**.5,.55)
# --- le grand hôtel : une valse originale sur un vieux disque (boucle de 21,6 s), l'ascenseur, la sonnette, le saut d'Elior
MES=1.35; ev=[]; ACC=((38,(57,62,65)),(38,(57,62,65)),(43,(58,62,67)),(43,(58,62,67)),(45,(57,61,64)),(45,(57,61,67)),(38,(57,62,65)),(38,(57,60,65)),(43,(58,62,67)),(36,(58,60,64)),(41,(57,60,65)),(34,(58,62,65)),(40,(55,58,62)),(45,(57,61,64)),(38,(57,62,65)),(45,(57,61,67)))
for i,(b_,ac_) in enumerate(ACC):
    ev.append((i*MES,piano(b_,.7,.55),.45)); [ev.append((i*MES+MES/3*k+.012*k,piano(n,.30,.20),.55)) for k in(1,2) for n in ac_]
VAL=((0,2,74),(2,1,77),(3,3,76),(6,2,70),(8,1,74),(9,3,72.),(12,1,69),(13,1,73),(14,1,76),(15,2,79),(17,1,77),(18,3,77),(21,3,74),(24,2,79),(26,1,82),(27,2,76),(29,1,79),(30,3,77),(33,2,74),(35,1,70),(36,1,79),(37,1,77),(38,1,76),(39,2,73),(41,1,76),(42,4.5,74))
for t0,d,n in VAL: ev.append((t0*MES/3,cordes(int(n),d*MES/3*.86,.30,.10),.4)); ev.append((t0*MES/3,piano(int(n)+12,d*MES/3,.16),.6))
vb=boucle(16*MES,ev,1.8,.30); nv=vb.shape[1]; tv=np.arange(nv)/F; pos=(np.arange(nv)+.0009*F*np.sin(2*np.pi*tv*28/(16*MES))+.0022*F*np.sin(2*np.pi*tv*9/(16*MES)))%nv
vb=np.array([np.interp(pos,np.arange(nv+1),np.append(c,c[0])) for c in vb]).mean(0); S_=np.fft.rfft(vb); q_=np.fft.rfftfreq(nv,1/F); S_*=1/(1+(260/(q_+1))**4)/(1+(q_/2300)**4); vb=np.fft.irfft(S_,nv); vb/=np.abs(vb).max()
rk=np.random.RandomState(78); cr=np.zeros(nv)
for _ in range(210): i=rk.randint(nv-60); cr[i:i+40]+=rk.randn(40)*np.exp(-np.arange(40)/7)*rk.uniform(.05,.45)
cr+=.012*rk.randn(nv); (np.stack([vb*.8+cr*.22,vb*.8+cr*.22],1)*.8*32767).astype('<i2').tofile(R+"/romfs/valse.raw")
t=T_(1.9); sfx("s_ding",sum(a*np.sin(2*np.pi*1174.7*k*t)*np.exp(-t*d) for k,a,d in((1,1,2.2),(2.0,.35,3.4),(2.76,.30,5),(5.4,.12,9)))*np.minimum(1,t/.002),.5)
t=T_(2.2); sfx("s_sonnette",sum(a*np.sin(2*np.pi*2093*k*t)*np.exp(-t*d) for k,a,d in((1,1,3.2),(1.006,.6,3.0),(2.32,.35,6),(3.9,.15,10)))*np.minimum(1,t/.001)+rng.randn(len(t))*.3*np.exp(-t*260),.5)
t=T_(4.6); e=np.minimum(1,t/.5)*np.minimum(1,(t[-1]-t)/.7); sfx("s_ascenseur",(sum(a*np.sin(2*np.pi*fr*t+2*np.sin(2*np.pi*.9*t)) for fr,a in((49,1),(98,.5),(147,.35),(196,.16)))+filtre(rng.randn(len(t)),.10+0*t)*1.2+.5*(np.sin(2*np.pi*2.6*t)>.97)*rng.randn(len(t)))*e,.62)
t=T_(.75); e=np.where(t<.16,(t/.16)**2,np.exp(-(t-.16)*7)); sfx("s_saut",bande(rng.randn(len(t))*e,np.where(t<.16,500+9000*t,1900*np.exp(-(t-.16)*4)+160),.35)+.5*np.sin(2*np.pi*np.cumsum(np.where(t<.16,60,92*np.exp(-(t-.16)*5)+30))/F)*np.exp(-np.maximum(0,t-.16)*6)*(t>.16)*np.abs(1),.75)
t=T_(.7); w=2*np.pi*np.cumsum(150+55*np.sin(2*np.pi*1.4*t))/F; sfx("s_armoire",np.clip(np.sin(w*.21),0,1)**3*np.sin(w)*np.sin(np.pi*t/.7)**.8*.7+np.sin(2*np.pi*84*np.maximum(0,t-.52))*np.exp(-np.maximum(0,t-.52)*24)*(t>.52),.5)
for n in "accroche chaise cles crayon declic murmure porcelaine prend souffle tonnerre voix".split(): os.remove(f"{R}/romfs/s_{n}.raw")      # restes de Stolen Voices, inutilisés ici
