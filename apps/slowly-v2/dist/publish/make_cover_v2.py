from PIL import Image, ImageDraw, ImageFont, ImageFilter

W, H = 1152, 1536
CJK = r"C:\Dev\AI-Passport\.fonts\NotoSansCJKsc-Regular.otf"
LATIN = r"C:\Windows\Fonts\segoeui.ttf"
IPA = r"C:\Windows\Fonts\segoeui.ttf"
INK = (244, 239, 226)
MUTED = (150, 170, 166)
ACCENT = (63, 210, 199)
BG_TOP = (8, 17, 18)
BG_BOTTOM = (18, 38, 36)

f18 = ImageFont.truetype(LATIN, 18)
f22 = ImageFont.truetype(CJK, 22)
f30 = ImageFont.truetype(CJK, 30)
f34 = ImageFont.truetype(CJK, 34)
f40 = ImageFont.truetype(CJK, 40)
f44 = ImageFont.truetype(LATIN, 44)
f64 = ImageFont.truetype(CJK, 64)
f150 = ImageFont.truetype(CJK, 150)
f_word = ImageFont.truetype(LATIN, 64)
f_ipa = ImageFont.truetype(IPA, 34)
f_pos = ImageFont.truetype(CJK, 30)

img = Image.new("RGB", (W, H), BG_TOP)
d = ImageDraw.Draw(img)
for y in range(H):
    t = y / (H - 1)
    r = int(BG_TOP[0] + (BG_BOTTOM[0] - BG_TOP[0]) * t)
    g = int(BG_TOP[1] + (BG_BOTTOM[1] - BG_TOP[1]) * t)
    b = int(BG_TOP[2] + (BG_BOTTOM[2] - BG_TOP[2]) * t)
    d.line([(0, y), (W, y)], fill=(r, g, b))

overlay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
od = ImageDraw.Draw(overlay)
for radius, alpha in ((520, 22), (700, 14), (880, 8)):
    od.ellipse((W // 2 - radius, 300 - radius, W // 2 + radius, 300 + radius),
               outline=(63, 210, 199, alpha), width=2)
for i in range(36):
    od.line([(0, 360 + i * 28), (W, 240 + i * 22)], fill=(63, 210, 199, 4), width=1)
img = Image.alpha_composite(img.convert("RGBA"), overlay).convert("RGB")
d = ImageDraw.Draw(img)


def center(text, font, y, fill, spacing=0):
    if spacing:
        widths = [d.textlength(ch, font=font) for ch in text]
        total = sum(widths) + spacing * (len(text) - 1)
        x = (W - total) / 2
        for ch, cw in zip(text, widths):
            d.text((x, y), ch, font=font, fill=fill)
            x += cw + spacing
    else:
        bbox = d.textbbox((0, 0), text, font=font)
        d.text(((W - (bbox[2] - bbox[0])) / 2, y), text, font=font, fill=fill)


center("AI PASSPORT", f18, 64, MUTED, spacing=6)
center("慢慢来", f150, 120, INK)
center("释义有声", f64, 330, ACCENT, spacing=8)
center("第二册", f40, 425, INK, spacing=14)
center("SLOWLY", f44, 500, MUTED, spacing=12)

# 界面示意卡片：双读音词
card_w, card_h = 700, 430
card_x, card_y = (W - card_w) // 2, 610
shadow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
sd = ImageDraw.Draw(shadow)
sd.rounded_rectangle((card_x - 8, card_y + 10, card_x + card_w + 8, card_y + card_h + 18),
                     radius=32, fill=(0, 0, 0, 120))
shadow = shadow.filter(ImageFilter.GaussianBlur(20))
img = Image.alpha_composite(img.convert("RGBA"), shadow).convert("RGB")
d = ImageDraw.Draw(img)
d.rounded_rectangle((card_x, card_y, card_x + card_w, card_y + card_h),
                    radius=28, fill=(10, 24, 24), outline=(63, 210, 199), width=2)
d.text((card_x + 32, card_y + 22), "界面示意", font=f22, fill=MUTED)

word_bbox = d.textbbox((0, 0), "content", font=f_word)
d.text((card_x + (card_w - (word_bbox[2] - word_bbox[0])) / 2, card_y + 60),
       "content", font=f_word, fill=INK)

rows = [("/ˈkɑːntent/", "n.", "内容"), ("/kənˈtent/", "adj.", "满意的")]
for i, (ipa, pos, zh) in enumerate(rows):
    y = card_y + 170 + i * 82
    ipa_w = d.textlength(ipa, font=f_ipa)
    pos_w = d.textlength(pos, font=f_pos)
    zh_w = d.textlength(zh, font=f_pos)
    total = ipa_w + 36 + pos_w + 26 + zh_w
    x = card_x + (card_w - total) / 2
    d.text((x, y), ipa, font=f_ipa, fill=ACCENT)
    x += ipa_w + 36
    d.text((x, y + 4), pos, font=f_pos, fill=MUTED)
    x += pos_w + 26
    d.text((x, y + 2), zh, font=f_pos, fill=INK)

center("两种读音 · 按词性给中文", f30, card_y + card_h - 56, MUTED)

center("高考高频词 · 精选集", f34, 1160, INK)
center("中文释义，听见才记得住", f34, 1230, ACCENT)
center("无需配网 · 一次一个词", f30, 1300, MUTED)
center("不赶时间，按自己的节奏来。", f30, 1380, INK)
center("v2.0", f22, 1470, MUTED)

out = r"C:\Dev\AI-Passport\apps\slowly-v2\dist\publish\cover-slowly-v2.0.png"
img.save(out, "PNG")
print(out, img.size)
