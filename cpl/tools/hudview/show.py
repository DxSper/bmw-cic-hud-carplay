"""show.py messages.bin out.png: what the virtual head-up display (vhud.py) makes of the encoder's bytes."""
import sys
from PIL import Image, ImageDraw, ImageFont
from vhud import VHud
h = VHud(); h.feed(open(sys.argv[1], "rb").read()); S = 504; F = ImageFont.load_default(size=18)
im = Image.new("RGB", (max(2, len(h.shown)) * (S + 10) + 10, S + 280), (38, 38, 42)); d = ImageDraw.Draw(im)
im.paste(Image.open("testpic.png").resize((560, 210)), (10, 10))
d.text((590, 20), "VIRTUAL HUD (a model), not a photo of a car\nLeft: our test picture. Below: drawn from the 0x82 messages\n"
       "Protocol errors: %d   messages: %d" % (len(h.errors), h.msgs), font=F, fill=(255, 190, 60))
last = 0
for i, (t, p) in enumerate(h.shown):
    im.paste(p.resize((S, S), Image.NEAREST), (10 + i * (S + 10), 230))
    d.text((14 + i * (S + 10), 240 + S), "%.1f s at 7 KB/s" % (t - last), font=F, fill="white"); last = t
im.save(sys.argv[2]); print("protocol errors:", h.errors[:5], "shown at", [round(t, 2) for t, _ in h.shown])
sys.exit(bool(h.errors))
