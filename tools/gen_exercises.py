#!/usr/bin/env python3
"""Catalogue d'exercices et poses animées -> src/c/exercises_data.h + config/exercises.json.

Boîte 100 x 100, y vers le bas, sol à y=95, personnage de profil tourné vers la droite.
On décrit hanches, angle du buste, mains et pieds ; coudes et genoux sont calculés (IK à deux
segments), donc les membres gardent leur longueur pendant tout le mouvement.
"""
import json, math, os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TORSO, NECK, UARM, FARM, THIGH, SHIN = 26, 10, 14, 14, 20, 20

def polar(o, ang, r):
    a = math.radians(ang)
    return (o[0] + r * math.cos(a), o[1] - r * math.sin(a))

def ik(p, t, l1, l2, bend):
    dx, dy = t[0] - p[0], t[1] - p[1]
    d = math.hypot(dx, dy) or 1e-6
    r = max(abs(l1 - l2) + .01, min(d, l1 + l2 - .01))
    ux, uy = dx / d, dy / d
    a = (l1 * l1 - l2 * l2 + r * r) / (2 * r)
    h = math.sqrt(max(0, l1 * l1 - a * a))
    return ((p[0] + ux * a + uy * h * bend, p[1] + uy * a - ux * h * bend),
            (p[0] + ux * r, p[1] + uy * r))

def K(hip, tor, **k):
    """hands/feet absolus, ou hp/fp = (angle, distance) depuis cou/hanches, ou hrel dans l'axe du buste.
    Suffixe 2 = membre éloigné (par défaut identique au membre proche).
    sh, hw = demi-largeur des épaules et des hanches : le membre part alors de l'épaule ou de la hanche dessinée.
    el = coude imposé, avec la main ; phi = rotation du buste en degrés (positif : vers nous)."""
    return dict(hip=hip, tor=tor, **k)

def solve(k, s, front):
    hip = k['hip']; neck = polar(hip, k['tor'], TORSO * s)
    head = polar(neck, k.get('head', k['tor']), NECK * s)
    out = [head, neck, hip]
    for side in ('', '2'):
        g = lambda n, d=None: k.get(n + side, k.get(n, d)) if side else k.get(n, d)
        mir = front and side and not any(n + '2' in k for n in ('hands', 'feet'))
        w = k.get('sh', 0) * s; a = math.radians(k['tor'] + 90)
        if side and not mir: w = -w
        S0 = (neck[0] + w * math.cos(a), neck[1] - w * math.sin(a))
        if 'hp' in k: hand = polar(S0, *g('hp'))
        elif 'hrel' in k:
            al, pe = g('hrel'); a = math.radians(k['tor'])
            hand = (neck[0] + al * math.cos(a) + pe * math.sin(a), neck[1] - al * math.sin(a) + pe * math.cos(a))
        else: hand = g('hands')
        wh = k.get('hw', 0) * (-1 if side and not mir else 1); HP = (hip[0] + wh * math.cos(a), hip[1] - wh * math.sin(a))
        foot = polar(HP, *g('fp')) if 'fp' in k else g('feet')
        el, ha = ik(S0, hand, UARM * s, FARM * s, g('eb', -1))
        kn, fo = ik(HP, foot, THIGH * s, SHIN * s, g('kb', 1))
        if 'el' + side in k: el, ha = k['el' + side], k['hands' + side]
        t = g('toe', (-4, 2) if front else (7, 1)); to = (fo[0] + t[0], fo[1] + t[1])
        limb = [el, ha, kn, fo, to]
        if mir: limb = [(100 - x, y) for x, y in limb]
        out += limb
    return out

def mix(a, b, t):
    if isinstance(a, tuple): return tuple(mix(x, y, t) for x, y in zip(a, b))
    return a + (b - a) * t

def frames(e):
    keys, n = e['keys'], e.get('n', 12)
    if len(keys) == 1: n = 1
    res = []; e['phis'] = []
    for i in range(n):
        u = i * len(keys) / n; j = int(u); t = u - j
        if not e.get('linear'): t = (1 - math.cos(math.pi * t)) / 2
        a, b = keys[j], keys[(j + 1) % len(keys)]
        k = {q: mix(a[q], b.get(q, a[q]), t) for q in a}
        e['phis'].append(round(k.get('phi', 0)))
        pts = solve(k, e.get('s', 1), e.get('front', False))
        res.append([max(-20, min(120, round(v))) for p in pts for v in p])
    return res

def plank(foot, ang, hand, **k):
    hip = polar(foot, ang, 40)
    k.setdefault('toe', (2, 5))
    return K(hip, ang, hands=hand, feet=foot, **k)

FLOOR = (0, 97, 100, 97)
RUN = [(64, 87), (49, 93), (27, 85), (40, 73)]
WALK = [(62, 91), (50, 94), (36, 91), (45, 87)]
def gait(L, hip, tor, arms):
    toes = [(6, -3), (7, 1), (3, 6), (3, 6)]
    return [K(hip if i % 2 else (hip[0], hip[1] + 1), tor, feet=L[i], feet2=L[(i + 2) % 4], toe=toes[i], toe2=toes[(i + 2) % 4],
              hands=arms[i], hands2=arms[(i + 2) % 4]) for i in range(4)]
squat_up = K((49, 54), 88, hands=(76, 32), feet=(50, 93))
squat_dn = K((33, 73), 58, hands=(74, 50), feet=(50, 93))
hold_sq = K((36, 74), -8, hands=(66, 94), feet=(50, 93), head=20)
top = plank((13, 88), 20, (74, 95))
row = lambda a: plank((10, 92), a, (66, 45), toe=(0, -7), head=a)
BAR = (14, 13, 86, 13)

def TW(phi):  # twist russe : buste tourné de phi, les mains suivent
    c, sn = math.cos(math.radians(phi)), math.sin(math.radians(phi)); tor = 117
    neck = polar((40, 91), tor, TORSO); h = polar(neck, tor - 105, 4 + 19 * c); hand = (h[0], h[1] + 13 * abs(sn))
    return K((40, 91), tor, sh=6 * sn, phi=phi, hands=hand, hands2=(hand[0] + 1, hand[1]), eb=-.8, eb2=-.8, fp=(13, 40), toe=(5, -5))

# (id, nom anglais, nom français, groupe, mode par défaut, période ms, description)
GROUPS = {'Poussée': 'Push', 'Tirage': 'Pull', 'Jambes': 'Legs', 'Gainage': 'Core holds', 'Abdos': 'Abs', 'Cardio': 'Cardio', 'Course': 'Running', 'Autre': 'Other'}
R, T, D = 'reps', 'time', 'dist'
EX = [
 (1, "Push-ups", "Pompes", "Poussée", R, 1800, dict(keys=[top, plank((13, 88), 2, (74, 95))])),
 (2, "Diamond push-ups", "Pompes diamant", "Poussée", R, 1900, dict(keys=[plank((13, 88), 21, (68, 95)), plank((13, 88), 2, (68, 95))])),
 (3, "Decline push-ups", "Pompes déclinées", "Poussée", R, 1900, dict(keys=[plank((12, 72), 4, (76, 95)), plank((12, 72), -13, (74, 95))], props=[(2, 79, 20, 79), (4, 79, 4, 96), (18, 79, 18, 96)])),
 (4, "Pike push-ups", "Pompes piquées", "Poussée", R, 2000, dict(keys=[K((46, 55), -42, hands=(80, 94), feet=(29, 90), toe=(3, 4)), K((50, 58), -52, hands=(80, 94), feet=(29, 90), toe=(3, 4))])),
 (5, "Dips", "Dips", "Poussée", R, 2000, dict(keys=[K((47, 50), 86, hands=(50, 51), feet=(35, 80), toe=(-4, 5)), K((43, 66), 68, hands=(50, 51), feet=(31, 93), toe=(-6, 2))], props=[(30, 52, 70, 52), (66, 52, 66, 96)])),
 (6, "Handstand push-ups", "Pompes en équilibre", "Poussée", R, 2200, dict(keys=[K((50, 41), -90, hands=(52, 94), feet=(52, 2), toe=(3, -4)), K((50, 52), -90, hands=(57, 94), feet=(54, 13), toe=(3, -4))], props=[(62, 0, 62, 96)])),
 (10, "Pull-ups", "Tractions", "Tirage", R, 2200, dict(front=True, keys=[K((50, 63), 90, hands=(34, 13), feet=(46, 104), eb=1, kb=-1, toe=(-2, 4)), K((50, 45), 90, hands=(34, 13), feet=(46, 86), eb=1, kb=-1, toe=(-2, 4))], props=[BAR], nofloor=1)),
 (11, "Chin-ups", "Tractions supination", "Tirage", R, 2200, dict(keys=[K((49, 65), 88, hands=(56, 12), feet=(36, 95), toe=(-6, 3)), K((45, 47), 82, hands=(56, 12), feet=(32, 77), toe=(-6, 3))], props=[(48, 11, 66, 11)], nofloor=1)),
 (12, "Inverted rows", "Rowing inversé", "Tirage", R, 2000, dict(keys=[row(18), row(35)], props=[(60, 44, 72, 44), (66, 44, 66, 96)])),
 (13, "Muscle-ups", "Muscle-up", "Tirage", R, 3200, dict(s=.76, n=16, keys=[K((47, 78), 86, hands=(54, 38), feet=(38, 101), toe=(-4, 4)), K((42, 60), 74, hands=(54, 38), feet=(36, 86), toe=(-4, 4)), K((50, 38), 82, hands=(54, 38), feet=(44, 66), toe=(-3, 5)), K((42, 60), 74, hands=(54, 38), feet=(36, 86), toe=(-4, 4))], props=[(46, 38, 64, 38)], nofloor=1)),
 (14, "Dead hang", "Suspension", "Tirage", T, 0, dict(front=True, keys=[K((50, 63), 90, hands=(34, 13), feet=(46, 104), eb=1, kb=-1, toe=(-2, 4))], props=[BAR], nofloor=1)),
 (20, "Squats", "Squats", "Jambes", R, 2200, dict(keys=[squat_up, squat_dn])),
 (21, "Jump squats", "Squats sautés", "Jambes", R, 1900, dict(n=14, keys=[squat_dn, K((49, 42), 88, hands=(40, 38), feet=(50, 81), toe=(4, 6))])),
 (22, "Lunges", "Fentes", "Jambes", R, 2200, dict(keys=[K((48, 58), 90, hands=(51, 54), feet=(69, 93), feet2=(24, 90), toe2=(3, 5)), K((48, 72), 90, hands=(51, 68), feet=(69, 93), feet2=(24, 90), toe2=(3, 5))])),
 (23, "Bulgarian squats", "Squat bulgare", "Jambes", R, 2300, dict(keys=[K((49, 57), 86, hands=(52, 53), feet=(60, 93), feet2=(16, 70), toe2=(-6, 2)), K((44, 73), 78, hands=(47, 69), feet=(60, 93), feet2=(16, 70), toe2=(-6, 2))], props=[(4, 75, 24, 75), (6, 75, 6, 96), (22, 75, 22, 96)])),
 (24, "Pistol squats", "Pistol squat", "Jambes", R, 2600, dict(keys=[K((45, 54), 88, hands=(72, 32), feet=(46, 93), feet2=(66, 87), toe2=(5, -5)), K((32, 78), 54, hands=(74, 55), feet=(46, 93), feet2=(71, 80), toe2=(2, -7))])),
 (25, "Glute bridge", "Pont fessier", "Jambes", R, 2000, dict(keys=[K((47, 91), 180, hands=(46, 94), feet=(74, 93), head=175, eb=1), K((46, 75), 213, hands=(46, 94), feet=(74, 93), head=175, eb=1)])),
 (26, "Calf raises", "Mollets", "Jambes", R, 1600, dict(keys=[K((50, 53), 90, hands=(51, 56), feet=(50, 92), toe=(8, 3)), K((53, 44), 90, hands=(54, 47), feet=(53, 83), toe=(5, 12))])),
 (27, "Wall sit", "Chaise", "Jambes", T, 0, dict(keys=[K((31, 72), 90, hands=(48, 66), feet=(51, 93))], props=[(23, 25, 23, 96)])),
 (30, "Plank", "Gainage", "Gainage", T, 0, dict(keys=[plank((10, 88), 11, (86, 93))])),
 (31, "Side plank", "Gainage latéral", "Gainage", T, 0, dict(front=True, keys=[K(polar((12, 88), 14, 40), 14, sh=6, hw=4, hp=(194, 28), hands2=(88, 94), el2=(78, 93), fp=(194, 40), hp2=(0, 1), toe=(-2, 3), toe2=(-2, 3))])),
 (32, "Hollow hold", "Hollow hold", "Gainage", T, 0, dict(keys=[K((51, 91), 162, hp=(150, 27), fp=(14, 40), toe=(6, -3))])),
 (33, "L-sit", "L-sit", "Gainage", T, 0, dict(keys=[K((41, 80), 90, hands=(44, 82), feet=(81, 76), toe=(3, -6))], props=[(37, 83, 52, 83), (39, 83, 39, 96), (50, 83, 50, 96)])),
 (34, "Superman", "Superman", "Gainage", R, 2200, dict(keys=[K((46, 91), 0, hp=(0, 27), fp=(180, 40), toe=(-6, 1)), K((46, 91), 22, hp=(24, 27), fp=(164, 40), toe=(-6, -1))])),
 (35, "Handstand", "Équilibre", "Gainage", T, 0, dict(keys=[K((50, 41), -90, hands=(50, 94), feet=(50, 2), toe=(1, -5))])),
 (40, "Sit-ups", "Abdos", "Abdos", R, 2200, dict(keys=[K((50, 91), 176, hrel=(9, -6), feet=(80, 92), eb=1), K((50, 91), 66, hrel=(9, -6), feet=(80, 92), eb=1)])),
 (41, "Leg raises", "Relevés de jambes", "Abdos", R, 2400, dict(keys=[K((50, 65), 90, hands=(50, 12), fp=(-90, 34), toe=(3, 5)), K((49, 65), 90, hands=(50, 12), fp=(2, 40), toe=(3, -6))], props=[(38, 11, 62, 11)], nofloor=1)),
 (42, "Knee raises", "Relevés de genoux", "Abdos", R, 2000, dict(keys=[K((50, 65), 90, hands=(50, 12), feet=(48, 100), toe=(3, 5)), K((48, 65), 88, hands=(50, 12), feet=(62, 78), toe=(5, 3))], props=[(38, 11, 62, 11)], nofloor=1)),
 (43, "Mountain climbers", "Mountain climbers", "Cardio", T, 900, dict(n=8, keys=[plank((13, 88), 20, (74, 95), feet2=(50, 90), toe2=(4, 4)), dict(plank((13, 88), 20, (74, 95), feet2=(13, 88), toe2=(2, 5)), feet=(50, 90), toe=(4, 4))])),
 (50, "Burpees", "Burpees", "Cardio", R, 3400, dict(s=.84, n=20, keys=[
   K((46, 60), 88, hands=(49, 60), feet=(47, 93)), K((36, 77), -8, hands=(62, 94), feet=(47, 93), head=20), K(polar((14, 89), 20, 33.6), 20, hands=(66, 95), feet=(14, 89), toe=(2, 5)),
   K((36, 77), -8, hands=(62, 94), feet=(47, 93), head=20), K((47, 51), 90, hands=(49, 6), feet=(47, 84), toe=(4, 6))])),
 (44, "Boat pose", "Bateau", "Gainage", T, 0, dict(keys=[K((47, 91), 163, hp=(-3, 27), fp=(13, 40), toe=(5, -5))])),
 (45, "Russian twists", "Twist russe", "Abdos", R, 2400, dict(tw=1, n=16, keys=[TW(65), TW(0), TW(-65), TW(0)])),
 (46, "Chair sit-ups", "Sit-up en chaise", "Abdos", R, 2200, dict(keys=[K((46, 91), 167, hp=(90, 28), head=138, feet=(69, 72), toe=(3, -7)), K((46, 91), 146, hp=(84, 28), head=128, feet=(69, 72), toe=(3, -7))])),
 (51, "Jumping jacks", "Jumping jacks", "Cardio", T, 1100, dict(front=True, keys=[K((50, 54), 90, sh=6, hp=(255, 28), feet=(47, 93), kb=-1), K((50, 56), 90, sh=6, hp=(106, 28), feet=(33, 92), kb=-1)])),
 (52, "High knees", "Montées de genoux", "Cardio", T, 800, dict(n=8, keys=[K((49, 54), 88, feet=(60, 68), feet2=(50, 93), hands=(42, 50), hands2=(66, 36), toe=(5, 4)), K((49, 54), 88, feet=(50, 93), feet2=(60, 68), hands=(66, 36), hands2=(42, 50), toe2=(5, 4), toe=(7, 1))])),
 (60, "Run", "Course", "Course", T, 760, dict(linear=1, keys=gait(RUN, (49, 53), 80, [(38, 47), (50, 48), (70, 37), (52, 48)]))),
 (61, "Fast run", "Course rapide", "Course", D, 560, dict(linear=1, keys=gait([(70, 84), (49, 93), (21, 82), (38, 68)], (48, 53), 74, [(34, 46), (50, 48), (74, 33), (54, 46)]))),
 (62, "Walk", "Marche", "Course", T, 1200, dict(linear=1, keys=gait(WALK, (50, 54), 89, [(40, 54), (50, 56), (60, 52), (50, 56)]))),
 (0, "Other exercise", "Autre exercice", "Autre", R, 2200, dict(keys=[K((50, 54), 90, hands=(56, 54), feet=(50, 93)), K((50, 54), 90, hands=(62, 30), feet=(50, 93))])),
]

def main():
    cat = []
    c = ['// Généré par tools/gen_exercises.py. Ne pas modifier à la main.', '#pragma once', '#include "exercises.h"', '']
    table = []
    for id_, name, fr_name, group, mode, period, e in EX:
        fr = frames(e); props = list(e.get('props', [])) + ([] if e.get('nofloor') else [FLOOR])
        cat.append(dict(id=id_, name=name, fr=fr_name, group=GROUPS[group], groupFr=group, mode=mode, period=period, front=bool(e.get('front')), scale=e.get('s', 1), props=props, frames=fr, **(dict(phis=e['phis']) if e.get('tw') else {})))
        c.append('static const int8_t F%d[][FIG_COORDS] = {%s};' % (id_, ','.join('{%s}' % ','.join(map(str, f)) for f in fr)))
        c.append('static const int8_t P%d[][4] = {%s};' % (id_, ','.join('{%d,%d,%d,%d}' % p for p in props)))
        if e.get('tw'): c.append('static const int8_t T%d[] = {%s};' % (id_, ','.join(map(str, e['phis']))))
        table.append('  {%d, "%s", "%s", %d, %d, %d, %d, %d, %d, F%d, P%d, %s},' % (id_, name, fr_name, group == 'Course', bool(e.get('front')), round(7 * e.get('s', 1)), len(fr), len(props), period, id_, id_, 'T%d' % id_ if e.get('tw') else '0'))
    c += ['', 'static const Exercise EXERCISES[] = {'] + table + ['};', '']
    open(f'{ROOT}/src/c/exercises_data.h', 'w').write('\n'.join(c))
    json.dump(cat, open(f'{ROOT}/config/exercises.json', 'w'), ensure_ascii=False, separators=(',', ':'))
    if len(sys.argv) > 1: sheet(cat, sys.argv[1])

def sheet(cat, path):
    from PIL import Image, ImageDraw, ImageFont
    S = 1.5; cols = 3; W = int(110 * S)
    per = 3; rows = (len(cat) + cols - 1) // cols
    im = Image.new('RGB', (cols * per * W // 1, rows * (W + 16)), 'black'); d = ImageDraw.Draw(im)
    for i, e in enumerate(cat):
        n = len(e['frames'])
        for j, fi in enumerate([0, n // 4, n // 2]):
            ox, oy = ((i % cols) * per + j) * W + 6, (i // cols) * (W + 16) + 14
            P = lambda x, y: (ox + x * S, oy + y * S)
            if j == 0: d.text((ox, oy - 14), e['name'], fill='yellow', font=ImageFont.load_default(15))
            for p in e['props']: d.line([P(*p[:2]), P(*p[2:])], fill='#666', width=3)
            f = e['frames'][fi]; q = [P(f[2 * a], f[2 * a + 1]) for a in range(13)]
            for base, col in ((8, 'white' if e['front'] else '#888'), (3, 'white')):
                d.line([q[1], q[base], q[base + 1]], fill=col, width=5); d.line([q[2], q[base + 2], q[base + 3], q[base + 4]], fill=col, width=5)
            d.line([q[1], q[2]], fill='white', width=6); r = 7 * S * e['scale']
            d.ellipse([q[0][0] - r, q[0][1] - r, q[0][0] + r, q[0][1] + r], fill='orange')
    im.save(path)
main()
