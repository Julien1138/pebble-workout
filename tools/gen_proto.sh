#!/bin/sh
# proto/workout.proto -> src/c/proto/ (nanopb) et src/pkjs/lib/schema.js
# Demande : pip install nanopb==0.4.9.1 grpcio-tools ; PYTHON choisit l'interpréteur.
set -e
cd "$(dirname "$0")/../proto"
PY=${PYTHON:-python3}
"$PY" -m grpc_tools.protoc -I. --include_imports -o /tmp/workout.pb workout.proto
"$PY" -m nanopb.generator.nanopb_generator -L '#include "../nanopb/%s"' -D ../src/c/proto workout.proto
"$PY" ../tools/gen_schema.py /tmp/workout.pb ../src/pkjs/lib/schema.js
