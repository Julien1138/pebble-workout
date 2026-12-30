// Encodeur et décodeur Protobuf réduits à ce qu'utilise proto/workout.proto.
// Un objet JavaScript suit le schéma : { champ: valeur }. Les octets sont des tableaux de nombres.
var schema = require('./schema');

var WIRE = { uint32: 0, sint32: 0, bool: 0, fixed32: 5, string: 2, bytes: 2 };

function utf8(str) {
  var b = [], s = unescape(encodeURIComponent(str || ''));
  for (var i = 0; i < s.length; i++) b.push(s.charCodeAt(i));
  return b;
}
function fromUtf8(bytes) {
  var s = '';
  for (var i = 0; i < bytes.length; i++) s += String.fromCharCode(bytes[i]);
  try { return decodeURIComponent(escape(s)); } catch (e) { return s; }
}
function varint(out, v) {
  while (v > 127) { out.push(v % 128 + 128); v = Math.floor(v / 128); }
  out.push(v);
}
function append(out, bytes) { for (var i = 0; i < bytes.length; i++) out.push(bytes[i]); }
function scalar(out, type, v) {
  if (type === 'fixed32') out.push(v & 255, v >>> 8 & 255, v >>> 16 & 255, v >>> 24 & 255);
  else if (type === 'sint32') varint(out, v < 0 ? -2 * v - 1 : 2 * v);
  else varint(out, type === 'bool' ? (v ? 1 : 0) : v);
}

// Un champ absent de l'objet n'est pas écrit ; un champ présent l'est toujours, même à zéro.
function encode(name, obj) {
  var fields = schema[name], out = [];
  Object.keys(obj).forEach(function(key) {
    var f = fields[key], v = obj[key];
    if (!f) throw new Error(name + '.' + key + ' : champ inconnu');
    if (v === undefined || v === null) return;
    var num = f[0], type = f[1], wire = WIRE[type];
    if (f[2] && wire === 0) {  // liste de nombres, compactée
      var packed = [];
      v.forEach(function(x) { scalar(packed, type, x); });
      if (packed.length) { varint(out, num * 8 + 2); varint(out, packed.length); append(out, packed); }
      return;
    }
    (f[2] ? v : [v]).forEach(function(x) {
      if (wire === 0 || wire === 5) { varint(out, num * 8 + wire); scalar(out, type, x); return; }
      var b = type === 'string' ? utf8(x) : type === 'bytes' ? x : encode(type, x);
      varint(out, num * 8 + 2); varint(out, b.length); append(out, b);
    });
  });
  return out;
}

// Les nombres et textes absents valent 0, false ou ''. Un sous-message absent reste undefined.
function decode(name, d, start, end) {
  var fields = schema[name], byNum = {}, o = {}, i = start || 0;
  if (end === undefined) end = d.length;
  Object.keys(fields).forEach(function(k) {
    var f = fields[k];
    byNum[f[0]] = [k, f[1], f[2]];
    if (f[2]) o[k] = [];
    else if (WIRE[f[1]] !== undefined) o[k] = f[1] === 'bool' ? false : f[1] === 'string' ? '' : f[1] === 'bytes' ? [] : 0;
  });
  function rd() {
    var v = 0, m = 1, c;
    do {
      if (i >= end) throw new Error('message tronqué');
      c = d[i++]; v += (c & 127) * m; m *= 128;
    } while (c & 128);
    return v;
  }
  function num(type) {
    if (type === 'fixed32') {
      if (i + 4 > end) throw new Error('message tronqué');
      i += 4;
      return (d[i - 4] | d[i - 3] << 8 | d[i - 2] << 16 | d[i - 1] << 24) >>> 0;
    }
    var v = rd();
    return type === 'sint32' ? (v % 2 ? -(v + 1) / 2 : v / 2) : type === 'bool' ? v !== 0 : v;
  }
  while (i < end) {
    var tag = rd(), wire = tag & 7, f = byNum[Math.floor(tag / 8)];
    if (wire === 0 || wire === 5) {
      var n = num(f ? f[1] : wire === 5 ? 'fixed32' : 'uint32');
      if (f) { if (f[2]) o[f[0]].push(n); else o[f[0]] = n; }
      continue;
    }
    if (wire !== 2) throw new Error('message illisible');
    var len = rd(), stop = i + len, v;
    if (stop > end) throw new Error('message tronqué');
    if (f && f[2] && WIRE[f[1]] !== 2 && WIRE[f[1]] !== undefined) {
      while (i < stop) o[f[0]].push(num(f[1]));
    } else if (f) {
      v = f[1] === 'string' ? fromUtf8(d.slice(i, stop)) : f[1] === 'bytes' ? Array.prototype.slice.call(d, i, stop)
        : decode(f[1], d, i, stop);
      if (f[2]) o[f[0]].push(v); else o[f[0]] = v;
    }
    i = stop;
  }
  return o;
}

module.exports = { encode: encode, decode: decode, utf8: utf8, fromUtf8: fromUtf8 };
