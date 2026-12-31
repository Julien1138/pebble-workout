#!/bin/sh
# Envoie le paquet et la fiche au store Pebble. À lancer après `pebble login`.
# L'app devient visible par tous dès l'envoi. Avec une fiche déjà en ligne, ajoute une version.
set -e
cd "$(dirname "$0")/.."
version=$(sed -n 's/^  "version": "\(.*\)",$/\1/p' package.json)
description=$(sed -n '/^```$/,/^```$/p' store/fiche.md | sed '1d;$d')
notes=$(sed -n 's/^- Release Notes : //p' store/fiche.md)
set -- --pbw "store/workout-$version.pbw" --non-interactive --is-published \
  --name Workout --category health --description "$description" --release-notes "$notes" \
  --source https://github.com/Julien1138/pebble-workout \
  --icon-small store/icone_80.png --icon-large store/icone_144.png --screenshots store/emery_*.png
if [ "$DRY_RUN" ]; then printf '%s\n' "$@"; else exec pebble publish "$@"; fi
