# ==================================================================================================
# Title:      Pinball3D_Art.py
# Author:     G. Friedrich
# Purpose:    Paints the playfield (Playfield.png): nebula, comet, planet, labels and the lamps that
#             are switched off. The light of the lamps comes from Pinball3D_Render.py.
# Notes:      - python Pinball3D_Art.py. Needs Microsoft Edge to turn the drawing into a picture.
# ==================================================================================================
import math, os, random, subprocess, sys, tempfile
from Pinball3D_Layout import LAMPS, COMET, WIDE

EDGE = r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
HERE = os.path.dirname(os.path.abspath(__file__))
random.seed(5)
X = lambda x: 100*x                                     # 100 dots per unit, the picture has twice as many
Y = lambda y: 2000 - 100*y
COLORS = dict(ice='#8ff2ff', orange='#ffb347', lime='#c8ff5a', white='#f4fbff', red='#ff8a3c')
lamps = ''
for shape, x, y, a, c in LAMPS.values():
    if shape == 'disc':
        lamps += f'<circle cx="{X(x)}" cy="{Y(y)}" r="{a*100}" fill="{COLORS[c]}"/>'
    elif shape == 'arrow':
        lamps += f'<path transform="translate({X(x)} {Y(y)}) rotate({a})" d="M0-46 34 4 14 4 14 40-14 40-14 4-34 4Z" fill="{COLORS[c]}"/>'
stars = ''.join(f'<circle cx="{random.random()*1000:.0f}" cy="{random.random()*2000:.0f}" r="{random.choice([.8,1.2,1.6,2.6])}" fill="#fff" opacity="{random.uniform(.3,1):.2f}"/>' for _ in range(520))
bands = ''.join(f'<ellipse cx="455" cy="{1325-112+i*22}" rx="150" ry="{random.choice([5,8,12])}" fill="{random.choice(["#f3d9a8","#8a6a4a","#fff0d0","#c08a50","#5d4a44"])}" opacity=".55"/>' for i in range(11))
def label(t, x, y, s=20, r=0):
    return f'<text transform="translate({X(x)} {Y(y)}) rotate({r})" font-size="{s}" fill="#dff" text-anchor="middle">{t}</text>'
labels = (label('RADAR', .68, 9.0) + label('DRILL RAMP', 2.5, 8.1, 17, -8) + label('TUG RAIL', 6.75, 8.25, 20, 10) +
          label('CARGO', 5.72, 9.05, 18, 8) + label('COMET', COMET[0], 9.05) + label('ORBIT', 8.4, 9.0) + label('DOCK', 3.0, 12.5, 18) + label('BALL SAVE', 4.55, 4.0, 15) + label('AIRLOCK', .62, 4.35, 14, -90) + label('AIRLOCK', WIDE - .62, 4.35, 14, 90))
labels += ''.join(label(a, x, 16.6, 30) for a, x in zip('ICE', (4.6, 5.6, 6.6)))
cx, cy = X(COMET[0]), Y(COMET[1] - .1)
tail = ''.join(f'<path d="M{cx} {cy} Q{640+i*40} {600-i*30} {760+i*70} {60-i*60}" stroke="{c}" stroke-width="{w}" fill="none" opacity="{o}" filter="url(#b{b})"/>'
               for i, (c, w, o, b) in enumerate([('#3be0ff',210,.35,3), ('#9af6ff',110,.45,3), ('#ffffff',22,.5,2)]))
html = f'''<html><body style="margin:0;background:#000"><svg xmlns="http://www.w3.org/2000/svg" width="1000" height="2000" viewBox="0 0 1000 2000" style="display:block" font-family="Arial" font-weight="700" letter-spacing="2">
<defs><linearGradient id="g" x2="0" y2="1"><stop stop-color="#0a4a66"/><stop offset=".45" stop-color="#0b2a55"/><stop offset=".75" stop-color="#0b2148"/><stop offset="1" stop-color="#060f26"/></linearGradient>
<radialGradient id="n1"><stop stop-color="#1fc7d6" stop-opacity=".75"/><stop offset="1" stop-color="#1fc7d6" stop-opacity="0"/></radialGradient>
<radialGradient id="n2"><stop stop-color="#1c5fb0" stop-opacity=".7"/><stop offset="1" stop-color="#1c5fb0" stop-opacity="0"/></radialGradient>
<radialGradient id="pl" cx=".32" cy=".28" r=".85"><stop stop-color="#fff3d6"/><stop offset=".45" stop-color="#d9a765"/><stop offset="1" stop-color="#2a2230"/></radialGradient>
<filter id="b2" x="-1" y="-1" width="3" height="3"><feGaussianBlur stdDeviation="10"/></filter><filter id="b3" x="-1" y="-1" width="3" height="3"><feGaussianBlur stdDeviation="34"/></filter>
<filter id="nz" x="0" y="0" width="1" height="1"><feTurbulence type="fractalNoise" baseFrequency=".006 .004" numOctaves="6" seed="8"/><feColorMatrix values="0 0 0 0 .55  0 0 0 0 .9  0 0 0 0 1  2.6 0 0 0 -1.25"/></filter>
<filter id="nz2" x="0" y="0" width="1" height="1"><feTurbulence type="fractalNoise" baseFrequency=".005" numOctaves="6" seed="31"/><feColorMatrix values="0 0 0 0 .25  0 0 0 0 .5  0 0 0 0 .85  0 2.8 0 0 -1.4"/></filter>
<clipPath id="pc"><circle cx="455" cy="1325" r="112"/></clipPath></defs>
<rect width="1000" height="2000" fill="url(#g)"/><ellipse cx="250" cy="900" rx="480" ry="620" fill="url(#n1)"/><ellipse cx="760" cy="1250" rx="460" ry="560" fill="url(#n2)"/><ellipse cx="620" cy="300" rx="560" ry="380" fill="url(#n1)"/>
<rect width="1000" height="2000" filter="url(#nz)" opacity=".4"/><rect width="1000" height="2000" filter="url(#nz2)" opacity=".5"/>{stars}{tail}
<g fill="none" stroke="#aef4ff" opacity=".55"><circle cx="455" cy="1325" r="172" stroke-width="3"/><circle cx="455" cy="1325" r="104" stroke-width="2"/><circle cx="455" cy="1325" r="225" stroke-width="2" stroke-dasharray="4 12"/><circle cx="{cx}" cy="{cy}" r="128" stroke-width="4"/><circle cx="{cx}" cy="{cy}" r="148" stroke-width="2" stroke-dasharray="20 9"/><circle cx="530" cy="480" r="215" stroke-width="3" stroke-dasharray="40 14"/></g>
<circle cx="455" cy="1325" r="112" fill="url(#pl)"/><g clip-path="url(#pc)">{bands}<circle cx="520" cy="1390" r="150" fill="none" stroke="#0a1020" stroke-width="90" opacity=".55" filter="url(#b2)"/></g><ellipse cx="455" cy="1325" rx="165" ry="30" fill="none" stroke="#fff3dc" stroke-width="9" opacity=".85" transform="rotate(-18 455 1325)" stroke-dasharray="390 260" stroke-dashoffset="-20"/>{labels}
<g fill-opacity=".28" stroke="#eaffff" stroke-width="5">{lamps}</g></svg></body></html>'''
folder = tempfile.mkdtemp()
page = os.path.join(folder, 'page.html')
open(page, 'w', encoding='utf-8').write(html)
subprocess.run([EDGE, '--headless', '--disable-gpu', '--hide-scrollbars', '--user-data-dir=' + os.path.join(folder, 'profile'), '--force-device-scale-factor=2',
                '--window-size=1000,2000', '--screenshot=' + os.path.join(HERE, 'Playfield.png'), 'file:///' + page.replace('\\', '/')], check=True, timeout=120)
