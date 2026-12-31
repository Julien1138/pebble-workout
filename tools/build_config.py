#!/usr/bin/env python3
"""Assemble config/page.html, config/figures.js et config/exercises.json en module JS -> src/pkjs/config_html.js."""
import json, os
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
page = open(f'{R}/config/page.html', encoding='utf-8').read()
page = page.replace('/*__FIGURES__*/', open(f'{R}/config/figures.js', encoding='utf-8').read())
page = page.replace('"__EXERCISES__"', open(f'{R}/config/exercises.json', encoding='utf-8').read())
open(f'{R}/src/pkjs/config_html.js', 'w', encoding='utf-8').write(
    '// Généré par tools/build_config.py. Ne pas modifier à la main.\nmodule.exports = ' + json.dumps(page) + ';\n')
