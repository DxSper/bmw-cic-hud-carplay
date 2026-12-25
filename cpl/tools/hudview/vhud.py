"""Virtual HUD: a model of the cluster's drawing terminal (MOST FBlock 0x82), fed only with the CIC's bytes.
Rules from the documented protocol; the bus speed is the one measured on a car's control channel (about 7 KB/s, NBT).
Areas can be made (200), put into places (22B) and removed (203) as on a cluster. Known of an F30's places: only the arrow's,
and of that only its lines down to 76. PLACES holds what was measured; what is drawn into another place is counted, not shown.
Not modelled / unknown: a real HUD's limit of items per area, its fonts, exact colours and places."""
import struct
from PIL import Image,ImageDraw
class VHud:
    ARROW=(4,5); SIZE=126; FIRST_FREE=40
    PLACES={4:(126,76)}                       # place: width and lines that show
    # As photographed on an F30's windscreen (test card, 25 Dec 2026). Not seen, or below the visible part: grey here.
    INK={7:(255,255,255),8:(230,82,48),3:(227,81,34),**{c:(252,131,72) for c in (2,4,5,6,11)}}
    def __init__(s,rate=7000): s.rate=rate; s.t=0.0; s.items={4:{},5:{}}; s.vis={}; s.text={}; s.col={}; s.errors=[]; s.shown=[]; s.msgs=0; s.made={}; s.place={}; s.unknown=set(); s.log=[]
    def feed(s,data):
        i=0
        while i<len(data):
            n=struct.unpack_from(">H",data,i)[0]; assert n>=14,"bad length"; s.msg(data[i:i+n]); i+=n
    def msg(s,m):
        s.msgs+=1; s.t+=len(m)/s.rate
        if m[2]!=2 or m[3]!=(m[8:10]!=b"\x02\x00") or m[6]!=0x82 or m[10]!=6: s.errors.append("head"); return
        f=m[8]<<8|m[9]; a=m[12]<<8|m[13]; d=m[14:]
        if f==0x200:                              # the answer: the number to answer to, the new area
            if d[2]!=1 or d[-1]!=0: s.errors.append("name"); return
            n=s.FIRST_FREE+len(s.made); s.made[n]=(d[0],d[3:-1].decode()); s.items[n]={}; s.vis[n]=False; return a,n
        elif f==0x203:
            if a not in s.made: s.errors.append("removes area %d, not made by us"%a); return
            for t in (s.items,s.vis,s.place): t.pop(a,None)
            del s.made[a]
        elif f==0x22b:
            b,one,p=struct.unpack(">HBH",d)
            if one!=1: s.errors.append("place")
            s.place[b]=p; p in s.PLACES or s.unknown.add(p); s.log.append((s.t,b,p))
        elif f in (0x219,0x21c): pass
        elif f==0x220: s.items.get(a,{}).clear()
        elif f==0x204: s.vis[a]=bool(d[0])
        elif f==0x21b: s.col[a]=d[0]; d[0]<20 or s.errors.append("colour")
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
        else: s.errors.append("function %x"%f)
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
