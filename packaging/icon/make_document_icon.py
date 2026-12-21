# Draws the icon of Raumklang project files (.raumklang) for macOS:
#   python3 packaging/icon/make_document_icon.py packaging/icon/icon.png packaging/icon/document
# writes document.icns, which app/CMakeLists.txt copies into the app bundle.
# A page with a folded corner, like the document icons of macOS, with the app icon on it.
import sys
from PIL import Image, ImageDraw, ImageFilter

S = 4; N = 1024 * S
appIcon = Image.open(sys.argv[1]).convert("RGBA")
out = sys.argv[2]

# Page: 760 x 960 of 1024, centred, corner folded at the top right.
W, H, F, R = 760 * S, 960 * S, 210 * S, 40 * S
x0, y0 = (N - W) // 2, (N - H) // 2
x1, y1 = x0 + W, y0 + H

def page_mask():
    m = Image.new("L", (N, N), 0); d = ImageDraw.Draw(m)
    d.rounded_rectangle([x0, y0, x1, y1], radius=R, fill=255)
    d.polygon([(x1 - F, y0 - 1), (x1 + 1, y0 - 1), (x1 + 1, y0 + F)], fill=0)
    return m

img = Image.new("RGBA", (N, N), (0, 0, 0, 0))
mask = page_mask()

# Soft shadow below the page.
shadow = Image.new("RGBA", (N // 4, N // 4), (0, 0, 0, 0))
sm = mask.resize((N // 4, N // 4)).point(lambda v: v * 70 // 255)
shadow.putalpha(sm.filter(ImageFilter.GaussianBlur(6)))
shadow = shadow.resize((N, N))
img.alpha_composite(shadow, (0, 6 * S))

# Page with a light vertical gradient.
grad = Image.new("RGBA", (1, H))
top, bot = (252, 252, 253), (232, 234, 238)
for y in range(H):
    t = y / (H - 1)
    grad.putpixel((0, y), tuple(int(top[i] * (1 - t) + bot[i] * t) for i in range(3)) + (255,))
pageLayer = Image.new("RGBA", (N, N), (0, 0, 0, 0))
pageLayer.paste(grad.resize((W, H)), (x0, y0))
pageLayer.putalpha(mask)
img.alpha_composite(pageLayer)

d = ImageDraw.Draw(img)
# Hairline outline along the page edge.
d.rounded_rectangle([x0, y0, x1, y1], radius=R, outline=(0, 0, 0, 60), width=3 * S)
d.polygon([(x1 - F + 2 * S, y0 - 2 * S), (x1 + 2 * S, y0 - 2 * S), (x1 + 2 * S, y0 + F - 2 * S)], fill=(0, 0, 0, 0))
# Folded corner.
d.polygon([(x1 - F, y0), (x1 - F, y0 + F), (x1, y0 + F)], fill=(214, 217, 223, 255))
d.line([(x1 - F, y0), (x1, y0 + F)], fill=(0, 0, 0, 60), width=3 * S)
d.line([(x1 - F, y0), (x1 - F, y0 + F), (x1, y0 + F)], fill=(0, 0, 0, 40), width=3 * S, joint="curve")

# App icon (its tile fills 824 of 1024 px) in the lower part of the page.
A = 700 * S
icon = appIcon.resize((A, A), Image.LANCZOS)
img.alpha_composite(icon, ((N - A) // 2, y0 + 270 * S))

final = img.resize((1024, 1024), Image.LANCZOS)
final.save(out + ".icns", sizes=[(16, 16), (32, 32), (64, 64), (128, 128), (256, 256), (512, 512), (1024, 1024)])
