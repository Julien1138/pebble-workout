function s(ex, mode, targets, rest, more) {
  var o = { ex: ex, mode: mode, targets: targets, rest: rest || 0, weight: 0, name: '' };
  for (var k in more || {}) o[k] = more[k];
  return o;
}
module.exports = {
  settings: { hrMax: 190, hrAlert: 0, prep: 5, vibrate: true, autoStart: true, record: true, gps: true, theme: 'night', figure: 'man' },
  programs: [
    { name: 'Full body', blocks: [
      { rounds: 1, rest: 0, steps: [s(51, 'time', [45], 20), s(20, 'reps', [10], 20)] },
      { rounds: 3, rest: 0, steps: [s(1, 'reps', [12, 10, 8], 75)] },
      { rounds: 3, rest: 0, steps: [s(12, 'reps', [10, 8, 8], 75)] },
      { rounds: 3, rest: 0, steps: [s(20, 'reps', [15], 60)] },
      { rounds: 3, rest: 0, steps: [s(30, 'time', [40, 35, 30], 45)] } ] },
    { name: 'Tractions + dips', blocks: [
      { rounds: 4, rest: 120, steps: [s(10, 'reps', [6, 5, 5, 4], 30), s(5, 'reps', [10, 8, 8, 6], 30)] },
      { rounds: 3, rest: 60, steps: [s(42, 'reps', [10], 20), s(32, 'time', [25], 20)] },
      { rounds: 1, rest: 0, steps: [s(14, 'open', [], 0)] } ] },
    { name: 'Fractionné 400 m', blocks: [
      { rounds: 1, rest: 0, steps: [s(60, 'time', [600], 0, { name: 'Échauffement' })] },
      { rounds: 8, rest: 0, steps: [s(61, 'dist', [400], 0), s(62, 'time', [90], 0)] },
      { rounds: 1, rest: 0, steps: [s(60, 'time', [300], 0, { name: 'Retour au calme' })] } ] },
    { name: 'Footing libre', blocks: [
      { rounds: 1, rest: 0, steps: [s(60, 'open', [], 0)] } ] },
    { name: 'Course + calisthénie', blocks: [
      { rounds: 4, rest: 90, steps: [s(60, 'time', [300], 15), s(1, 'reps', [12], 15), s(20, 'reps', [20], 15), s(50, 'reps', [8], 15)] } ] }
  ]
};
