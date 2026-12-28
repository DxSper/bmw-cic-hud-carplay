"""Virtual HUD: a model of the cluster's drawing terminal (MOST FBlock 0x82), fed only with the CIC's bytes.
Rules from the documented protocol; the bus speed is the one measured on a car's control channel (about 7 KB/s, NBT).
Areas are made by name (200) and get the numbers BMW's navigation gets for them on other cars (NAMES), and are put into frames (22B).
Of the arrow area only the lines down to 76 show, as on an F30.
Pictures (C05): only areas 19 and 20 take them, 250 x 116, and only one way of packing: packing="rle32" (type 1) or "rle16" (type
0x83). As nbtevo-hud-sport saw it on an F30 with an M3's cluster (rle16) and as this CIC's navigation packs (rle32); which one
a CIC car's own cluster takes is unknown. The other type is counted in `refused` and changes nothing.
Not modelled / unknown: a real HUD's limit of items per area, its fonts, exact colours and places."""
import struct
from PIL import Image,ImageDraw
class VHud:
    ARROW=(4,5); SIZE=126; PICTURES=(19,20); W,H=250,116
    NAMES={"TopFrame3":(8,16),"Distance3":(1,17),"Unit3":(1,18),"1.JunctionView":(4,19),"2.JunctionView":(4,20)}   # kind, number
    # As photographed on an F30's windscreen (test card, 25 Dec 2026). Not seen, or below the visible part: grey here.
    INK={7:(255,255,255),8:(230,82,48),3:(227,81,34),**{c:(252,131,72) for c in (2,4,5,6,11)}}
    def __init__(s,rate=7000,packing="rle32"): s.packing=packing; s.bmp={}; s.parts={}; s.refused=0; s.pics=[]; s.signs=0; s.rate=rate; s.t=0.0; s.items={4:{},5:{}}; s.vis={}; s.text={}; s.col={}; s.errors=[]; s.shown=[]; s.msgs=0; s.made={}; s.bar={}; s.place={}; s.item={}
    def feed(s,data):
        i=0
        while i<len(data):
            n=struct.unpack_from(">H",data,i)[0]; assert n>=14,"bad length"; s.msg(data[i:i+n]); i+=n
    def msg(s,m):
        s.msgs+=1; s.t+=len(m)/s.rate
        if m[2]!=2 or m[3]!=(m[8:10]!=b"\x02\x00") or m[6]!=0x82 or m[10]!=6: s.errors.append("head"); return
        f=m[8]<<8|m[9]; a=m[12]<<8|m[13]; d=m[14:]
        if f==0x200:                              # the answer: the number to answer to, the new area
            kind,n=s.NAMES.get(d[3:-1].decode(),(0,0))
            if d[2]!=1 or d[-1]!=0 or d[0]!=kind: s.errors.append("name"); return
            s.made[n]=a; s.items[n]={}; s.vis[n]=False; return a,n
        elif f==0x22b:
            b,zero,kind=struct.unpack(">HBH",d); s.item[b]=a
            if zero or kind!=4: s.errors.append("frame item")
        elif f==0xc05: s.piece(a,d)
        elif f in (0x219,0x21c): pass
        elif f==0x220: s.items.get(a,{}).clear(); s.bmp.pop(a,None)
        elif f==0x204: s.vis[a]=bool(d[0])
        elif f==0x21b: s.col[a]=d[0]; d[0]<20 or s.errors.append("colour")
        elif f==0x227:                            # the countdown bar
            s.bar[a]=struct.unpack(">I",d[:4])[0]
            if len(d)!=5 or d[4]!=2 or s.bar[a]>255: s.errors.append("bar")
        elif f==0x210: s.text[a]=d[1:-2].decode("utf-16-be")
        elif f==0x20e:
            b=d[0]<<8|d[1]; s.vis[a]=False; s.vis[b]=True
            if b in s.ARROW: s.shown.append((s.t,s.picture()))
        elif f==0x21d:
            it,k,n=struct.unpack(">HBB",d[:4])
            if k not in(2,3) or len(d)!=4+4*n: s.errors.append("polygon"); return
            v=struct.unpack(">%dH"%(2*n),d[4:]); p=list(zip(v[::2],v[1::2]))
            if a in s.ARROW and max(v)>s.SIZE: s.errors.append("outside"); return
            s.items.setdefault(a,{})[it]=(p,s.col.get(a))
            s.signs+=a in s.PICTURES and bool(s.vis.get(a) and s.vis.get(s.item.get(a)) and not s.vis.get(1))   # seen there
        else: s.errors.append("function %x"%f)
    def piece(s,a,d):
        x,y,kind,i,n,one=struct.unpack(">HHBBBB",d[:8])
        if a not in s.PICTURES or x or y or not 1<=i<=n or one!=1 or len(d)>8+438: s.errors.append("picture"); return
        if kind!={"rle32":1,"rle16":0x83}[s.packing]: s.refused+=1; return
        if i==1: s.parts[a]=[]
        q=s.parts.get(a,[]); q.append(d[8:])
        if len(q)!=i: s.errors.append("piece missing"); return
        if i==n: s.bmp[a]=(s.rle32 if kind==1 else s.rle16)(b"".join(q)); s.pics.append((s.t,s.windscreen()))
    def rle32(s,d):
        px=[]; i=0; all=s.W*s.H
        while len(px)<all:
            n=d[i]&127; run=d[i]&128; i+=1
            for _ in range(1 if run else n): A,B,G,R=d[i:i+4]; i+=4; px+=[(R,G,B) if A else (0,0,0)]*(n if run else 1)
        if len(px)!=all or len(d)%8 or any(d[i:]): s.errors.append("rle32 %d"%len(px))
        im=Image.new("RGB",(s.W,s.H)); im.putdata(px[:all]); return im
    def rle16(s,d):
        w,h=struct.unpack(">HH",d[:4]); d=b"".join(d[k:k+4][::-1] for k in range(4,len(d),4)); W=(w+3)&~3; px=[]; i=0
        while len(px)<W*h:
            n=(d[i]&127)+1; run=d[i]&128; i+=1
            for _ in range(1 if run else n): px+=[d[i:i+2]]*(n if run else 1); i+=2
        if (w,h)!=(s.W,s.H) or len(px)!=W*h or any(d[i:]): s.errors.append("rle16 %d"%len(px))
        b=b"".join(px); b=b"".join(b[k:k+4][::-1] for k in range(0,len(b),4)); v=struct.unpack("<%dH"%(W*h),b)
        im=Image.new("RGB",(w,h)); im.putdata([tuple((c>>k&31)*255//31 for k in (10,5,0)) if c>>15 else (0,0,0) for y in range(h) for c in v[y*W:y*W+w]]); return im
    def windscreen(s,z=4):                        # a picture shows only if it and its frame do, and BMW's frame 1 does not cover it
        im=Image.new("RGB",(s.W,s.H))
        for a,b in s.bmp.items():
            if s.vis.get(a) and s.vis.get(s.item.get(a)) and not s.vis.get(1): im=b
        return im.resize((s.W*z,s.H*z),0)
    def picture(s,z=6):
        im=Image.new("RGB",(s.SIZE*z,s.SIZE*z)); D=ImageDraw.Draw(im)
        for a in s.ARROW:
            if s.vis.get(a):
                for p,c in s.items[a].values():
                    ink=s.INK.get(c,(90,90,90))
                    x=[q[0] for q in p]; y=[q[1] for q in p]
                    if len(p)==4 and len(set(x))==2 and len(set(y))==2: D.rectangle((min(x)*z,min(y)*z,max(x)*z-1,max(y)*z-1),fill=ink)
                    else: D.polygon([(u*z,v*z) for u,v in p],fill=ink)
        return im
