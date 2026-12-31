#!/bin/sh
# Envoie une nouvelle version au store Pebble, puis met la fiche à jour. À lancer après `pebble login`.
# La version est visible par tous dès l'envoi. Les captures de store/ remplacent celles de la fiche.
set -e
cd "$(dirname "$0")/.."
champ() { sed -n "s/^- $1 : //p" store/fiche.md; }
version=$(sed -n 's/^  "version": "\(.*\)",$/\1/p' package.json)
nom=$(champ 'App Name')
description=$(sed -n '/^```$/,/^```$/p' store/fiche.md | sed '1d;$d')
lancer() { if [ "$DRY_RUN" ]; then printf '[%s]\n' pebble "$@"; else pebble "$@"; fi; }
lancer publish --pbw "store/workout-$version.pbw" --non-interactive --is-published \
  --release-notes "$(champ 'Release Notes')" --replace-screenshots --screenshots store/emery_*.png
lancer app-update --name "$nom" --description "$description" \
  --icon-small store/icone_80.png --icon-large store/icone_144.png
