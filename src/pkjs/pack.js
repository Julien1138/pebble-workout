// Conversion entre le modèle JSON des programmes et le format binaire de la montre (src/c/program.h),
// et lecture du journal de séance (src/c/log_store.h). Sans dépendance Pebble : testé avec node.
var MODES = ['reps', 'time', 'dist', 'open'];

function utf8(str, max) {
  var bytes = [], s = unescape(encodeURIComponent(str || ''));
  for (var i = 0; i < s.length; i++) bytes.push(s.charCodeAt(i));
  if (bytes.length > max) {
    bytes = bytes.slice(0, max);
    while (bytes.length && (bytes[bytes.length - 1] & 0xC0) === 0x80) bytes.pop();
    if (bytes.length && bytes[bytes.length - 1] >= 0xC0) bytes.pop();
  }
  return bytes;
}
function fromUtf8(bytes) {
  var s = '';
  for (var i = 0; i < bytes.length; i++) s += String.fromCharCode(bytes[i]);
  try { return decodeURIComponent(escape(s)); } catch (e) { return s; }
}
function clamp(v, lo, hi) { v = Math.round(Number(v) || 0); return v < lo ? lo : v > hi ? hi : v; }

function packProgram(p) {
  var b = [1], nSteps = 0, nTargets = 0;
  function u16(v) { v = clamp(v, 0, 65535); b.push(v & 255, v >> 8); }
  function str(s) { var u = utf8(s, 31); b.push(u.length); b = b.concat(u); }
  str(p.name);
  var blocks = p.blocks.filter(function(x) { return x.steps.length; });
  if (!blocks.length) throw new Error('« ' + p.name + ' » est vide');
  b.push(blocks.length);
  blocks.forEach(function(bl) {
    b.push(clamp(bl.rounds, 1, 99)); u16(bl.rest); b.push(bl.steps.length);
    bl.steps.forEach(function(s) {
      var t = s.mode === 'open' ? [] : (s.targets || []).slice(0, clamp(bl.rounds, 1, 99));
      nSteps++; nTargets += t.length;
      b.push(clamp(s.ex, 0, 255), Math.max(0, MODES.indexOf(s.mode)), s.name ? 1 : 0);
      u16(s.rest); b.push(clamp((s.weight || 0) * 2, 0, 255), t.length);
      t.forEach(u16);
      if (s.name) str(s.name);
    });
  });
  if (blocks.length > 16 || nSteps > 48 || nTargets > 256 || b.length > 1000) {
    throw new Error('« ' + p.name + ' » est trop long pour la montre');
  }
  return b;
}

function packSettings(s) {
  return [1, clamp(s.hrMax, 100, 230), clamp(s.hrAlert, 0, 230), clamp(s.prep, 0, 60),
          s.vibrate ? 1 : 0, s.autoStart ? 1 : 0, s.record ? 1 : 0, s.theme === 'day' ? 1 : 0];
}

// Paquet reçu de la montre -> blocs { session, rank, last, data }
function splitBlocks(bytes) {
  var out = [], i = 0;
  while (i + 8 <= bytes.length) {
    var len = bytes[i + 7];
    if (i + 8 + len > bytes.length) break;
    out.push({
      session: (bytes[i] | bytes[i + 1] << 8 | bytes[i + 2] << 16 | bytes[i + 3] << 24) >>> 0,
      rank: bytes[i + 4] | bytes[i + 5] << 8,
      last: !!(bytes[i + 6] & 1),
      data: Array.prototype.slice.call(bytes, i + 8, i + 8 + len)
    });
    i += 8 + len;
  }
  return out;
}

// Journal complet -> séance. Avec withAcc, chaque série porte ses échantillons [t_ms, x, y, z] (mG).
function parseLog(d, withAcc) {
  var i = 0, set = null, lastEnded = null;
  var S = { start: 0, name: '', duration: 0, complete: false, sets: [], hr: [] };
  function u8() { if (i >= d.length) throw new Error('fin'); return d[i++]; }
  function u16() { var a = u8(); return a | u8() << 8; }
  function u32() { var a = u16(); return a + u16() * 65536; }
  function str() { var n = u8(), s = d.slice(i, i + n); i += n; return fromUtf8(s); }
  function varint() {
    var v = 0, m = 1, c;
    do { c = u8(); v += (c & 127) * m; m *= 128; } while (c & 128);
    return v % 2 ? -(v + 1) / 2 : v / 2;
  }
  try {
    while (i < d.length) {
      var type = u8();
      if (type === 1) { u8(); S.start = u32(); S.name = str(); }
      else if (type === 2) {
        set = { t: u16(), ex: u8(), mode: MODES[u8()], target: u16(), block: u8(), step: u8(), round: u8(),
                rounds: u8(), weight: u8() / 2, name: str(), samples: 0 };
        if (withAcc) set.acc = [];
      } else if (type === 3) {
        var n = u8(), rate = u8(), t = u32(), p = [0, 0, 0];
        for (var k = 0; k < n; k++) {
          for (var a = 0; a < 3; a++) p[a] += varint();
          if (set) {
            set.samples++;
            // t est l'heure de réception du lot : le dernier échantillon date de cet instant.
            if (withAcc) set.acc.push([Math.round(t - (n - 1 - k) * 1000 / rate), p[0], p[1], p[2]]);
          }
        }
      } else if (type === 4) {
        S.duration = u16();
        var e = { actual: u16(), duration: u16(), hrAvg: u8(), hrMax: u8(), steps: u16(), dist: u16(), skipped: !!u8() };
        if (set) { for (var q in e) set[q] = e[q]; S.sets.push(set); lastEnded = set; }
        set = null;
      } else if (type === 5) { var r = u16(); if (lastEnded) { lastEnded.actual = r; lastEnded.confirmed = true; } }
      else if (type === 6) { var ht = u16(); S.hr.push([ht, u8()]); }
      else if (type === 7) { S.duration = u16(); u16(); u16(); }
      else if (type === 8) { S.duration = u16(); S.complete = u8() === 0; }
      else if (type === 9) { set = null; }  // départ annulé : rien n'est gardé
      else { S.error = 'enregistrement inconnu ' + type; break; }
    }
  } catch (x) { S.error = 'journal tronqué'; }
  return S;
}

module.exports = { packProgram: packProgram, packSettings: packSettings, splitBlocks: splitBlocks, parseLog: parseLog, utf8: utf8 };
