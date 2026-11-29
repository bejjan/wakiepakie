# Dithered weather skies for the Kompis face (600x600, pure 1-bit), with white clouds outlined in black.
import sys, math, random
from PIL import Image, ImageDraw, ImageFilter
O = sys.argv[1]
N = 600
BAYER = [[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]]
def sky(level):  # level/16 ink
    im = Image.new('L', (N,N), 255); px = im.load()
    for y in range(N):
        for x in range(N):
            if BAYER[y%4][x%4] < level: px[x,y] = 0
    return im
def blob(mask_draw, parts):
    for kind, *a in parts:
        if kind == 'c': cx, cy, r = a; mask_draw.ellipse([cx-r, cy-r, cx+r, cy+r], fill=255)
        if kind == 'r': mask_draw.rectangle(a, fill=255)
def stamp(img, parts, outline=4):
    m = Image.new('L', (N,N), 0); blob(ImageDraw.Draw(m), parts)
    inner = m.filter(ImageFilter.MinFilter(outline*2+1))
    img.paste(0, (0,0), m)         # outline colour first (whole shape black)
    img.paste(255, (0,0), inner)   # then white interior
def cloud(img, x, y, w):  # puffy cloud, x,y = left,bottom
    s = w/130
    parts = [('r', x+int(14*s), y-int(30*s), x+int(116*s), y), ('c', x+int(30*s), y-int(28*s), int(28*s)), ('c', x+int(62*s), y-int(44*s), int(36*s)), ('c', x+int(98*s), y-int(30*s), int(30*s))]
    stamp(img, parts)
def bank(img, bottom=96):  # cloud bank along the top: big uneven puffs
    xs = [-10, 52, 118, 176, 246, 312, 372, 440, 500, 566, 620]; rs = [40, 30, 44, 32, 40, 30, 46, 34, 42, 30, 40]
    parts = [('r', -10, -10, N+10, bottom-34)] + [('c', x, bottom-r, r) for x, r in zip(xs, rs)]
    stamp(img, parts)
def snowbank(img, top=486):
    parts = [('r', -10, top+20, N+10, N+10)] + [('c', x, top+30, 34 + (10 if (x//70)%2 else 0)) for x in range(0, N+70, 70)]
    stamp(img, parts)
def sun(img, cx, cy, r):
    d = ImageDraw.Draw(img)
    for i in range(8):
        t = i*math.pi/4; x0, y0 = cx+(r+10)*math.cos(t), cy+(r+10)*math.sin(t); x1, y1 = cx+(r+26)*math.cos(t), cy+(r+26)*math.sin(t)
        d.line([x0,y0,x1,y1], fill=0, width=9)
        for (px_, py_) in ((x0,y0),(x1,y1)): d.ellipse([px_-4,py_-4,px_+4,py_+4], fill=0)
    d.ellipse([cx-r-4, cy-r-4, cx+r+4, cy+r+4], fill=0); d.ellipse([cx-r, cy-r, cx+r, cy+r], fill=255)
def rain(img, pts):
    d = ImageDraw.Draw(img)
    for x, y in pts:
        d.line([x, y, x-7, y+24], fill=0, width=9)   # black halo
        d.line([x, y, x-7, y+24], fill=255, width=4)
        for (a, b) in ((x, y), (x-7, y+24)): d.ellipse([a-2, b-2, a+2, b+2], fill=255)
def flakes(img, pts):
    d = ImageDraw.Draw(img)
    for x, y, r in pts:
        r = r + 3; d.ellipse([x-r-2, y-r-2, x+r+2, y+r+2], fill=0); d.ellipse([x-r, y-r, x+r, y+r], fill=255)
# keep the top bar readable: white plate behind time/date isn't needed on light skies; darker skies use a cloud bank.
side = [(48,170),(96,250),(52,330),(110,410),(470,250),(530,170),(512,330),(468,410),(88,470),(520,470)]
# Sol
im = sky(2); sun(im, 500, 262, 38); cloud(im, 36, 440, 120); im.save(f'{O}/sky_sun.png')
# Moln
im = sky(4); bank(im, 140); cloud(im, 30, 300, 118); cloud(im, 452, 430, 118); cloud(im, 466, 318, 96); im.save(f'{O}/sky_clouds.png')
# Regn
im = sky(6); bank(im, 140)
rain(im, [(60,178),(110,190),(56,236),(118,282),(64,330),(112,376),(60,424),(540,200),(494,240),(548,286),(490,334),(544,380),(496,428),(200,462),(260,474),(340,470),(410,460)])
im.save(f'{O}/sky_rain.png')
# Snö
im = sky(6); bank(im, 140); snowbank(im, 482)
random.seed(4)
flakes(im, [(56,182,5),(118,196,4),(50,250,6),(114,300,4),(62,356,5),(120,410,4),(546,206,6),(494,258,4),(550,312,5),(488,368,4),(542,420,6),(200,456,4),(410,452,5),(30,214,3),(574,262,3)])
im.save(f'{O}/sky_snow.png')
# previews
s = Image.new('L', (4*610, 600), 128)
for i, n in enumerate(['sun','clouds','rain','snow']): s.paste(Image.open(f'{O}/sky_{n}.png'), (i*610, 0))
s.save(f'{O}/skies.png'); print('ok')
