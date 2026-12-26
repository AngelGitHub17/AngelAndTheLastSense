#!/usr/bin/env python3
"""Icône et bannière : une cloche sans battant, et celui qui attend dessous."""
import os
from PIL import Image,ImageDraw,ImageFont,ImageFilter
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def scene(w,h,cx,k):
    W,H=w*4,h*4; im=Image.new("RGB",(W,H),(10,15,22)); d=ImageDraw.Draw(im); X=lambda v:int(cx*W+v*H*k); Y=lambda v:int(H*.5+v*H*k)
    for i,x in enumerate((-1.9,-1.45,-1.0,-.62,.60,1.02,1.5,1.95)): c=(20,25,36) if i%2 else (15,19,28); d.polygon([(X(x-.07),0),(X(x+.05),0),(X(x+.10),H),(X(x-.13),H)],fill=c)
    g=Image.new("L",(W,H),0); ImageDraw.Draw(g).ellipse((X(-.55),Y(-.30),X(.55),Y(.75)),fill=150); im.paste(Image.new("RGB",(W,H),(232,150,70)),mask=g.filter(ImageFilter.GaussianBlur(H//9)).point(lambda v:int(v*.55))); d=ImageDraw.Draw(im)
    P=(150,154,164); S=(104,108,122); N=(9,8,14)                                       # l'Incomplet
    d.polygon([(X(-.27),H),(X(-.25),Y(.30)),(X(-.10),Y(.19)),(X(.10),Y(.19)),(X(.25),Y(.30)),(X(.27),H)],fill=P,outline=N,width=max(2,H//70)); d.rectangle((X(-.055),Y(.10),X(.055),Y(.22)),fill=S)
    d.ellipse((X(-.145),Y(-.22),X(.145),Y(.15)),fill=P,outline=N,width=max(2,H//70)); d.pieslice((X(-.135),Y(-.21),X(.135),Y(.14)),100,260,fill=S)
    for q in((( .03,-.20),(.07,-.10),(.045,-.03),(.10,.06)),((.07,-.10),(.12,-.07))): d.line([(X(a),Y(b)) for a,b in q],fill=(60,62,74),width=max(2,H//80))
    d.line((X(0),0,X(0),Y(-.52)),fill=(120,92,60),width=max(3,H//50))                  # la cloche, juste au-dessus de sa tête
    d.polygon([(X(-.05),Y(-.52)),(X(.05),Y(-.52)),(X(.10),Y(-.46)),(X(.125),Y(-.34)),(X(.19),Y(-.26)),(X(-.19),Y(-.26)),(X(-.125),Y(-.34)),(X(-.10),Y(-.46))],fill=(214,164,78),outline=N,width=max(2,H//80)); d.ellipse((X(-.19),Y(-.285),X(.19),Y(-.235)),fill=(16,12,12))
    return im.resize((w,h),Image.LANCZOS)
ic=scene(48,48,.5,.92); ImageDraw.Draw(ic).rectangle((0,0,47,47),outline=(214,170,96)); ic.convert("RGBA").save(R+"/gfx/icon.png")
b=scene(256,128,.20,.95); d=ImageDraw.Draw(b); C=R+"/gfx/cinzel.ttf"; t=lambda y,s,x,c,p=C:d.text((170,y),x,font=ImageFont.truetype(p,s),fill=c,anchor="mm")
t(40,34,"Angel",(238,92,104)); t(64,12,"and the",(236,228,212)); t(83,23,"Last Sense",(236,228,212)); t(107,16,"Un jeu de DidiKaria",(150,156,180),R+"/gfx/pixel.ttf"); b.convert("RGBA").save(R+"/cia/banniere.png")
