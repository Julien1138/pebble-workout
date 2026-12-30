// Conversion entre le modèle JSON des programmes et les messages de proto/workout.proto,
// et lecture du journal de séance. Sans dépendance Pebble : testé avec node.
var pb = require('./lib/proto');
var MODES = ['reps', 'time', 'dist', 'open'];
var MAX_BYTES = 1000;

function clamp(v, lo, hi) { v = Math.round(Number(v) || 0); return v < lo ? lo : v > hi ? hi : v; }

// La montre garde 31 octets par nom : on coupe sans casser un caractère accentué.
function name31(str) {
  var s = String(str || '');
  while (pb.utf8(s).length > 31) s = s.replace(/([\uD800-\uDBFF][\uDC00-\uDFFF]|[^])$/, '');
  return s;
}

function packProgram(p) {
  var nSteps = 0, nTargets = 0;
  var blocks = p.blocks.filter(function(x) { return x.steps.length; });
  if (!blocks.length) throw new Error('« ' + p.name + ' » est vide');
  var out = pb.encode('Program', { name: name31(p.name), blocks: blocks.map(function(bl) {
    var rounds = clamp(bl.rounds, 1, 99);
    return { rounds: rounds, rest_s: clamp(bl.rest, 0, 65535), steps: bl.steps.map(function(s) {
      var t = s.mode === 'open' ? [] : (s.targets || []).slice(0, rounds);
      nSteps++; nTargets += t.length;
      return { exercise: clamp(s.ex, 0, 255), mode: Math.max(0, MODES.indexOf(s.mode)), rest_s: clamp(s.rest, 0, 65535),
               weight: clamp((s.weight || 0) * 2, 0, 255), targets: t.map(function(v) { return clamp(v, 0, 65535); }),
               name: s.name ? name31(s.name) : undefined };
    }) };
  }) });
  if (blocks.length > 16 || nSteps > 48 || nTargets > 256 || out.length > MAX_BYTES) {
    throw new Error('« ' + p.name + ' » est trop long pour la montre');
  }
  return out;
}

function settingsMessage(s) {
  return { hr_max: clamp(s.hrMax, 100, 230), hr_alert: clamp(s.hrAlert, 0, 230), prep_s: clamp(s.prep, 0, 60),
           vibrate: !!s.vibrate, auto_start: !!s.autoStart, record: !!s.record, day: s.theme === 'day', gps: !!s.gps };
}

// Journal complet -> séance. Avec withAcc, chaque série porte ses échantillons [t_ms, x, y, z] (mG).
// gaps : périodes [début, fin] en secondes où le téléphone manquait, donc sans données des capteurs.
function parseLog(bytes, withAcc) {
  var S = { start: 0, name: '', duration: 0, complete: false, sets: [], hr: [], gaps: [] };
  var set = null, last = null, lost = 0, end = 0;
  function gap(a, b) { if (b - a >= 5) S.gaps.push([a, b]); }  // le démarrage prend 1 ou 2 s
  function event(e) {
    if (e.start) { S.start = e.start.unix_time; S.name = e.start.name; }
    else if (e.set_start) {
      var b = e.set_start;
      set = { t: b.t, ex: b.exercise, mode: MODES[b.mode], target: b.target, block: b.block, step: b.step, round: b.round,
              rounds: b.rounds, weight: b.weight / 2, name: b.name, run: b.run, samples: 0 };
      if (withAcc) set.acc = [];
    } else if (e.accel && set) {
      var a = e.accel, n = Math.floor(a.deltas.length / 3), p = [0, 0, 0];
      set.samples += n;
      for (var k = 0; withAcc && k < n; k++) {
        for (var x = 0; x < 3; x++) p[x] += a.deltas[3 * k + x];
        set.acc.push([Math.round(a.end_ms - (n - 1 - k) * 1000 / a.rate), p[0], p[1], p[2]]);
      }
    } else if (e.set_result && set) {
      var r = e.set_result;
      S.duration = r.t;
      set.actual = r.actual; set.duration = r.duration_s; set.hrAvg = r.hr_avg; set.hrMax = r.hr_max;
      set.steps = r.steps; set.dist = r.distance_m; set.skipped = r.skipped; set.gps = r.gps;
      S.sets.push(set); last = set; set = null;
    } else if (e.reps && last) { last.actual = e.reps.count; last.confirmed = true; }
    else if (e.heart_rate) S.hr.push([e.heart_rate.t, e.heart_rate.bpm]);
    else if (e.run_point) S.duration = e.run_point.t;
    else if (e.end) { S.duration = end = e.end.t; S.complete = !e.end.interrupted; }
    else if (e.cancel) set = null;
    else if (e.link) {
      if (e.link.phone && lost !== null) { gap(lost, e.link.t); lost = null; }
      else if (!e.link.phone) lost = e.link.t;
    }
  }
  // Événement par événement : si la fin manque, le début reste lisible.
  var i = 0;
  while (i < bytes.length) {
    var j = i + 1, len = 0, m = 1, c;
    do { c = bytes[j++]; len += (c & 127) * m; m *= 128; } while (c & 128);
    if (bytes[i] !== 10 || !(j + len <= bytes.length)) { S.error = 'journal tronqué'; break; }
    try { event(pb.decode('Event', bytes, j, j + len)); } catch (x) { S.error = x.message; break; }
    i = j + len;
  }
  if (lost !== null) gap(lost, end || S.duration);
  return S;
}

module.exports = { packProgram: packProgram, settingsMessage: settingsMessage, parseLog: parseLog, name31: name31 };
