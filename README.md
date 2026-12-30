# Workout

Application Pebble Time 2 (`emery`) : programmes de calisthénie, de course à pied, ou les deux.

- **Programmes** : des blocs répétés (séries, circuits, fractionné), objectif par tour en répétitions, durée ou distance, repos, lest. Tout se règle dans la page de l'app Pebble du téléphone, sans serveur.
- **Séance** : figure animée, chrono d'effort et de repos, fréquence cardiaque avec zones et alerte.
- **Mouvements** : l'accéléromètre est enregistré à 25 Hz pendant les exercices (pas pendant la course), avec le nombre de répétitions confirmé, pour mettre au point le comptage automatique. La montre garde tout jusqu'à la confirmation du téléphone.

Boutons : SELECT termine la série, valide les répétitions puis lance la suivante, HAUT/BAS corrigent les répétitions pendant le repos, RETOUR met en pause (passer, reprendre, terminer).

## Développer

    uv tool install pebble-tool --python 3.13 && pebble sdk install latest
    python3 tools/gen_exercises.py     # après une modification des exercices ou des poses
    python3 tools/build_config.py      # après une modification de config/page.html
    pebble build && pebble install --emulator emery
    gcc -o /tmp/test_core tests/test_core.c src/c/program.c src/c/codec.c && node tests/test_phone.js /tmp/test_core

`tools/decode_session.py` transforme une séance exportée en CSV, un par série.

La distance vient du podomètre de la montre : c'est une estimation.

Les figures animées reprennent l'idée de [Grease the Groove](https://github.com/jpfaraco/grease-the-groove) (MIT, João Faraco) ; les programmes configurables et l'enregistrement s'inspirent de [pebble-strength](https://github.com/azw413/pebble-strength), sans en reprendre le code.
