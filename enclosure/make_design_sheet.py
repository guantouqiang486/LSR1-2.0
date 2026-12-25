from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
REND = HERE / "renders"
OUT = REND / "design_sheet.png"
FONT_B = r"C:\Windows\Fonts\msyhbd.ttc"
FONT_R = r"C:\Windows\Fonts\msyh.ttc"

W, H = 2400, 1660
bg = (246, 248, 250)
im = Image.new("RGB", (W, H), bg)
d = ImageDraw.Draw(im)

def f(size, bold=False):
    return ImageFont.truetype(FONT_B if bold else FONT_R, size)

title = f(52, True)
h2 = f(31, True)
body = f(27)
small = f(23)

INK = (34, 44, 56)
DIM = (77, 91, 106)
WALL = (184, 193, 204)
CAV = (240, 244, 248)

d.text((70, 40), "LSR1 · 外壳设计与内部布局", font=title, fill=INK)
d.text((72, 110), "外形 110 × 50 × 50 mm  |  壁厚 2.4 mm  |  FDM 无支撑打印  |  单位：mm",
       font=body, fill=DIM)

# ---------------------------------------------------------------------
# Plan view (lid removed, looking down into the base)
# ---------------------------------------------------------------------
ox, oy, s = 110, 310, 10.0
X = lambda v: int(round(ox + v * s))
Y = lambda v: int(round(oy + v * s))

def rect(x0, y0, x1, y1, **kw):
    d.rectangle([X(x0), Y(y0), X(x1), Y(y1)], **kw)

def rrect(x0, y0, x1, y1, r, **kw):
    d.rounded_rectangle([X(x0), Y(y0), X(x1), Y(y1)], radius=int(r * s), **kw)

# outside shell + cavity
rrect(0, 0, 110, 50, 6, fill=WALL, outline=INK, width=4)
rrect(2.4, 2.4, 107.6, 47.6, 3.6, fill=CAV, outline=(96, 110, 124), width=2)

# small interior dots to show the floor
for xx in range(32, 43, 5):
    for yy in range(14, 38, 6):
        d.ellipse([X(xx) - 2, Y(yy) - 2, X(xx) + 2, Y(yy) + 2], fill=(213, 220, 228))

# corner screw pillars
screws = [(6, 4.5), (104, 4.5), (6, 45.5), (104, 45.5)]
for cx, cy in screws:
    d.ellipse([X(cx - 3.1), Y(cy - 3.1), X(cx + 3.1), Y(cy + 3.1)],
              fill=(142, 153, 166), outline=INK, width=2)
    d.ellipse([X(cx - 1.4), Y(cy - 1.4), X(cx + 1.4), Y(cy + 1.4)],
              fill=bg, outline=INK, width=2)

# sensor towers and shelf
for y0, y1 in [(8.5, 13.5), (36.5, 41.5)]:
    rect(2.4, y0, 4.8, y1, fill=(125, 142, 156), outline=(62, 76, 88))
rect(2.4, 13.4, 6.2, 36.6, fill=(181, 196, 208), outline=(118, 134, 148))

# wire comb
rrect(12, 15.5, 24, 34.5, 1.2, fill=(108, 187, 144), outline=(38, 104, 72), width=2)
for i in range(-2, 3):
    cy = 25 + i * 3.2
    rrect(11.7, cy - 1.4, 24.3, cy + 1.4, 1.4, fill=(31, 83, 54))

# VL53L8CX PCB (long axis Y, optical side faces -X)
rect(4.8, 8.3, 6.4, 41.7, fill=(190, 50, 43), outline=(90, 20, 18))

# optical window projection on the front wall (orange)
d.line([X(0) - 8, Y(16), X(0) - 8, Y(34)], fill=(240, 154, 20), width=4)
d.line([X(0) - 3, Y(16), X(0) - 3, Y(34)], fill=(240, 154, 20), width=2)

# ESP32 locating cradle
rrect(44.925, 9.03, 106.075, 40.97, 2.8,
      outline=(25, 111, 165), width=4)
# released USB clearance (rear)
d.rectangle([X(101), Y(11.5), X(107.6), Y(38.5)], outline=(25, 111, 165), width=2)

# ESP32-S3 board
rrect(46.925, 11.03, 104.075, 38.97, 0.8,
      fill=(45, 115, 177), outline=(20, 60, 100), width=3)
# antenna region
rect(47.8, 18.0, 57.0, 32.0, outline=(185, 220, 250), width=2)
d.text((X(59.5), Y(22.8)), "ESP32-S3 开发板", font=h2, fill=(255, 255, 255))
d.text((X(59.5), Y(28.1)), "57.15×27.94mm", font=f(21), fill=(222, 237, 251))
d.text((X(59.5), Y(34.3)), "元件面朝上 · USB-C 朝后 →", font=small, fill=(255, 220, 130))

# lid-hole projections (orange outline)
def circle_xy(cx, cy, r, col=(235, 140, 30), width=3):
    d.ellipse([X(cx - r), Y(cy - r), X(cx + r), Y(cy + r)], outline=col, width=width)

for cx, cy in [(69.8, 30.2), (75.0, 30.2)]:
    circle_xy(cx, cy, 2.1)
circle_xy(84.8, 20.0, 2.1)
for cy in [14.5, 19.0, 23.5, 28.0, 32.5]:
    d.rounded_rectangle([X(88), Y(cy - 1.2), X(100), Y(cy + 1.2)],
                        radius=12, outline=(235, 140, 30), width=2)

# overall dimensions
dy = Y(0) - 70
d.line([X(0), dy, X(110), dy], fill=INK, width=2)
for xx in [0, 110]:
    d.line([X(xx), dy - 10, X(xx), dy + 10], fill=INK, width=2)
    d.line([X(xx), dy, X(xx), Y(0) - 5], fill=INK, width=1)
d.rectangle([X(50), dy - 22, X(60), dy + 22], fill=bg)
d.text((X(50), dy - 21), "110", font=h2, fill=INK)

dx = X(0) - 48
d.line([dx, Y(0), dx, Y(50)], fill=INK, width=2)
for yy in [0, 50]:
    d.line([dx - 10, Y(yy), dx + 10, Y(yy)], fill=INK, width=2)
    d.line([dx, Y(yy), X(0) - 5, Y(yy)], fill=INK, width=1)
d.rectangle([dx - 26, Y(19), dx + 26, Y(31)], fill=bg)
d.text((dx - 23, Y(20)), "50", font=h2, fill=INK)

# small direct labels inside the view
d.text((X(25.5), Y(50) + 8), "光学窗位于前壁：18 × 8.5，中心 Z=28", font=small, fill=(156, 91, 12))
d.text((X(45.2), Y(43) + 8), "↑ 读数方向：前 ← → 后", font=small, fill=DIM)

# ---------------------------------------------------------------------
# Legend (colour swatches)
# ---------------------------------------------------------------------
legend = [
    ((190, 50, 43), "红：VL53L8CX 传感器板（33.4×10.2，竖装，镜头朝前）"),
    ((125, 142, 156), "灰柱：传感器安装塔（2×M2 自攻；孔距 28，孔高 Z=28）"),
    ((45, 115, 177), "蓝：ESP32-S3 开发板（57.15×27.94，元件面朝上）"),
    ((25, 111, 165), "深蓝框：沉入式定位卡座（内腔 57.75×28.54，座面 Z=4.8）"),
    ((108, 187, 144), "绿：5 槽传感器理线梳（U 形槽宽 2.8，节距 3.2）"),
    ((235, 140, 30), "橙：顶盖开孔投影（BOOT / RST / RGB / 5×散热槽）"),
]
lx = 100
ly = 845
for i, (col, text) in enumerate(legend):
    colx = lx + (i % 2) * 620
    rowy = ly + (i // 2) * 52
    d.rounded_rectangle([colx, rowy + 2, colx + 26, rowy + 28], radius=5, fill=col)
    d.text((colx + 38, rowy), text, font=small, fill=(45, 58, 72))

# ---------------------------------------------------------------------
# Right column: previews + key facts
# ---------------------------------------------------------------------
def paste_fit(path, x, y, w, h, border=True):
    a = Image.open(path).convert("RGB")
    a.thumbnail((w, h), Image.LANCZOS)
    if border:
        d.rectangle([x - 2, y - 2, x + w + 2, y + h + 2],
                    outline=(203, 211, 220), width=2)
    im.paste(a, (x + (w - a.width) // 2, y + (h - a.height) // 2))

d.text((1400, 175), "装配图 · 光学窗 / 顶盖按键孔 / 尾部 USB-C", font=body, fill=INK)
paste_fit(REND / "preview_assembled_front.png", 1400, 220, 980, 500)

d.text((1400, 750), "内部图 · 理线梳 / 传感器立柱 / ESP32 卡座", font=body, fill=INK)
paste_fit(REND / "preview_internal.png", 1400, 795, 980, 460)

bx0, by0, bx1, by1 = 1400, 1275, 2380, 1620
d.rounded_rectangle([bx0, by0, bx1, by1], radius=18, fill=(233, 240, 247),
                    outline=(150, 170, 190), width=2)
d.text((bx0 + 26, by0 + 14), "开孔与安装尺寸", font=h2, fill=INK)
lines = [
    "外形：110 × 50 × 50 mm；壁 / 底 / 顶 2.4 mm；竖边圆角 R6",
    "前部：VL53L8CX 光学窗 18×8.5（中心 Y=25, Z=28），外侧 0.9 浅凹槽",
    "尾部：2× USB-C 窗 10.4×9.0，中心 Y=18.4 / 30.25，中心 Z=7.5",
    "顶盖：RST / BOOT 针孔 Ø4.2；RGB 观察窗 Ø4.2；5× 12×2.4 散热槽",
    "ESP32：卡座内腔 57.75×28.54，座面 Z=4.8；板中心 (75.5, 25)",
    "紧固：4×M3 角柱（中心 X=6/104, Y=4.5/45.5，Ø2.8 底孔）",
]
for i, t in enumerate(lines):
    d.text((bx0 + 28, by0 + 66 + i * 42), t, font=small, fill=(40, 52, 64))

im.save(OUT)
print("saved", OUT)
