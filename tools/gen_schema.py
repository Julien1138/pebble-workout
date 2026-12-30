"""Descripteur protoc -> schéma lu par src/pkjs/lib/proto.js : { Message: { champ: [numéro, type, répété] } }."""
import json, sys
from google.protobuf import descriptor_pb2 as d
F = d.FieldDescriptorProto
SCALAR = {F.TYPE_UINT32: 'uint32', F.TYPE_SINT32: 'sint32', F.TYPE_FIXED32: 'fixed32', F.TYPE_BOOL: 'bool',
          F.TYPE_STRING: 'string', F.TYPE_BYTES: 'bytes', F.TYPE_ENUM: 'uint32'}
out = {}
for file in d.FileDescriptorSet.FromString(open(sys.argv[1], 'rb').read()).file:
    for m in file.message_type:
        out[m.name] = {f.name: [f.number, SCALAR.get(f.type) or f.type_name.split('.')[-1], f.label == F.LABEL_REPEATED]
                       for f in m.field}
with open(sys.argv[2], 'w') as f:
    f.write('// Généré par tools/gen_proto.sh. Ne pas modifier à la main.\nmodule.exports = {\n')
    f.write(',\n'.join('  %s: %s' % (k, json.dumps(v)) for k, v in out.items()) + '\n};\n')
