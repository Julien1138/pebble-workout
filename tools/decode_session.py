#!/usr/bin/env python3
"""Séance exportée (JSON de l'onglet Historique) -> un CSV par série.
usage : decode_session.py seance.json dossier/   (colonnes : t_ms,x,y,z en mG)"""
import json, os, subprocess, sys
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
data, out = json.load(open(sys.argv[1], encoding='utf-8')), sys.argv[2]
js = """var p=require(process.argv[1]),s='';process.stdin.on('data',d=>s+=d).on('end',()=>
console.log(JSON.stringify(p.parseLog(Array.from(Buffer.from(s,'base64')),true))))"""
os.makedirs(out, exist_ok=True)
found = False
for entry in data['sessions']:
    if not entry.get('raw'): continue
    S = json.loads(subprocess.run(['node', '-e', js, os.path.join(root, 'src/pkjs/pack.js')], input=entry['raw'], text=True, capture_output=True, check=True).stdout)
    for i, s in enumerate(S['sets'], 1):
        if not s['acc']: continue
        found = True
        label = s['actual'] if s.get('confirmed') or s['mode'] != 'reps' else 'inconnu'
        name = f"{S['start']}_{i:02d}_ex{s['ex']}_{s['mode']}_{label}.csv"
        with open(os.path.join(out, name), 'w') as f:
            f.write('t_ms,x,y,z\n' + '\n'.join(','.join(map(str, a)) for a in s['acc']) + '\n')
        print(name, len(s['acc']), 'échantillons')
if not found: sys.exit("Cet export ne contient pas de mouvements.")
