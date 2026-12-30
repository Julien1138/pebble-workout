// node tests/test_phone.js <test_core> : aller-retour montre <-> téléphone et stockage des séances.
var assert = require('assert'), cp = require('child_process'), fs = require('fs'), os = require('os'), path = require('path');
var core = process.argv[2], pack = require('../src/pkjs/pack'), defs = require('../src/pkjs/defaults');
defs.programs.forEach(function(p) {
  var f = path.join(os.tmpdir(), 'p.bin'); fs.writeFileSync(f, Buffer.from(pack.packProgram(p)));
  var out = cp.execFileSync(core, [f]).toString().trim().split('\n');
  var sets = p.blocks.reduce(function(n, b) { return n + b.rounds * b.steps.length; }, 0);
  assert.strictEqual(out[0], p.name + '|' + sets); assert.strictEqual(out.length, sets + 1);
  if (p.name === 'Tractions + dips') console.log(out.join('\n'));
});
assert.throws(function() { pack.packProgram({ name: 'x', blocks: [] }); });
assert.strictEqual(pack.utf8('éééé', 5).length, 4);

// Séance synthétique, encodée par le vrai codec C
var acc = [], log = [1, 1, 0x40, 0x42, 0x0f, 0, 4].concat(Buffer.from('Test').toJSON().data);
for (var i = 0; i < 25; i++) acc.push([Math.round(4000 * Math.sin(i)), -1000 + i, i % 2 ? 7999 : -8000]);
var bin = cp.execFileSync(core, ['-acc'], { input: acc.map(function(a) { return a.join(' '); }).join('\n') });
log = log.concat([2, 5, 0, 1, 0, 12, 0, 0, 0, 1, 3, 25, 0]);
log = log.concat([3, 25, 25, 0x70, 0x17, 0, 0]).concat(Array.from(bin));
log = log.concat([6, 6, 0, 130], [4, 30, 0, 12, 0, 25, 0, 128, 140, 0, 0, 0, 0, 0], [5, 11, 0], [8, 40, 0, 0]);
var S = pack.parseLog(log, true);
assert.ok(!S.error, S.error); assert.strictEqual(S.start, 1000000); assert.strictEqual(S.sets[0].actual, 11);
assert.strictEqual(S.sets[0].weight, 12.5); assert.strictEqual(S.sets[0].hrMax, 140); assert.ok(S.complete);
assert.deepStrictEqual(S.sets[0].acc.map(function(a) { return a.slice(1); }), acc);

// index.js avec un faux téléphone
var L = {}, H = {}, sent = [], opened;
global.localStorage = { getItem: function(k) { return k in L ? L[k] : null; }, setItem: function(k, v) { L[k] = String(v); }, removeItem: function(k) { delete L[k]; } };
global.Pebble = { addEventListener: function(n, f) { H[n] = f; }, openURL: function(u) { opened = u; }, sendAppMessage: function(m, ok) { sent.push(m); ok(); } };
require('../src/pkjs/index');
H.ready(); assert.ok(sent[0].SETTINGS && sent[sent.length - 1].READY); assert.strictEqual(sent[sent.length - 2].PRG_COUNT, 5);
function block(rank, last, data) { return [0x40, 0x42, 0x0f, 0, rank, 0, last ? 1 : 0, data.length].concat(data); }
var b0 = block(0, false, log.slice(0, 100)), b1 = block(1, true, log.slice(100));
sent.length = 0;
H.appmessage({ payload: { LOG_DATA: b0, LOG_ACK: 7 } });
H.appmessage({ payload: { LOG_DATA: b0, LOG_ACK: 7 } });          // renvoi du même paquet
H.appmessage({ payload: { LOG_DATA: b1, LOG_ACK: 8 } });
assert.deepStrictEqual(sent, [{ LOG_ACK: 7 }, { LOG_ACK: 7 }, { LOG_ACK: 8 }]);
var list = JSON.parse(L.sessions); assert.strictEqual(list.length, 1); assert.strictEqual(list[0].sets[0].actual, 11);
assert.deepStrictEqual(Array.from(Buffer.from(L['raw_1000000'], 'base64')), log);
H.appmessage({ payload: { LOG_DATA: b1, LOG_ACK: 8 } });          // dernier paquet renvoyé après coup
list = JSON.parse(L.sessions); assert.strictEqual(list.length, 1);
assert.strictEqual(list[0].sets.length, 1, 'un renvoi tardif ne doit pas écraser la séance');
H.showConfiguration(); assert.ok(opened.indexOf('data:text/html') === 0);
if (process.argv[3]) fs.writeFileSync(process.argv[3], decodeURIComponent(opened.split(',').slice(1).join(',')));
H.webviewclosed({ response: encodeURIComponent(JSON.stringify({ settings: { hrMax: 180 }, programs: defs.programs.slice(0, 1), deleted: [1000000] })) });
assert.strictEqual(JSON.parse(L.sessions).length, 0); assert.ok(!('raw_1000000' in L));
console.log('OK');
