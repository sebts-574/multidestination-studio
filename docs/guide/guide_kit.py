"""Layout shared by the Multidestination Studio PDF documents (User Guide, Quick Guide, Tutorial),
in English, French and Norwegian. The texts are in docs/guide/content/; build_docs.py builds them.

Screenshots: PNG files in SHOTS, named as in the shot() calls; missing ones are drawn as labelled
placeholders (with their file name).
Fonts: Inter (SIL Open Font License, see fonts/LICENSE-Inter.txt), converted to TrueType in fonts/.
"""
import os
import re
import sys

from reportlab.lib import colors
from reportlab.lib.enums import TA_LEFT
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (BaseDocTemplate, Frame, Image, KeepTogether, NextPageTemplate, PageBreak,
                                PageTemplate, Paragraph, Spacer, Table, TableStyle)
from reportlab.platypus.flowables import Flowable
from reportlab.platypus.tableofcontents import TableOfContents
from reportlab.pdfbase.pdfmetrics import registerFontFamily

SHOTS = "shots"
VERSION = "1.4.1"

# Texts of the layout itself, per language; L is the current one (set by setup()).
LABELS = {
    "en": {"chapter": "CHAPTER", "contents": "Contents", "screenshot": "Screenshot", "provide": "To be provided",
           "fig": "FIG.", "tip": "Tip", "plugin": "A plugin for OBS Studio · Windows, macOS, Linux",
           "cover_scene": "SCENE", "cover_scene_name": "Keynote",
           "cover_rows": [("Program", "LED wall · 3840 × 1080"), ("Default (OBS)", "Stream · 1920 × 1080"),
                          ("Preview", "Projection · blended")],
           "d_heads": ("SHARED SCENES", "DESTINATIONS", "OUTPUTS"),
           "d_scenes": [("Opening", "covers all"), ("Keynote", "covers 2 of 3"), ("Break", "covers 1 of 3")],
           "d_dests": [("Default (OBS)", "1920 × 1080 · stream"), ("LED wall", "3840 × 1080"),
                       ("Projection", "3500 × 1080 · blended")],
           "d_outs": [("Stream / record", "OBS outputs"), ("LED processor", "screen 2"),
                      ("Projector L + R", "screens 3 and 4")],
           "d_note": "Each scene covers some destinations. Each destination keeps its own layout of the scene "
                     "and feeds its own outputs."},
    "fr": {"chapter": "CHAPITRE", "contents": "Sommaire", "screenshot": "Capture", "provide": "À fournir",
           "fig": "FIG.", "tip": "Astuce", "plugin": "Un plugin pour OBS Studio · Windows, macOS, Linux",
           "cover_scene": "SCÈNE", "cover_scene_name": "Keynote",
           "cover_rows": [("Programme", "Mur LED · 3840 × 1080"), ("Par défaut (OBS)", "Stream · 1920 × 1080"),
                          ("Aperçu", "Projection · blendée")],
           "d_heads": ("SCÈNES PARTAGÉES", "DESTINATIONS", "SORTIES"),
           "d_scenes": [("Ouverture", "couvre tout"), ("Keynote", "couvre 2 sur 3"), ("Pause", "couvre 1 sur 3")],
           "d_dests": [("Par défaut (OBS)", "1920 × 1080 · stream"), ("Mur LED", "3840 × 1080"),
                       ("Projection", "3500 × 1080 · blendée")],
           "d_outs": [("Stream / enregistrement", "sorties OBS"), ("Processeur LED", "écran 2"),
                      ("Projecteurs G + D", "écrans 3 et 4")],
           "d_note": "Chaque scène couvre certaines destinations. Chaque destination garde sa propre mise en page "
                     "de la scène et alimente ses propres sorties."},
    "nb": {"chapter": "KAPITTEL", "contents": "Innhold", "screenshot": "Skjermbilde", "provide": "Skal leveres",
           "fig": "FIG.", "tip": "Tips", "plugin": "En plugin for OBS Studio · Windows, macOS, Linux",
           "cover_scene": "SCENE", "cover_scene_name": "Keynote",
           "cover_rows": [("Program", "LED-vegg · 3840 × 1080"), ("Standard (OBS)", "Strøm · 1920 × 1080"),
                          ("Forhåndsvisning", "Projeksjon · blendet")],
           "d_heads": ("DELTE SCENER", "DESTINASJONER", "UTGANGER"),
           "d_scenes": [("Åpning", "dekker alle"), ("Keynote", "dekker 2 av 3"), ("Pause", "dekker 1 av 3")],
           "d_dests": [("Standard (OBS)", "1920 × 1080 · strøm"), ("LED-vegg", "3840 × 1080"),
                       ("Projeksjon", "3500 × 1080 · blendet")],
           "d_outs": [("Strøm / opptak", "OBS-utganger"), ("LED-prosessor", "skjerm 2"),
                      ("Projektor V + H", "skjerm 3 og 4")],
           "d_note": "Hver scene dekker noen destinasjoner. Hver destinasjon har sitt eget oppsett av scenen og "
                     "forsyner sine egne utganger."},
}
L = LABELS["en"]
DOC_TITLE = ["User Guide"]

HERE = os.path.dirname(os.path.abspath(__file__))
FONTS = os.path.join(HERE, "fonts")
DEJAVU = "/usr/share/fonts/truetype/dejavu"
for name, file in [("Sans", "Inter-Regular"), ("Sans-Bold", "Inter-SemiBold"), ("Sans-Oblique", "Inter-Italic"),
                   ("Sans-BoldOblique", "Inter-SemiBoldItalic"), ("Sans-Medium", "Inter-Medium"),
                   ("Display", "InterDisplay-Bold"), ("Display-Black", "InterDisplay-Black")]:
    pdfmetrics.registerFont(TTFont(name, os.path.join(FONTS, file + ".ttf")))
pdfmetrics.registerFont(TTFont("Mono", f"{DEJAVU}/DejaVuSansMono.ttf"))
pdfmetrics.registerFont(TTFont("Mono-Bold", f"{DEJAVU}/DejaVuSansMono-Bold.ttf"))
pdfmetrics.registerFont(TTFont("DejaVu", f"{DEJAVU}/DejaVuSans.ttf"))
registerFontFamily("Sans", normal="Sans", bold="Sans-Bold", italic="Sans-Oblique", boldItalic="Sans-BoldOblique")

# Palette: a broadcast control room. Tally red for Program, tally green for Preview, on deep ink.
INK = colors.HexColor("#14161C")
NIGHT = colors.HexColor("#0D0F14")
PANEL = colors.HexColor("#1B1F29")
MUTED = colors.HexColor("#5E6472")
LINE = colors.HexColor("#E2E3E8")
SOFT = colors.HexColor("#F4F4F1")
PGM = colors.HexColor("#E2382F")      # tally red
PVW = colors.HexColor("#17A866")      # tally green
PVW_SOFT = colors.HexColor("#EAF6EF")
PGM_SOFT = colors.HexColor("#FCECEA")
ACCENT = PGM
RED = PGM

body = ParagraphStyle("body", fontName="Sans", fontSize=9.6, leading=15, textColor=INK, spaceAfter=6)
small = ParagraphStyle("small", parent=body, fontSize=8.3, leading=11.5, textColor=MUTED)
bullet = ParagraphStyle("bullet", parent=body, leftIndent=15, bulletIndent=2, spaceAfter=3,
                        bulletFontName="DejaVu", bulletFontSize=8, bulletColor=PVW)
h1 = ParagraphStyle("h1", fontName="Display", fontSize=27, leading=31, textColor=INK, spaceBefore=0,
                    spaceAfter=14)
h2 = ParagraphStyle("h2", fontName="Display", fontSize=13.5, leading=18, textColor=INK, spaceBefore=14,
                    spaceAfter=5, keepWithNext=1)
h1.keepWithNext = 1
toc_title = ParagraphStyle("toc_title", parent=h1)
caption = ParagraphStyle("caption", parent=small, alignment=TA_LEFT, spaceBefore=5, spaceAfter=14)
cell = ParagraphStyle("cell", parent=body, fontSize=8.8, leading=12.5, spaceAfter=0)
cellb = ParagraphStyle("cellb", parent=cell, fontName="Sans-Bold")
cellh = ParagraphStyle("cellh", parent=cell, fontName="Sans-Bold", fontSize=7.8, textColor=colors.white)
note = ParagraphStyle("note", parent=body, fontSize=9.2, leading=14, textColor=INK, spaceAfter=0)

shot_counter = [0]
current_chapter = [""]


class ChapterMark(Flowable):
    """Chapter opener: a large number, the two tally colours and a label."""

    def __init__(self, num):
        super().__init__()
        self.num = num

    def wrap(self, aw, ah):
        self.aw = aw
        return aw, 34 * mm

    def draw(self):
        c = self.canv
        c.setFont("Display-Black", 64)
        c.setFillColor(colors.HexColor("#E4E6EC"))
        c.drawString(-2, 6 * mm, f"{int(self.num):02d}")
        c.setFillColor(PGM)
        c.rect(0, 2 * mm, 14 * mm, 1.6 * mm, fill=1, stroke=0)
        c.setFillColor(PVW)
        c.rect(15 * mm, 2 * mm, 7 * mm, 1.6 * mm, fill=1, stroke=0)
        c.setFont("Mono-Bold", 7.5)
        c.setFillColor(MUTED)
        c.drawRightString(self.aw, 26 * mm, f"{L['chapter']} {int(self.num):02d}")


class Doc(BaseDocTemplate):
    def beforeDocument(self):
        current_chapter[0] = ""

    def afterFlowable(self, f):
        if isinstance(f, Paragraph) and f.style.name == "toc_title":
            current_chapter[0] = L["contents"]
        if isinstance(f, Paragraph) and f.style.name in ("h1", "h2"):
            level = 0 if f.style.name == "h1" else 1
            text = getattr(f, "toc_text", None) or f.getPlainText()
            key = f"h{id(f)}"
            self.canv.bookmarkPage(key)
            self.canv.addOutlineEntry(text, key, level=level, closed=level > 0)
            if level == 0:
                current_chapter[0] = f.getPlainText()
                self.notify("TOCEntry", (level, text, self.page, key))


def _glyphs(text):
    # Characters Inter lacks are set in DejaVu.
    return text.replace("⋮", '<font name="DejaVu">⋮</font>')


def P(text, style=body):
    if style is h2:
        text = f'<font color="#E2382F">■</font>&nbsp;&nbsp;{text}'
    return Paragraph(_glyphs(text), style)


def bullets(items):
    return [Paragraph(_glyphs(i), bullet, bulletText="▸") for i in items]


def steps(items):
    return [Paragraph(_glyphs(i), bullet, bulletText=f"{n}.") for n, i in enumerate(items, 1)]


def callout(text, title=None):
    title = title or L["tip"]
    label = Paragraph(f'<font name="Mono-Bold" size="7.5" color="#17A866">{title.upper()}</font>', note)
    t = Table([[label], [Paragraph(_glyphs(text), note)]], colWidths=[170 * mm])
    t.setStyle(TableStyle([
        ("BACKGROUND", (0, 0), (-1, -1), PVW_SOFT),
        ("LINEBEFORE", (0, 0), (0, -1), 3, PVW),
        ("LEFTPADDING", (0, 0), (-1, -1), 12), ("RIGHTPADDING", (0, 0), (-1, -1), 12),
        ("TOPPADDING", (0, 0), (-1, 0), 8), ("BOTTOMPADDING", (0, 0), (-1, 0), 1),
        ("TOPPADDING", (0, 1), (-1, 1), 1), ("BOTTOMPADDING", (0, 1), (-1, 1), 9),
    ]))
    return [t, Spacer(1, 9)]


def table(rows, widths, header=True):
    scale = 170 / sum(widths)
    data = []
    for r, row in enumerate(rows):
        if header and r == 0:
            data.append([Paragraph(c.upper(), cellh) for c in row])
        else:
            data.append([Paragraph(_glyphs(c), cellb if k == 0 else cell) for k, c in enumerate(row)])
    t = Table(data, colWidths=[w * scale * mm for w in widths], repeatRows=1 if header else 0)
    style = [
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("LEFTPADDING", (0, 0), (-1, -1), 7), ("RIGHTPADDING", (0, 0), (-1, -1), 7),
        ("TOPPADDING", (0, 0), (-1, -1), 5), ("BOTTOMPADDING", (0, 0), (-1, -1), 6),
        ("LINEBELOW", (0, 0), (-1, -1), 0.5, LINE),
    ]
    start = 1 if header else 0
    for r in range(start, len(rows)):
        if (r - start) % 2 == 1:
            style.append(("BACKGROUND", (0, r), (-1, r), SOFT))
    if header:
        style += [("BACKGROUND", (0, 0), (-1, 0), INK), ("LINEBELOW", (0, 0), (-1, 0), 2, PGM),
                  ("TOPPADDING", (0, 0), (-1, 0), 6), ("BOTTOMPADDING", (0, 0), (-1, 0), 6)]
    t.setStyle(TableStyle(style))
    return [t, Spacer(1, 10)]


class Placeholder(Flowable):
    def __init__(self, num, text, w, h):
        super().__init__()
        self.num, self.text, self.w, self.h = num, text, w, h

    def wrap(self, aw, ah):
        return self.w, self.h

    def draw(self):
        c = self.canv
        c.setFillColor(SOFT)
        c.setStrokeColor(MUTED)
        c.setDash(4, 3)
        c.rect(0, 0, self.w, self.h, fill=1, stroke=1)
        c.setDash()
        c.setFillColor(MUTED)
        c.setFont("Sans-Bold", 11)
        c.drawCentredString(self.w / 2, self.h / 2 + 6, f"{L['screenshot']} {self.num}")
        c.setFont("Sans", 9)
        c.drawCentredString(self.w / 2, self.h / 2 - 10, self.text)


class Framed(Flowable):
    """Screenshot in a thin dark frame with a tally-coloured corner."""

    def __init__(self, path, w, h):
        super().__init__()
        self.path, self.w, self.h = path, w, h

    def wrap(self, aw, ah):
        self.aw = aw
        return aw, self.h + 6

    def draw(self):
        c = self.canv
        x = (self.aw - self.w) / 2
        c.setFillColor(INK)
        c.rect(x - 3, 0, self.w + 6, self.h + 6, fill=1, stroke=0)
        c.drawImage(self.path, x, 3, self.w, self.h, mask="auto")
        c.setFillColor(PGM)
        c.rect(x - 3, self.h + 6 - 1.6, 12 * mm, 1.6, fill=1, stroke=0)


def shot(text, height=80, file=None):
    """Screenshot with caption; placeholder (with the expected file name) if the PNG is missing."""
    shot_counter[0] += 1
    n = shot_counter[0]
    name = file or f"shot{n:02d}.png"
    path = os.path.join(SHOTS, name)
    w = 170 * mm
    if os.path.exists(path):
        img = Image(path)
        ratio = img.imageHeight / img.imageWidth
        # Natural size at about 96 dpi, never wider than the text column.
        iw = min(w - 6, img.imageWidth * 0.26 * mm)
        h = min(iw * ratio, 120 * mm)
        flow = Framed(path, h / ratio, h)
    else:
        flow = Placeholder(n, f"{L['provide']}: {name}", w, height * mm)
    cap = Paragraph(f'<font name="Mono-Bold" size="7.5" color="#E2382F">{L["fig"]} {n:02d}</font>&nbsp;&nbsp;'
                    f'{_glyphs(text)}', caption)
    return [KeepTogether([flow, cap])]

class ConceptDiagram(Flowable):
    """Scenes → destinations → outputs."""

    def wrap(self, aw, ah):
        self.width = 165 * mm
        return self.width, 70 * mm

    def box(self, x, y, w, h, title, sub, fill, stroke):
        c = self.canv
        c.setFillColor(fill)
        c.setStrokeColor(stroke)
        c.setLineWidth(0.8)
        c.roundRect(x, y, w, h, 5, fill=1, stroke=1)
        c.setFillColor(INK)
        c.setFont("Sans-Bold", 9)
        c.drawCentredString(x + w / 2, y + h / 2 + 3, title)
        c.setFont("Sans", 7.5)
        c.setFillColor(MUTED)
        c.drawCentredString(x + w / 2, y + h / 2 - 9, sub)

    def arrow(self, x1, y1, x2, y2):
        c = self.canv
        c.setStrokeColor(MUTED)
        c.setLineWidth(0.8)
        c.line(x1, y1, x2, y2)
        import math
        a = math.atan2(y2 - y1, x2 - x1)
        for d in (2.6, -2.6):
            c.line(x2, y2, x2 - 6 * math.cos(a + d / 6), y2 - 6 * math.sin(a + d / 6))

    def draw(self):
        c = self.canv
        blue_f, blue_s = PVW_SOFT, PVW
        teal_f, teal_s = colors.HexColor("#EEF0F5"), INK
        gray_f, gray_s = PGM_SOFT, PGM
        W = self.width
        c.setFont("Sans-Bold", 8)
        c.setFillColor(MUTED)
        c.drawString(0, 190, L["d_heads"][0])
        c.drawString(W * 0.36, 190, L["d_heads"][1])
        c.drawString(W * 0.76, 190, L["d_heads"][2])
        bw, bh = 120, 34
        scenes, dests, outs = L["d_scenes"], L["d_dests"], L["d_outs"]
        ys = [140, 85, 30]
        for (t, s), y in zip(scenes, ys):
            self.box(0, y, bw, bh, t, s, blue_f, blue_s)
        for (t, s), y in zip(dests, ys):
            self.box(W * 0.36, y, bw + 20, bh, t, s, teal_f, teal_s)
        for (t, s), y in zip(outs, ys):
            self.box(W * 0.76, y, bw, bh, t, s, gray_f, gray_s)
        for y in ys:
            self.arrow(bw + 2, y + bh / 2, W * 0.36 - 3, y + bh / 2)
            self.arrow(W * 0.36 + bw + 22, y + bh / 2, W * 0.76 - 3, y + bh / 2)
        self.arrow(bw + 2, 140 + bh / 2, W * 0.36 - 3, 85 + bh / 2 + 6)
        self.arrow(bw + 2, 85 + bh / 2, W * 0.36 - 3, 30 + bh / 2 + 6)
        c.setFont("Sans-Oblique", 8)
        c.setFillColor(MUTED)
        c.drawCentredString(W / 2, 6, L["d_note"])

def on_page(canv, doc):
    W, H = A4
    canv.saveState()
    # top: tally strip
    canv.setFillColor(PGM)
    canv.rect(0, H - 4, W * 0.62, 4, fill=1, stroke=0)
    canv.setFillColor(PVW)
    canv.rect(W * 0.62, H - 4, W * 0.38, 4, fill=1, stroke=0)
    # footer
    canv.setFont("Sans", 7.5)
    canv.setFillColor(MUTED)
    canv.drawString(20 * mm, 11 * mm, f"{DOC_TITLE[0]} · {VERSION}")
    num = str(doc.page)
    canv.setFillColor(INK)
    canv.roundRect(W - 20 * mm - 12 * mm, 9 * mm, 12 * mm, 5.5 * mm, 2.75 * mm, fill=1, stroke=0)
    canv.setFillColor(colors.white)
    canv.setFont("Mono-Bold", 8)
    canv.drawCentredString(W - 26 * mm, 10.8 * mm, num)
    canv.restoreState()


def on_page_end(canv, doc):
    # Running head drawn at the end of the page: it names the chapter the page belongs to.
    W, H = A4
    canv.saveState()
    canv.setFont("Mono-Bold", 7)
    canv.setFillColor(MUTED)
    canv.drawString(20 * mm, H - 12 * mm, "MULTIDESTINATION STUDIO")
    canv.setFont("Sans", 7.5)
    if current_chapter[0]:
        canv.drawRightString(W - 20 * mm, H - 12 * mm, current_chapter[0])
    canv.restoreState()


def on_cover(canv, doc):
    W, H = A4
    canv.saveState()
    canv.setFillColor(NIGHT)
    canv.rect(0, 0, W, H, fill=1, stroke=0)
    # routing diagram: one input fans out to three destinations
    ox, oy = 26 * mm, H - 118 * mm
    canv.setLineWidth(1.4)
    rows = [(oy + 42 * mm, PGM), (oy + 21 * mm, colors.HexColor("#C9CCD6")), (oy, PVW)]
    canv.setStrokeColor(colors.HexColor("#3A3F4E"))
    canv.setFillColor(PANEL)
    canv.roundRect(ox, oy + 14 * mm, 34 * mm, 24 * mm, 3, fill=1, stroke=1)
    canv.setFont("Mono-Bold", 7)
    canv.setFillColor(colors.HexColor("#8C92A3"))
    canv.drawString(ox + 4 * mm, oy + 32 * mm, L["cover_scene"])
    canv.setFont("Display", 13)
    canv.setFillColor(colors.white)
    canv.drawString(ox + 4 * mm, oy + 20 * mm, L["cover_scene_name"])
    for y, col in rows:
        p = canv.beginPath()
        p.moveTo(ox + 34 * mm, oy + 26 * mm)
        p.curveTo(ox + 60 * mm, oy + 26 * mm, ox + 60 * mm, y + 9 * mm, ox + 86 * mm, y + 9 * mm)
        canv.setStrokeColor(col)
        canv.drawPath(p, stroke=1, fill=0)
        canv.setFillColor(PANEL)
        canv.setStrokeColor(colors.HexColor("#3A3F4E"))
        canv.roundRect(ox + 86 * mm, y, 70 * mm, 18 * mm, 3, fill=1, stroke=1)
        canv.setFillColor(col)
        canv.circle(ox + 92 * mm, y + 9 * mm, 2.2 * mm, fill=1, stroke=0)
    labels = L["cover_rows"]
    for (y, col), (a, b) in zip(rows, labels):
        canv.setFont("Sans-Bold", 9)
        canv.setFillColor(colors.white)
        canv.drawString(ox + 98 * mm, y + 10.5 * mm, a)
        canv.setFont("Sans", 7.5)
        canv.setFillColor(colors.HexColor("#8C92A3"))
        canv.drawString(ox + 98 * mm, y + 5 * mm, b)
    # title block
    canv.setFillColor(colors.white)
    canv.setFont("Display-Black", 46)
    canv.drawString(24 * mm, 92 * mm, "Multidestination")
    canv.drawString(24 * mm, 74 * mm, "Studio")
    canv.setFillColor(PGM)
    canv.rect(24 * mm, 64 * mm, 20 * mm, 2.2 * mm, fill=1, stroke=0)
    canv.setFillColor(PVW)
    canv.rect(45 * mm, 64 * mm, 10 * mm, 2.2 * mm, fill=1, stroke=0)
    canv.setFont("Sans", 13)
    canv.setFillColor(colors.HexColor("#C9CCD6"))
    canv.drawString(24 * mm, 52 * mm, DOC_TITLE[0])
    canv.setFont("Sans", 9.5)
    canv.setFillColor(colors.HexColor("#8C92A3"))
    canv.drawString(24 * mm, 45 * mm, L["plugin"])
    # version tally
    canv.setFillColor(PGM)
    canv.roundRect(W - 24 * mm - 30 * mm, 50 * mm, 30 * mm, 9 * mm, 4.5 * mm, fill=1, stroke=0)
    canv.setFillColor(colors.white)
    canv.setFont("Mono-Bold", 10)
    canv.drawCentredString(W - 24 * mm - 15 * mm, 53 * mm, f"v {VERSION}")
    canv.setFont("Sans", 8)
    canv.setFillColor(colors.HexColor("#6B7183"))
    canv.drawString(24 * mm, 18 * mm, "© 2026 sebts · GPL-2.0-or-later")
    canv.restoreState()



def setup(lang, doc_title, shots="shots"):
    """Selects the language and the title of the document being built."""
    global L, SHOTS
    L = LABELS[lang]
    SHOTS = shots
    DOC_TITLE[0] = doc_title
    shot_counter[0] = 0
    current_chapter[0] = ""


def build_pdf(out, content, title, lang, toc=True):
    """Builds one PDF: cover, optional table of contents, then the content. A heading "N. Title" in h1 gets a
    chapter opener with the big number; the table of contents keeps "N. Title"."""
    doc = Doc(out, pagesize=A4, leftMargin=20 * mm, rightMargin=20 * mm, topMargin=22 * mm,
              bottomMargin=22 * mm, title=f"Multidestination Studio {VERSION} - {title}", author="sebts",
              subject=f"Multidestination Studio {VERSION} - {title}")
    frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
    doc.addPageTemplates([PageTemplate("cover", frames=[frame], onPage=on_cover),
                          PageTemplate("body", frames=[frame], onPage=on_page, onPageEnd=on_page_end)])
    s = [NextPageTemplate("body"), PageBreak()]
    if toc:
        t = TableOfContents()
        t.levelStyles = [
            ParagraphStyle("t0", fontName="Display", fontSize=12, leading=24, textColor=INK),
            ParagraphStyle("t1", fontName="Sans", fontSize=8.5, leading=11, leftIndent=14, textColor=MUTED),
        ]
        s += [P(L["contents"], toc_title), t, PageBreak()]
    s += content
    out_flow = []
    for f in s:
        if isinstance(f, Paragraph) and f.style.name == "h1":
            m = re.match(r"^(\d+)\.\s+(.*)$", f.getPlainText())
            if m:
                p = Paragraph(m.group(2), h1)
                p.toc_text = f.getPlainText()
                out_flow += [ChapterMark(m.group(1)), p]
                continue
        out_flow.append(f)
    doc.multiBuild(out_flow)
    return shot_counter[0]
