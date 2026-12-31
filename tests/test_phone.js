// node tests/test_phone.js <test_core> [page.html] : aller-retour montre <-> téléphone, stockage, GPS.
var assert = require('assert'), cp = require('child_process'), fs = require('fs'), os = require('os'), path = require('path');
var core = process.argv[2], pb = require('../src/pkjs/lib/proto'), pack = require('../src/pkjs/pack'), defs = require('../src/pkjs/defaults');
var tmp = path.join(os.tmpdir(), 'p.bin');
defs.programs.forEach(function(p) {
  fs.writeFileSync(tmp, Buffer.from(pack.packProgram(p)));
  var out = cp.execFileSync(core, [tmp]).toString().trim().split('\n');
  var sets = p.blocks.reduce(function(n, b) { return n + b.rounds * b.steps.length; }, 0);
  assert.strictEqual(out[0], p.name + '|' + sets); assert.strictEqual(out.length, sets + 1);
  if (p.name === 'Pull-ups + dips') console.log(out.join('\n'));
});
assert.throws(function() { pack.packProgram({ name: 'x', blocks: [] }); });
assert.strictEqual(pack.name31('éééééééééééééééééééé').length, 15);
fs.writeFileSync(tmp, Buffer.from(pb.encode('ToWatch', { settings: pack.settingsMessage(Object.assign({}, defs.settings, { hrAlert: 170, vibrate: false })) })));
assert.strictEqual(cp.execFileSync(core, ['-settings', tmp]).toString(), '190 170 5 01101\n1440 1 1\n');
function setting(id, v) { return { instanceId: id, properties: { value: { shortText: { text: v } } } }; }
function seen(list) {
  fs.writeFileSync(tmp, Buffer.from(pb.encode('ToWatch', { settings: pack.settingsMessage(Object.assign({}, defs.settings, { theme: 'system' }), pack.readDark(list)) })));
  return cp.execFileSync(core, ['-settings', tmp]).toString().split('\n').slice(0, 2);
}
assert.deepStrictEqual(seen([setting('darkMode', 'Schedule'), setting('darkModeSchedule', '19:00-07:30')]), ['190 0 5 11121', '750 1 0']);
assert.deepStrictEqual(seen([setting('darkMode', 'Schedule'), setting('darkModeSchedule', '08:00-20:00')]), ['190 0 5 11121', '720 0 1']);
assert.deepStrictEqual(seen([setting('darkMode', 'Off')]), ['190 0 5 11121', '']);
['man', 'woman', 'picto', 'mannequin', 'robot', 'bear', 'inconnu'].forEach(function(f, i) {
  fs.writeFileSync(tmp, Buffer.from(pb.encode('ToWatch', { settings: pack.settingsMessage(Object.assign({}, defs.settings, { figure: f })) })));
  assert.strictEqual(cp.execFileSync(core, ['-settings', tmp]).toString().split('\n')[1], i % 6 ? 'figure ' + i : '1440 1 1');
});
assert.strictEqual(pack.readDark([setting('dndWeekdaySchedule', '00:00-06:00')]), null);

// Séance synthétique, mouvements encodés par nanopb
function ev(o) { return pb.encode('Journal', { events: [o] }); }
var acc = [], T0 = 1000000;
for (var i = 0; i < 25; i++) acc.push([Math.round(4000 * Math.sin(i)), -1000 + i, i % 2 ? 7999 : -8000]);
var bin = Array.from(cp.execFileSync(core, ['-acc'], { input: acc.map(function(a) { return a.join(' '); }).join('\n') }));
var log = [].concat(ev({ start: { unix_time: T0, name: 'Test é' } }), ev({ link: { t: 1, phone: true } }),
  ev({ set_start: { t: 5, exercise: 1, mode: 0, target: 12, block: 0, step: 0, round: 1, rounds: 3, weight: 25, name: '' } }),
  [10, bin.length % 128 + 128, bin.length >> 7], bin,
  ev({ heart_rate: { t: 6, bpm: 130 } }), ev({ link: { t: 10, phone: false } }), ev({ link: { t: 25, phone: true } }),
  ev({ set_result: { t: 30, actual: 12, duration_s: 25, hr_avg: 128, hr_max: 140 } }), ev({ reps: { count: 11 } }),
  ev({ set_start: { t: 32, exercise: 60, mode: 1, rounds: 1, round: 1, run: 1 } }), ev({ cancel: {} }), ev({ end: { t: 40 } }));
var S = pack.parseLog(log, true);
assert.ok(!S.error, S.error); assert.strictEqual(S.start, T0); assert.strictEqual(S.name, 'Test é'); assert.strictEqual(S.sets.length, 1);
assert.strictEqual(S.sets[0].actual, 11); assert.strictEqual(S.sets[0].weight, 12.5); assert.strictEqual(S.sets[0].hrMax, 140); assert.ok(S.complete);
assert.deepStrictEqual(S.gaps, [[10, 25]]); assert.strictEqual(S.sets[0].acc[24][0], 6000);
assert.deepStrictEqual(S.sets[0].acc.map(function(a) { return a.slice(1); }), acc);
assert.strictEqual(pack.parseLog(log.slice(0, log.length - 3)).error, 'log cut short|journal tronqué');
assert.deepStrictEqual(pack.parseLog([].concat(ev({ start: { unix_time: T0, name: 'x' } }), ev({ end: { t: 60 } }))).gaps, [[0, 60]]);

// index.js avec un faux téléphone
var L = {}, H = {}, sent = [], opened, geo = {};
global.localStorage = { getItem: function(k) { return k in L ? L[k] : null; }, setItem: function(k, v) { L[k] = String(v); }, removeItem: function(k) { delete L[k]; } };
Object.defineProperty(global, 'navigator', { configurable: true, value: { geolocation: { watchPosition: function(ok) { geo.ok = ok; return 1; }, clearWatch: function() { geo.ok = null; } } } });
global.Pebble = { addEventListener: function(n, f) { H[n] = f; }, openURL: function(u) { opened = u; }, sendAppMessage: function(m, ok) { sent.push(pb.decode('ToWatch', m.PB)); ok(); } };
var clock = T0 * 1000, realNow = Date.now; Date.now = function() { return clock; };
require('../src/pkjs/index');
var source; Pebble.subscribeToSource = function(o) { source = o; };
H.ready(); assert.ok(sent[0].settings && sent[sent.length - 1].ready); assert.strictEqual(sent[sent.length - 2].program_count, 5);
sent.length = 0; source.onData({ instances: [setting('darkMode', 'On')] }); source.onData({ instances: [setting('darkMode', 'On')] });
assert.strictEqual(sent.length, 1); assert.strictEqual(sent[0].settings.dark, 1);
function packet(o) { H.appmessage({ payload: { PB: pb.encode('ToPhone', o) } }); }
function chunk(rank, last, data) { return { session: T0, rank: rank, last: last, data: data }; }
var b0 = chunk(0, false, log.slice(0, 100)), b1 = chunk(1, true, log.slice(100));

// GPS : recherche, course de 1 km à 3 m/s, saut et imprécision ignorés, puis arrêt
var lat = 48.85, step = 3 / 111194.93;
function at(la, a) { clock += 1000; if (geo.ok) geo.ok({ coords: { latitude: la, longitude: 2.35, accuracy: a || 8, altitude: 35.2 }, timestamp: clock }); }
sent.length = 0;
packet({ gps: { session: T0, run: 0, mode: 1 } });
assert.deepStrictEqual([sent[0].gps.mode, sent[0].gps.fix], [1, false]);
for (i = 0; i < 5; i++) at(lat);
packet({ gps: { session: T0, run: 1, mode: 2 } });
for (i = 1; i <= 334; i++) { at(lat + i * step); if (i === 100) { at(lat + 1); at(lat, 80); } }
packet({ gps: { session: T0, run: 1, mode: 0 } });
var g = sent[sent.length - 1].gps;
assert.ok(Math.abs(g.distance_m - 1002) <= 6, 'distance ' + g.distance_m); assert.strictEqual(geo.ok, null);
// départ annulé : ses points disparaissent
packet({ gps: { session: T0, run: 2, mode: 2 } });
for (i = 0; i < 20; i++) at(lat + i * step);
packet({ gps: { session: T0, run: 2, mode: 1, cancelled: 2 } });
packet({ gps: { session: T0, run: 2, mode: 0, cancelled: 2 } });

sent.length = 0;
packet({ chunks: [b0], seq: 7 }); packet({ chunks: [b0], seq: 7 }); packet({ chunks: [b1], seq: 8 });
assert.deepStrictEqual(sent.map(function(m) { return m.ack; }), [7, 7, 8]);
var list = JSON.parse(L.sessions); assert.strictEqual(list.length, 1); assert.strictEqual(list[0].sets[0].actual, 11);
assert.deepStrictEqual(Array.from(Buffer.from(L['raw_' + T0], 'base64')), log);
packet({ chunks: [b1], seq: 8 });          // dernier paquet renvoyé après coup
list = JSON.parse(L.sessions); assert.strictEqual(list.length, 1);
assert.strictEqual(list[0].sets.length, 1, 'un renvoi tardif ne doit pas écraser la séance');
list[0].sets.push({ ex: 60, mode: 'dist', actual: 1002, duration: 334, dist: 1002, gps: true, run: 1, rounds: 1, round: 1, target: 1000, hrAvg: 150, name: '' }); L.sessions = JSON.stringify(list);
H.showConfiguration(); assert.ok(opened.indexOf('data:text/html') === 0);
var html = decodeURIComponent(opened.split(',').slice(1).join(','));
var track = JSON.parse(html.match(/"tracks":\{"1000000":(\[\[.*?\]\])\}/)[1]);
assert.ok(track.length > 100 && track.every(function(p) { return p[0] === 1 && Math.abs(p[2] - lat) < 0.02; }));
if (process.argv[3]) fs.writeFileSync(process.argv[3], html);
H.webviewclosed({ response: encodeURIComponent(JSON.stringify({ settings: { hrMax: 180 }, programs: defs.programs.slice(0, 1), deleted: [T0] })) });
assert.strictEqual(JSON.parse(L.sessions).length, 0); assert.ok(!Object.keys(L).some(function(k) { return /^(raw|trk)/.test(k); }));
// Enregistrement automatique : gardé tout de suite, sans fermer la page ; un « % » dans un nom ne fait rien perdre
var two = defs.programs.concat([{ name: 'Mon 50 % à moi', blocks: [{ rounds: 3, rest: 0, steps: [{ ex: 1, mode: 'reps', targets: [10], rest: 60, weight: 0, name: '' }] }] }]), answer;
H.configmessage({ data: { save: { settings: { hrMax: 181 }, programs: two } }, respond: function(r) { answer = r; } });
assert.deepStrictEqual(answer, { ok: true }); assert.strictEqual(JSON.parse(L.programs).length, 6); assert.strictEqual(JSON.parse(L.settings).hrMax, 181);
L.programs = '[]'; H.webviewclosed({ response: JSON.stringify({ settings: {}, programs: two }) });
assert.strictEqual(JSON.parse(L.programs)[5].name, 'Mon 50 % à moi');

// Langue : anglais par défaut ; les programmes d'exemple suivent, ceux renommés par l'utilisateur non
function sentNames() { return sent.filter(function(m) { return m.program; }).map(function(m) { return pb.decode('Program', m.program.program).name; }); }
function language() { return sent.filter(function(m) { return m.settings; }).pop().settings.language; }
var old = JSON.parse(JSON.stringify(defs.programs)); old[1].name = 'Tractions + dips'; old[3].name = 'Mon footing'; old[2].blocks[0].steps[0].name = 'Échauffement';
L.programs = JSON.stringify(old); L.settings = JSON.stringify({ hrMax: 180 });
sent.length = 0; H.ready(); assert.strictEqual(language(), 0);
assert.deepStrictEqual(sentNames(), ['Full body', 'Pull-ups + dips', '400 m intervals', 'Mon footing', 'Run + calisthenics']);
L.settings = JSON.stringify({ lang: 'fr' });
sent.length = 0; H.ready(); assert.strictEqual(language(), 1);
assert.deepStrictEqual(sentNames(), ['Full body', 'Tractions + dips', 'Fractionné 400 m', 'Mon footing', 'Course + calisthénie']);
console.log('OK');
