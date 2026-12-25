"""Draws our own navigation-like test picture (no Apple or other artwork): testpic.png and testpic.uyvy (1280x480)."""
from PIL import Image, ImageDraw, ImageFont
W, H = 1280, 480
im = Image.new("RGB", (W, H), (28, 32, 40)); d = ImageDraw.Draw(im)
def font(n):
    return ImageFont.load_default(size=n)
for p in ([(120, 90), (800, 150)], [(120, 330), (790, 260)], [(260, 0), (330, 480)], [(640, 0), (560, 480)]):
    d.line(p, fill=(92, 98, 110), width=16)
d.line([(440, 480), (440, 300), (470, 220), (610, 190), (640, 0)], fill=(70, 150, 255), width=20, joint="curve")
d.polygon([(440, 350), (412, 420), (440, 402), (468, 420)], fill=(255, 255, 255))
d.ellipse((150, 370, 230, 450), fill=(255, 255, 255), outline=(225, 30, 35), width=12)
d.text((190, 410), "80", font=font(36), fill=(20, 20, 20), anchor="mm")
d.rounded_rectangle((805, 14, 1266, 236), 22, fill=(48, 54, 66))
d.line([(860, 200), (860, 110), (930, 110)], fill=(255, 255, 255), width=20)
d.polygon([(925, 72), (978, 110), (925, 148)], fill=(255, 255, 255))
d.text((1010, 38), "350 m", font=font(84), fill=(255, 255, 255))
d.text((1010, 146), "Station Rd", font=font(48), fill=(235, 235, 235))
im.save("testpic.png")
y, u, v = (c.tobytes() for c in im.convert("YCbCr").split())
b = bytearray(W * H * 2); b[1::2] = y; b[0::4] = u[0::2]; b[2::4] = v[0::2]
open("testpic.uyvy", "wb").write(b)
