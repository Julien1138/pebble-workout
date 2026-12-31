// Côté téléphone : garde programmes, réglages et historique, sert la page de configuration
// (embarquée, aucun serveur), et reçoit le journal des séances.
var pb = require('./lib/proto');
var pack = require('./pack');
var defaults = require('./defaults');
var page = require('./config_html');
var gps = require('./gps')(localStorage, navigator.geolocation, sendGps, Date.now);

var RAW_BUDGET = 1500000;   // caractères de mouvements bruts gardés sur le téléphone
var PAGE_BUDGET = 400000;   // et transmis à la page pour l'export

function get(key, fallback) {
  try { var v = localStorage.getItem(key); return v ? JSON.parse(v) : fallback; } catch (e) { return fallback; }
}
function put(key, value) {
  try { localStorage.setItem(key, JSON.stringify(value)); return true; }
  catch (e) { console.log('stockage plein : ' + key); return false; }
}
function settings() {
  var s = get('settings', {}), out = {};
  for (var k in defaults.settings) out[k] = s[k] === undefined ? defaults.settings[k] : s[k];
  return out;
}
function programs() {
  var fr = settings().lang === 'fr' ? 1 : 0;
  function rename(o) { defaults.names.forEach(function(n) { if (o.name === n[1 - fr]) o.name = n[fr]; }); }
  return JSON.parse(JSON.stringify(get('programs', defaults.programs))).map(function(p) {
    rename(p); p.blocks.forEach(function(b) { b.steps.forEach(rename); });
    return p;
  });
}

// ------------------------------------------------------------- envois vers la montre, un par un
var queue = [], busy = false;
function send(msg) { queue.push({ msg: { PB: pb.encode('ToWatch', msg) }, tries: 0 }); pump(); }
// Une distance encore en attente est périmée dès qu'une nouvelle arrive.
function sendGps(msg) {
  queue = queue.filter(function(q, i) { return !q.gps || (busy && i === 0); });
  queue.push({ msg: { PB: pb.encode('ToWatch', msg) }, tries: 3, gps: true });
  pump();
}
function pump() {
  if (busy || !queue.length) return;
  busy = true;
  var item = queue[0];
  Pebble.sendAppMessage(item.msg, function() {
    queue.shift(); busy = false; pump();
  }, function() {
    if (++item.tries >= 4) { console.log('envoi abandonné'); queue.shift(); }
    setTimeout(function() { busy = false; pump(); }, 500);
  });
}
function sendSettings() { send({ settings: pack.settingsMessage(settings(), get('dark', null)) }); }
function sendPrograms() {
  var n = 0;
  programs().slice(0, 16).forEach(function(p) {
    try { send({ program: { index: n, program: pack.packProgram(p) } }); n++; }
    catch (e) { console.log('programme ignoré : ' + e.message); }
  });
  send({ program_count: n });
}

// ------------------------------------------------------------- journal des séances
var B64 = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
function toB64(b) {
  var o = '';
  for (var i = 0; i < b.length; i += 3) {
    var v = b[i] << 16 | (b[i + 1] || 0) << 8 | (b[i + 2] || 0);
    o += B64[v >> 18] + B64[v >> 12 & 63] + (i + 1 < b.length ? B64[v >> 6 & 63] : '=') + (i + 2 < b.length ? B64[v & 63] : '=');
  }
  return o;
}
function fromB64(s) {
  var o = [], v = 0, n = 0;
  for (var i = 0; i < s.length && s[i] !== '='; i++) {
    v = (v << 6 | B64.indexOf(s[i])) & 0xFFFFFF; n += 6;
    if (n >= 8) { n -= 8; o.push(v >> n & 255); }
  }
  return o;
}

// Chaque bloc a sa clé : un renvoi de la montre réécrit la même donnée sans doublon.
function storeBlock(b) {
  if (get('finished', []).indexOf(b.session) >= 0) return true;  // renvoi tardif d'une séance déjà rangée
  var ranks = get('ranks_' + b.session, {});
  var key = 'blk_' + b.session + '_' + b.rank;
  try { localStorage.setItem(key, toB64(b.data)); }
  catch (e) {
    prune(RAW_BUDGET / 4);
    try { localStorage.setItem(key, toB64(b.data)); } catch (e2) { return false; }
  }
  ranks[b.rank] = 1;
  return put('ranks_' + b.session, ranks) && (!b.last || finish(b.session, ranks));
}

function finish(id, ranks) {
  var bytes = [], missing = 0;
  var last = Math.max.apply(null, Object.keys(ranks).map(Number));
  for (var r = 0; r <= last; r++) {
    var part = localStorage.getItem('blk_' + id + '_' + r);
    if (part === null) missing++; else { part = fromB64(part); for (var k = 0; k < part.length; k++) bytes.push(part[k]); }
  }
  var S = pack.parseLog(bytes, false), raw = toB64(bytes);
  S.id = id;
  // La courbe cardiaque complète reste dans les données brutes ; le résumé en garde 120 points.
  var step = Math.ceil(S.hr.length / 120);
  if (step > 1) S.hr = S.hr.filter(function(x, i) { return i % step === 0; });
  if (missing) S.error = missing + ' block(s) lost|' + missing + ' bloc(s) perdu(s)';
  try { localStorage.setItem('raw_' + id, raw); }
  catch (e) { prune(RAW_BUDGET / 4); try { localStorage.setItem('raw_' + id, raw); } catch (e2) { S.rawLost = true; } }
  var list = get('sessions', []).filter(function(x) { return x.id !== id; });
  if (S.sets.length) list.unshift(S);
  if (!put('sessions', list.slice(0, 200))) return false;
  put('finished', [id].concat(get('finished', [])).slice(0, 20));
  for (var q = 0; q <= last; q++) localStorage.removeItem('blk_' + id + '_' + q);
  localStorage.removeItem('ranks_' + id);
  prune(RAW_BUDGET);
  gps.flush();
  console.log('séance ' + id + ' reçue : ' + S.sets.length + ' séries, ' + bytes.length + ' octets');
  return true;
}

// Au-delà du budget, les mouvements bruts les plus anciens sont effacés ; les résumés restent.
function prune(budget) {
  var used = 0;
  get('sessions', []).forEach(function(s) {
    var raw = localStorage.getItem('raw_' + s.id);
    if (raw === null) return;
    used += raw.length;
    if (used > budget) localStorage.removeItem('raw_' + s.id);
  });
}

Pebble.addEventListener('appmessage', function(e) {
  var m;
  if (!e.payload.PB) return;
  try { m = pb.decode('ToPhone', e.payload.PB); } catch (x) { console.log('paquet illisible : ' + x.message); return; }
  if (m.gps) gps.request(m.gps);
  // Sans confirmation, la montre garde ses blocs et les renvoie.
  if (m.chunks.length && m.chunks.every(storeBlock)) send({ ack: m.seq });
});

// Mode sombre réglé sur la montre, que l'app Pebble connaît (version 1.16 ou plus récente).
function watchDark() {
  if (!Pebble.subscribeToSource) return;
  try {
    Pebble.subscribeToSource({
      category: 'watch', item: 'text_setting', properties: ['value'],
      onData: function(d) {
        var dark = pack.readDark(d.instances);
        if (!dark || JSON.stringify(dark) === JSON.stringify(get('dark', null))) return;
        put('dark', dark);
        sendSettings();
      },
      onError: function(e) { console.log('mode sombre : ' + (e.message || e.code)); }
    });
  } catch (e) { console.log('mode sombre : ' + e.message); }
}

Pebble.addEventListener('ready', function() {
  sendSettings();
  sendPrograms();
  send({ ready: true });
  watchDark();
});

// ------------------------------------------------------------- page de configuration
Pebble.addEventListener('showConfiguration', function() {
  var left = PAGE_BUDGET, raws = {}, tracks = {}, list = get('sessions', []).slice(0, 60);
  list.forEach(function(s) {
    var raw = localStorage.getItem('raw_' + s.id);
    if (raw && raw.length <= left) { raws[s.id] = raw; left -= raw.length; }
    var t = s.sets.some(function(x) { return x.run; }) ? gps.points(s.id) : [];
    if (t.length && t.length * 45 <= left) { tracks[s.id] = t; left -= t.length * 45; }
  });
  var state = { settings: settings(), programs: programs(), sessions: list, raws: raws, tracks: tracks, dark: !!get('dark', null), names: defaults.names };
  var emulator = !Pebble || Pebble.platform === 'pypkjs';
  var html = page
    .replace('"__STATE__"', function() { return JSON.stringify(state).replace(/</g, '\\u003c'); })
    .replace('__RETURN__', function() { return emulator ? '$$RETURN_TO$$' : 'pebblejs://close#'; });
  Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(html));
});

var syncTimer = null;
function save(r) {
  var ok = true;
  if (r.programs) ok = put('programs', r.programs) && ok;
  if (r.settings) ok = put('settings', r.settings) && ok;
  return ok;
}
function sync() { clearTimeout(syncTimer); syncTimer = null; sendSettings(); sendPrograms(); }

// Enregistrement automatique : la page envoie chaque changement pendant qu'elle est ouverte. Il est
// gardé tout de suite dans le téléphone, puis envoyé à la montre après 3 s sans autre changement.
Pebble.addEventListener('configmessage', function(e) {
  var m = e.data, ok = false;
  if (m && m.save) {
    ok = save(m.save);
    clearTimeout(syncTimer);
    syncTimer = setTimeout(sync, 3000);
  }
  e.respond({ ok: ok });
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response || e.response === 'CANCELLED') return;
  var r;
  // L'app Pebble décode déjà la réponse : la décoder encore échoue dès qu'un nom contient « % ».
  try { r = JSON.parse(e.response); } catch (x) {
    try { r = JSON.parse(decodeURIComponent(e.response)); } catch (y) { console.log('réponse illisible'); return; }
  }
  save(r);
  sync();
  if (r.deleted && r.deleted.length) {
    r.deleted.forEach(function(id) { localStorage.removeItem('raw_' + id); gps.remove(id); });
    put('sessions', get('sessions', []).filter(function(s) { return r.deleted.indexOf(s.id) < 0; }));
  }
});
