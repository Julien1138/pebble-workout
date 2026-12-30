// Trace GPS des courses. La montre demande un état (GpsRequest), le téléphone l'applique et
// répond par GpsProgress, puis donne la distance toutes les 3 secondes.
var OFF = 0, ON = 2;
var MAX_ACCURACY = 35;   // m ; au-delà le point est ignoré
var MAX_SPEED = 12;      // m/s ; au-delà c'est un saut du GPS
var MIN_MOVE = 4;        // m ; en dessous c'est le tremblement du GPS à l'arrêt
var LOST_S = 10;         // sans point depuis ce délai, la montre repasse au podomètre
var CHUNK = 40;          // points par clé de stockage

module.exports = function(storage, geo, send, now) {
  var st = { session: 0, run: 0, mode: OFF, dist: 0 };
  var last = null, fixAt = 0, jumps = 0, watch = null, timer = null, buf = [], savedAt = 0;

  function read(k, d) { try { var v = storage.getItem(k); return v ? JSON.parse(v) : d; } catch (e) { return d; } }
  function write(k, v) { try { storage.setItem(k, JSON.stringify(v)); return true; } catch (e) { return false; } }

  function meters(a, b) {
    var r = Math.PI / 180, x = (b[1] - a[1]) * r * Math.cos((a[0] + b[0]) / 2 * r), y = (b[0] - a[0]) * r;
    return Math.sqrt(x * x + y * y) * 6371000;
  }

  // Les points sont écrits par petits paquets : si le téléphone coupe l'app, on n'en perd que peu.
  function save() {
    savedAt = now();
    if (st.session) write('gps_state', st);
    if (!buf.length) return;
    var n = read('trkn_' + st.session, 0);
    if (write('trk_' + st.session + '_' + n, buf) && write('trkn_' + st.session, n + 1)) buf = [];
  }

  function report() {
    send({ gps: { run: st.run, mode: st.mode, fix: now() - fixAt < LOST_S * 1000, distance_m: Math.round(st.dist) } });
  }

  function onPosition(p) {
    var c = p.coords, t = (p.timestamp || now()) / 1000;
    if (c.accuracy > MAX_ACCURACY) return;
    fixAt = now();
    var pt = [c.latitude, c.longitude, t];
    if (last && t <= last[2]) return;
    var d = last ? meters(last, pt) : 0;
    if (last && d / (t - last[2]) > MAX_SPEED && ++jumps < 5) return;
    if (jumps >= 5) d = 0;      // le point de départ était faux : on repart d'ici
    jumps = 0;
    if (last && st.mode === ON && d && d < MIN_MOVE) return;
    last = pt;
    if (st.mode !== ON) return;
    st.dist += d;
    // [course, heure, latitude, longitude, altitude, précision]
    buf.push([st.run, Math.round(t), +c.latitude.toFixed(6), +c.longitude.toFixed(6),
              typeof c.altitude === 'number' ? Math.round(c.altitude) : null, Math.round(c.accuracy)]);
    if (buf.length >= CHUNK || now() - savedAt > 30000) save();
  }

  function apply(mode) {
    if (mode !== OFF && watch === null) {
      watch = geo.watchPosition(onPosition, function(e) { console.log('GPS : ' + (e && e.message)); },
                                { enableHighAccuracy: true, maximumAge: 0, timeout: 30000, frequency: 1000 });
    } else if (mode === OFF && watch !== null) {
      geo.clearWatch(watch); watch = null; last = null; fixAt = 0;
    }
    if (mode !== OFF && !timer) timer = setInterval(report, 3000);
    if (mode === OFF && timer) { clearInterval(timer); timer = null; }
  }

  function points(session) {
    var out = [], n = read('trkn_' + session, 0);
    for (var i = 0; i < n; i++) out = out.concat(read('trk_' + session + '_' + i, []));
    return out;
  }
  function remove(session) {
    var n = read('trkn_' + session, 0);
    for (var i = 0; i < n; i++) storage.removeItem('trk_' + session + '_' + i);
    storage.removeItem('trkn_' + session);
  }

  return {
    request: function(r) {
      if (r.session !== st.session) {
        save(); buf = [];
        // JavaScript redémarré en pleine course : on reprend la distance déjà comptée.
        var old = read('gps_state', null);
        st = old && old.session === r.session ? old : { session: r.session, run: 0, mode: OFF, dist: 0 };
      }
      if (r.cancelled) {
        save();
        var all = points(st.session), keep = all.filter(function(p) { return p[0] !== r.cancelled; });
        if (keep.length !== all.length) { remove(st.session); buf = keep; save(); }
      }
      if (r.run !== st.run) { st.run = r.run; st.dist = 0; }
      // Après une pause, on ne compte pas le chemin fait entre-temps.
      if (r.mode === ON && st.mode !== ON && last && now() / 1000 - last[2] > 5) last = null;
      st.mode = r.mode;
      apply(r.mode);
      if (r.mode !== ON) save();
      report();
    },
    flush: save,
    points: points,
    remove: remove
  };
};
