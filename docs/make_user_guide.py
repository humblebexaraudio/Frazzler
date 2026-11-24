# Builds "Frazzler User Guide.pdf" from this script and the screenshots in docs/images.
#   python3 docs/make_user_guide.py            (needs: pip install reportlab)
import os
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_LEFT, TA_CENTER
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Image,
                                Table, TableStyle, PageBreak, KeepTogether, NextPageTemplate)

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "Frazzler User Guide.pdf")
IMG = os.path.join(HERE, "images")

# Humble Bexar bear head icon, centred at the top of the cover page (Humble-Bexar-Logo-Options.md)
BEAR_ICON = os.path.join(os.path.dirname(HERE), "Resources", "logo", "humble-bexar-bear-head-icon.png")
VERSION = "1.1.0"

ORANGE = colors.HexColor("#B64C12")
INK = colors.HexColor("#1D1712")
GREY = colors.HexColor("#5E5852")
RULE = colors.HexColor("#D9D2CA")
SHADE = colors.HexColor("#F4EFEA")

body = ParagraphStyle("body", fontName="Helvetica", fontSize=10.5, leading=15, textColor=INK, spaceAfter=7)
small = ParagraphStyle("small", parent=body, fontSize=9, leading=12.5, textColor=GREY)
h1 = ParagraphStyle("h1", keepWithNext=1, fontName="Helvetica-Bold", fontSize=20, leading=24, textColor=INK, spaceBefore=4, spaceAfter=10)
h2 = ParagraphStyle("h2", keepWithNext=1, fontName="Helvetica-Bold", fontSize=13.5, leading=17, textColor=ORANGE, spaceBefore=12, spaceAfter=6)
h3 = ParagraphStyle("h3", keepWithNext=1, fontName="Helvetica-Bold", fontSize=11, leading=14, textColor=INK, spaceBefore=8, spaceAfter=4)
bullet = ParagraphStyle("bullet", parent=body, leftIndent=14, bulletIndent=3, spaceAfter=4)
cell = ParagraphStyle("cell", parent=body, fontSize=9.5, leading=12.5, spaceAfter=0)
cellb = ParagraphStyle("cellb", parent=cell, fontName="Helvetica-Bold")
code = ParagraphStyle("code", parent=body, fontName="Courier", fontSize=9, leading=12, backColor=SHADE,
                      borderPadding=(5, 6, 5, 6), leftIndent=6, rightIndent=6, spaceBefore=3, spaceAfter=9)
caption = ParagraphStyle("caption", parent=small, alignment=TA_CENTER, spaceBefore=3, spaceAfter=10)


def P(t, s=body): return Paragraph(t, s)
def B(items): return [Paragraph(t, bullet, bulletText="\u2022") for t in items]
def N(items): return [Paragraph(t, bullet, bulletText=f"{i}.") for i, t in enumerate(items, 1)]


def table(rows, widths, header=True):
    data = [[Paragraph(c, cellb if (header and r == 0) else cell) for c in row] for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    style = [("VALIGN", (0, 0), (-1, -1), "TOP"),
             ("LINEBELOW", (0, 0), (-1, -1), 0.5, RULE),
             ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 5),
             ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5)]
    if header:
        style += [("BACKGROUND", (0, 0), (-1, 0), SHADE), ("LINEBELOW", (0, 0), (-1, 0), 1, ORANGE)]
    t.setStyle(TableStyle(style))
    return t


def picture(name, width, cap=None):
    from PIL import Image as PILImage
    path = os.path.join(IMG, name)
    w, h = PILImage.open(path).size
    parts = [Image(path, width=width, height=width * h / w)]
    if cap:
        parts.append(Paragraph(cap, caption))
    return KeepTogether(parts)


# --- page decorations -------------------------------------------------------------------------
def cover_page(c, doc):
    W, H = letter
    c.saveState()
    c.setFillColor(colors.HexColor("#14171B")); c.rect(0, 0, W, H, stroke=0, fill=1)
    c.setFillColor(ORANGE); c.rect(0, H - 0.18 * inch, W, 0.18 * inch, stroke=0, fill=1)
    icon = 1.05 * inch
    c.drawImage(BEAR_ICON, (W - icon) / 2, H - 0.38 * inch - icon, icon, icon, mask="auto")
    c.setFillColor(colors.white)
    c.setFont("Helvetica-Bold", 44); c.drawString(0.9 * inch, H - 2.0 * inch, "FRAZZLER")
    c.setFont("Helvetica", 15); c.setFillColor(colors.HexColor("#E8DCCB"))
    c.drawString(0.92 * inch, H - 2.45 * inch, "Character Compressor  \u00b7  User Guide")
    path = os.path.join(IMG, "panel.jpg")
    iw = W - 1.8 * inch; ih = iw * 932 / 1688
    c.drawImage(path, 0.9 * inch, H - 3.0 * inch - ih, width=iw, height=ih)
    c.setFont("Helvetica-Bold", 12); c.setFillColor(colors.white)
    c.drawString(0.9 * inch, 1.2 * inch, "HUMBLE BEXAR AUDIO")
    c.setFont("Helvetica", 10); c.setFillColor(colors.HexColor("#B9B0A6"))
    c.drawString(0.9 * inch, 0.95 * inch, f"Version {VERSION}  \u00b7  macOS (AU, VST3)  \u00b7  Windows (VST3)  \u00b7  iOS / iPadOS (AUv3)")
    c.restoreState()


def normal_page(c, doc):
    W, H = letter
    c.saveState()
    c.setStrokeColor(RULE); c.setLineWidth(0.6)
    c.line(0.85 * inch, H - 0.6 * inch, W - 0.85 * inch, H - 0.6 * inch)
    c.setFont("Helvetica-Bold", 8.5); c.setFillColor(ORANGE)
    c.drawString(0.85 * inch, H - 0.52 * inch, "FRAZZLER")
    c.setFont("Helvetica", 8.5); c.setFillColor(GREY)
    c.drawRightString(W - 0.85 * inch, H - 0.52 * inch, "User Guide")
    c.drawString(0.85 * inch, 0.5 * inch, "Humble Bexar Audio")
    c.drawRightString(W - 0.85 * inch, 0.5 * inch, f"{doc.page}")
    c.restoreState()


doc = BaseDocTemplate(OUT, pagesize=letter, title="Frazzler User Guide", author="Humble Bexar Audio",
                      subject="Frazzler character compressor", leftMargin=0.85 * inch, rightMargin=0.85 * inch,
                      topMargin=0.85 * inch, bottomMargin=0.8 * inch)
frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
doc.addPageTemplates([PageTemplate(id="cover", frames=[frame], onPage=cover_page),
                      PageTemplate(id="normal", frames=[frame], onPage=normal_page)])
FW = doc.width

s = [NextPageTemplate("normal"), PageBreak()]

# --- 1. Welcome ---------------------------------------------------------------------------------
s += [P("Welcome", h1),
      P("Frazzler is a character compressor. It can be a gentle, smooth leveller, an aggressive "
        "room-crushing limiter or a box of tube and tape colour, and it's quick to get a big sound out of it. "
        "This guide covers installing it, every control on the panel, some starting settings and what to do "
        "if something doesn't work."),
      P("What's in the box", h3)]
s += B(["<b>macOS:</b> Audio Unit (AU) and VST3, for Apple Silicon and Intel Macs running macOS 10.13 (High Sierra) or later.",
        "<b>Windows:</b> 64-bit VST3 for Windows 10 or 11.",
        "<b>iPhone and iPad:</b> AUv3, for iOS / iPadOS 15 or later, plus a stand-alone Frazzler app.",
        "<b>Mono and stereo:</b> works on mono and stereo tracks and buses."])
s += [P("Contents", h3)]
s += B(["System requirements", "1. Installing", "2. Quick start", "3. The controls", "4. Faceplate finishes and the window",
        "5. Starting points", "6. Troubleshooting", "7. Uninstalling", "8. Specifications"])

# --- 2. Installing ------------------------------------------------------------------------------
s += [PageBreak(), P("System requirements", h1),
      P("Check your computer meets these before installing. On a Mac, open the Apple menu \u203a <b>About This Mac</b> "
        "to see your macOS version and whether you have an Intel or Apple Silicon (M-series) chip."),
      table([["", "Requirement"],
             ["Mac", "macOS 10.13 High Sierra or later: 10.13, 10.14 Mojave, 10.15 Catalina, 11 Big Sur, 12 Monterey, "
                     "13 Ventura, 14 Sonoma, 15 Sequoia and newer. Intel or Apple Silicon (runs natively on both). 64-bit only."],
             ["Mac hosts", "Any Audio Unit (AU) or VST3 host: Logic Pro, GarageBand, Ableton Live, Cubase, Studio One, Reaper, "
                           "Bitwig, FL Studio and others, in their 64-bit versions."],
             ["Windows", "Windows 10 or 11, 64-bit. Any VST3 host."],
             ["iPhone and iPad", "iOS / iPadOS 15 or later. Any AUv3 host, such as GarageBand, Logic Pro for iPad, AUM or Cubasis."],
             ["Screen", "844 \u00d7 466 pixels or more. The window scales from half size (844 \u00d7 466) to full size (1688 \u00d7 932)."],
             ["Disk space", "About 60 MB."],
             ["Not supported", "macOS 10.12 Sierra and earlier, 32-bit hosts, and Windows 7/8."]],
            [1.25 * inch, FW - 1.25 * inch]),
      Spacer(1, 8),
      P("The Mac installer itself opens on all of these macOS versions. It installs the plug-ins for every user on the Mac, "
        "so it asks for an administrator password.", small)]
s += [PageBreak(), P("1. Installing", h1), P("macOS", h2)]
s += N(["Double-click <b>Frazzler-1.1.0-macOS.pkg</b> and follow the steps. It installs the AU and VST3 for every user on the Mac.",
        "If macOS says the installer can't be opened because it's from an unidentified developer, open "
        "<b>System Settings \u203a Privacy &amp; Security</b>, scroll down and click <b>Open Anyway</b>, then run the installer again.",
        "Restart your DAW."])
s += [P("The plug-ins are installed here:", body),
      P("/Library/Audio/Plug-Ins/Components/Frazzler.component<br/>/Library/Audio/Plug-Ins/VST3/Frazzler.vst3", code),
      P("This guide is installed to <b>/Applications/Humble Bexar Audio/</b>.", body),
      P("Logic Pro and GarageBand", h3)]
s += N(["Restart Logic. It checks new Audio Units when it starts.",
        "On a channel strip, click an empty <b>Audio FX</b> slot and choose <b>Audio Units \u203a Humble Bexar Audio \u203a Frazzler</b>.",
        "If Frazzler isn't listed, open <b>Logic Pro \u203a Settings \u203a Plug-in Manager</b>, select Frazzler and click "
        "<b>Reset &amp; Rescan Selection</b>."])
s += [P("Other DAWs", h3),
      P("Ableton Live, Cubase, Studio One, Reaper, Bitwig and FL Studio find the VST3 automatically. If your DAW "
        "doesn't list it, run its plug-in rescan. Ableton Live can also use the AU version on a Mac."),
      P("Windows", h2)]
s += N(["Double-click <b>Frazzler-1.1.0-Windows-Setup.exe</b>.",
        "If Windows SmartScreen shows \u201cWindows protected your PC\u201d, click <b>More info</b>, then <b>Run anyway</b>.",
        "Follow the steps. The VST3 is installed for all users, and the last page can open this guide.",
        "Open your DAW and rescan plug-ins if Frazzler doesn't appear."])
s += [P("C:\\Program Files\\Common Files\\VST3\\Frazzler.vst3", code),
      P("This guide is installed to <b>C:\\Program Files\\Humble Bexar Audio\\Frazzler\\</b> and added to the Start menu.", body),
      P("iPhone and iPad", h2),
      P("On iPhone and iPad, Frazzler comes as an app. Once the app is installed, its AUv3 plug-in is available in "
        "GarageBand, Logic Pro for iPad, AUM, Cubasis and other AUv3 hosts. If you got Frazzler from TestFlight "
        "or the App Store, install it there and skip to step 3.")]
s += N(["<b>Install the app.</b> If you're building it yourself, follow \u201cBuilding for iPhone and iPad\u201d in the "
        "project's README. It needs a Mac with Xcode, and a free or paid Apple developer account.",
        "Open <b>Frazzler</b> once on the device. This registers the AUv3 with iOS. Allow microphone access if you want "
        "to use the stand-alone app.",
        "In your host, add an effect and choose <b>Audio Units \u203a Humble Bexar Audio \u203a Frazzler</b>. In GarageBand, "
        "open a track's <b>Controls \u203a Plug-ins &amp; EQ \u203a Edit</b> and tap an empty slot."])
s += [P("Apps installed from Xcode with a free Apple account stop opening after 7 days. Reinstall from Xcode, or use "
        "TestFlight or a paid developer account for longer.", small)]

# --- 3. Quick start -----------------------------------------------------------------------------
s += [Spacer(1, 10), P("2. Quick start", h1),
      picture("panel.jpg", FW, "The Frazzler panel (Silver finish)")]
s += N(["Insert Frazzler on a track or bus. It opens at 4:1, with Input at 0 dB, so nothing is being compressed yet.",
        "Play your audio and turn <b>INPUT</b> up. Frazzler's threshold is fixed, so more input means more compression. "
        "Watch the <b>GAIN REDUCTION</b> meter: 3\u20136 dB is gentle, 10 dB and up is heavy.",
        "Choose a <b>RATIO</b>. Low ratios are smooth, high ratios are firm, and NUKE is a brick wall.",
        "Set <b>ATTACK</b> and <b>RELEASE</b> (see below), then use <b>OUTPUT</b> to bring the level back up to "
        "where it was. Matching the level makes it easier to judge what the compression is doing.",
        "Try <b>DIST 2</b> or <b>DIST 3</b> for colour, and turn <b>MIX</b> down for parallel compression.",
        "If hiss between notes gets louder as you turn INPUT up, set <b>GATE</b> to LOW or MED."])
s += [P("Using the controls", h3)]
s += B(["<b>Knobs:</b> drag up or down. Double-click to go back to the default. With a knob selected, the arrow keys move it in small steps.",
        "<b>Buttons:</b> click to choose. The LED above the button lights up.",
        "<b>Readouts:</b> the amber boxes show each knob's exact value.",
        "<b>Automation:</b> every control except the faceplate finish can be automated in your DAW."])

# --- 4. Controls --------------------------------------------------------------------------------
s += [Spacer(1, 10), P("3. The controls", h1), P("Knobs", h2),
      table([["Control", "Range", "What it does"],
             ["INPUT", "0 to +30 dB", "Drives the signal into Frazzler's fixed threshold (\u221218 dBFS). More input = more compression and more colour."],
             ["ATTACK", "50 \u00b5s to 30 ms", "How quickly compression grabs. Fast settings tame peaks and transients, and at the very fastest they add grit to bass on purpose. Slow settings let the punch through."],
             ["RELEASE", "50 ms to 3.5 s", "How quickly compression lets go. Release slows down automatically when compression is heavy, which keeps it smooth."],
             ["OUTPUT", "\u221224 to +24 dB", "Make-up gain after compression."],
             ["MIX", "0 to 100 %", "Blends the uncompressed signal with the compressed one (parallel compression). At 0 % you hear only the dry signal."]],
            [0.95 * inch, 1.15 * inch, FW - 2.1 * inch]),
      P("Ratio", h2),
      table([["Setting", "Character"],
             ["1:1", "No compression at all, only Frazzler's colour from INPUT and CHARACTER. Use it as a saturator."],
             ["2:1, 3:1", "Very soft knee. Smooth and musical, and the ratio gets firmer the harder you push it. Good for mix buses and gentle levelling."],
             ["4:1, 6:1", "General-purpose compression for vocals, bass and instruments."],
             ["10:1", "Firm, with a slow, smooth release under heavy compression, a little like an optical compressor. Great on vocals and bass."],
             ["20:1", "Limiting. Hard knee and tight control."],
             ["NUKE", "Brick-wall limiting with an even faster grab. Made for smashed drum rooms and extreme effects."],
             ["LINK", "Stereo link (green LED). When on, both channels are compressed together so the stereo image stays put. Turn it off to compress left and right separately."]],
            [0.95 * inch, FW - 0.95 * inch]),
      P("Detector", h2),
      P("These buttons change what the compressor <i>listens to</i>, not what you hear."),
      table([["Setting", "What it does"],
             ["NORMAL", "Reacts to the full signal."],
             ["HP", "Ignores low frequencies (high-pass at 100 Hz) so kick and bass don't make the whole mix pump. Good on buses and full mixes."],
             ["BAND", "Listens extra hard around 6.5 kHz (+8 dB), so it reacts to sibilance. Use with a fast attack and short release as a de-esser."],
             ["HP+BAND", "Both at once."]],
            [0.95 * inch, FW - 0.95 * inch]),
      P("Character", h2),
      table([["Setting", "Sound"],
             ["CLEAN", "Transparent, with a touch of warmth and a soft limit near full scale to stop harsh clipping."],
             ["DIST 2", "Tube-style colour, mostly second harmonic. Thick and warm. It gets stronger as you turn up INPUT."],
             ["DIST 3", "Tape-style colour, mostly third harmonic. Edgier and more present. It also gets stronger with INPUT."]],
            [0.95 * inch, FW - 0.95 * inch]),
      P("Noise gate", h2),
      P("Because Frazzler's threshold is fixed, turning up INPUT also turns up the quiet gaps between notes, where "
        "nothing is loud enough to be compressed. Any hiss, hum or room noise in those gaps comes up by the full amount. "
        "The <b>GATE</b> buttons in the middle of the bottom row keep those gaps quiet."),
      table([["Setting", "What it does"],
             ["OFF", "No gate. The gaps get the full INPUT and OUTPUT gain. This is the default."],
             ["LOW", "Quiets very low hiss (below about \u221264 dBFS before INPUT). Leaves soft tails and room sound alone."],
             ["MED", "Quiets typical home-studio noise (below about \u221256 dBFS). Still leaves normal reverb tails alone."],
             ["HIGH", "Quiets louder noise floors (below about \u221248 dBFS). Can shorten very quiet tails, so use it only when you need it."]],
            [0.95 * inch, FW - 0.95 * inch]),
      Spacer(1, 4),
      P("The gate listens to the signal as it arrives, before INPUT, so turning INPUT up doesn't change when it closes. It opens "
        "in about 1 ms, holds for 50 ms after a sound ends, then fades the gap down smoothly. It never changes the notes "
        "themselves. The LED next to GATE lights while the gate is quieting a gap."),
      P("Power, lamp and meter", h2)]
s += B(["<b>Power switch (top right):</b> flick it down to bypass Frazzler. The red lamp goes out and the lights dim. "
        "Bypass is click-free and keeps the timing identical, so you can compare in and out fairly.",
        "<b>GAIN REDUCTION meter:</b> shows how much Frazzler is turning the signal down, from 0 to 24 dB. Amber is "
        "gentle, orange is heavy and red is very heavy."])

# --- 5. Finishes & window -------------------------------------------------------------------------
s += [Spacer(1, 10), P("4. Faceplate finishes and the window", h1),
      P("Choose a finish by clicking one of the eight small round <b>FINISH</b> swatches at the bottom left of the faceplate. "
        "The selected swatch has an amber ring, and the finish\u2019s name is shown next to the swatches. You can also right-click "
        "anywhere on the faceplate, or click the FRAZZLER logo, for the same choices."),
      picture("bottom.jpg", FW, "The FINISH swatches (bottom left), the GATE buttons (middle) and the Humble Bexar Audio engraving"),
      P("Six finishes are brushed metal. The two Polished Enamel finishes are smooth, glossy painted plates instead.", body),
      table([["Finish", "Look"],
             ["Silver", "Brushed aluminium, black lettering, aluminium knob caps. This is the default."],
             ["Gunmetal Blue", "Dark blued steel, white lettering, blued-steel knob caps."],
             ["Burnt Orange", "Brushed burnt-orange metal, white lettering, bronze knob caps."],
             ["Vintage", "Champagne brass with darker edges, dark brown lettering and brass knob caps."],
             ["Glacier Blue", "Pale icy-blue brushed aluminium, navy lettering, satin aluminium knob caps."],
             ["Pecan", "Warm brown brushed metal, cream lettering, dark bronze knob caps."],
             ["Polished Enamel Cream", "Smooth glossy cream enamel, dark brown lettering, chrome knob caps."],
             ["Polished Enamel Black", "Smooth glossy black enamel, cream lettering, chrome knob caps."]],
            [1.6 * inch, FW - 1.6 * inch]),
      picture("finishes.jpg", FW * 0.80, "All eight finishes, in the order of the swatches: left to right, top to bottom"),
      Spacer(1, 6)]
s += B(["The finish only changes the look. It never changes the sound.",
        "It's saved with your session, and the last one you choose becomes the default for new instances.",
        "<b>Resizing:</b> drag the bottom-right corner of the window. It scales from half size up to full size and keeps its shape."])

# --- 6. Starting points ---------------------------------------------------------------------------
s += [Spacer(1, 10), P("5. Starting points", h1),
      P("These are starting places, not rules. Set INPUT until the meter shows about the amount of compression given, "
        "then adjust by ear."),
      table([["Use", "Settings"],
             ["Drum room smash", "NUKE \u00b7 Attack 0.1 ms \u00b7 Release 400 ms \u00b7 Input about +20 dB \u00b7 DIST 3 \u00b7 Mix 40 %"],
             ["Vocal control", "4:1 or 6:1 \u00b7 Attack 5 ms \u00b7 Release 200 ms \u00b7 Detector HP \u00b7 4\u20136 dB of gain reduction"],
             ["Smooth vocal / bass", "10:1 \u00b7 Attack 10 ms \u00b7 Release 400 ms \u00b7 5\u20138 dB of gain reduction"],
             ["De-essing", "6:1 \u00b7 Detector BAND \u00b7 Attack 0.5 ms \u00b7 Release 100 ms \u00b7 Input just high enough that only the \u201cs\u201d sounds trigger it"],
             ["Mix bus glue", "2:1 \u00b7 Attack 10\u201330 ms \u00b7 Release 300 ms \u00b7 Detector HP \u00b7 LINK on \u00b7 1\u20133 dB of gain reduction"],
             ["Bass grit, no compression", "1:1 \u00b7 DIST 2 \u00b7 Input up until it growls \u00b7 Output down to match the level"],
             ["Punchy snare / kick", "4:1 \u00b7 Attack 15\u201330 ms (lets the hit through) \u00b7 Release 80\u2013150 ms \u00b7 3\u20136 dB"],
             ["Parallel drum bus", "20:1 \u00b7 Attack 1 ms \u00b7 Release 250 ms \u00b7 DIST 2 \u00b7 heavy reduction \u00b7 Mix 25\u201340 %"]],
            [1.55 * inch, FW - 1.55 * inch]),
      P("Tips", h3)]
s += B(["Match the level with OUTPUT before judging a setting, because louder always sounds \u201cbetter\u201d.",
        "If the low end pumps, switch the Detector to HP.",
        "For more colour without more squash, use 1:1 or lower ratios with DIST 2 or DIST 3, and turn INPUT up.",
        "Very fast attack on bass or kick adds deliberate distortion. Slow the attack down for a cleaner low end."])

# --- 7. Troubleshooting ---------------------------------------------------------------------------
s += [Spacer(1, 10), P("6. Troubleshooting", h1),
      table([["Problem", "Fix"],
             ["Frazzler doesn't show up in Logic", "Restart Logic. Then open Logic Pro \u203a Settings \u203a Plug-in Manager, select Frazzler and click Reset &amp; Rescan Selection."],
             ["It doesn't show up in another DAW", "Run the DAW's plug-in rescan. Check that its VST3 folder includes the standard VST3 location (shown in section 1)."],
             ["macOS won't open the installer", "System Settings \u203a Privacy &amp; Security \u203a Open Anyway, then run it again. On macOS 10.13 to 12, it's System Preferences \u203a Security &amp; Privacy \u203a General \u203a Open Anyway."],
             ["Frazzler won't load on an older Mac", "Frazzler needs macOS 10.13 High Sierra or later. To check, open the Apple menu \u203a About This Mac. On 10.12 or earlier it can't run; updating macOS (if your Mac supports it) fixes this."],
             ["Windows blocks the installer", "On the SmartScreen message, click More info, then Run anyway."],
             ["No sound change", "Check the power switch is up and the red lamp is on, MIX isn't at 0 % and the ratio isn't 1:1 (unless you want colour only). Turn INPUT up until the meter moves."],
             ["Too much distortion", "Choose CLEAN, lower INPUT, or slow the ATTACK. Very fast attack on low notes distorts by design."],
             ["Hiss or noise gets louder when I turn up INPUT or OUTPUT", "Frazzler doesn't add noise; it raises the noise already in the recording. Quiet gaps aren't compressed, so INPUT turns them up by its full amount, and OUTPUT turns everything up. Set GATE to LOW or MED to keep the gaps quiet. Also try less INPUT with a higher ratio for the same amount of compression."],
             ["Too loud after compression", "Turn OUTPUT down. Remember that INPUT raises the level as well as the compression."],
             ["The window is too big or small", "Drag the window's bottom-right corner."],
             ["On iPhone/iPad the plug-in isn't listed", "Open the Frazzler app once, then restart the host. Apps installed from Xcode with a free account expire after 7 days, so reinstall them."],
             ["An old session opens with a different finish", "Sessions saved before the finishes existed open in Silver. Choose your finish again and save."]],
            [1.9 * inch, FW - 1.9 * inch])]

# --- 8. Uninstalling ------------------------------------------------------------------------------
s += [P("7. Uninstalling", h1), P("macOS", h3), P("Delete these files and folders, then restart your DAW:")]
s += [P("/Library/Audio/Plug-Ins/Components/Frazzler.component<br/>/Library/Audio/Plug-Ins/VST3/Frazzler.vst3<br/>"
        "/Applications/Humble Bexar Audio/Frazzler User Guide.pdf<br/>"
        "~/Library/Application Support/Humble Bexar Audio/Frazzler.settings", code),
      P("Windows", h3),
      P("Open <b>Settings \u203a Apps \u203a Installed apps</b>, find <b>Frazzler</b> and choose <b>Uninstall</b>."),
      P("iPhone and iPad", h3),
      P("Delete the Frazzler app. Its plug-in is removed with it.")]

# --- 9. Specs -----------------------------------------------------------------------------------
s += [PageBreak(), P("8. Specifications", h1),
      table([["", ""],
             ["Formats", "macOS: AU, VST3, stand-alone app (universal: Apple Silicon and Intel, macOS 10.13 or later)<br/>"
                         "Windows: VST3, 64-bit (Windows 10/11)<br/>iOS / iPadOS: AUv3 and app (iOS 15+)"],
             ["Channels", "Mono or stereo, in = out"],
             ["Threshold", "Fixed at \u221218 dBFS (set the amount with INPUT)"],
             ["Ratios", "1:1, 2:1, 3:1, 4:1, 6:1, 10:1, 20:1, NUKE"],
             ["Attack / release", "50 \u00b5s to 30 ms / 50 ms to 3.5 s, program-dependent release"],
             ["Detector", "Normal, high-pass (100 Hz, 6 dB/oct), band emphasis (+8 dB at 6.5 kHz), or both"],
             ["Character", "Clean, Dist 2 (second harmonic), Dist 3 (third harmonic)"],
             ["Processing", "2\u00d7 oversampling for alias-free distortion. Latency is a few samples and is reported to your DAW automatically."],
             ["Sample rates", "Any rate your DAW or device runs at"],
             ["Noise gate", "Off, Low (\u221264 dBFS), Med (\u221256 dBFS), High (\u221248 dBFS). 1:3 downward expansion, up to 40 dB, 50 ms hold."],
             ["Bypass", "Click-free power switch, latency-matched"],
             ["Faceplate", "Eight finishes: Silver, Gunmetal Blue, Burnt Orange, Vintage, Glacier Blue, Pecan, Polished Enamel Cream and Polished Enamel Black. Resizable from 50 % to 100 %."]],
            [1.35 * inch, FW - 1.35 * inch], header=False),
      Spacer(1, 18),
      P("Credits", h3),
      P("Frazzler is designed and made by Humble Bexar Audio. Built with JUCE. The knob numbers use the Oswald "
        "typeface (SIL Open Font License 1.1).", small),
      P("Frazzler is an original design inspired by classic character compressors. It is not affiliated with, or "
        "endorsed by, any other manufacturer.", small)]

doc.build(s)
print("wrote", OUT)
