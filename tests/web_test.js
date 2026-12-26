// node tests/web_test.js: the web rules must behave like the C++ ones.
const assert = require('assert'), Board = require('../web/board.js');
let seed = 1;
const random = () => ((seed = seed * 48271 % 2147483647) - 1) / 2147483646;
const pick = n => Math.floor(random() * n);

for (const [w, h] of [[8, 8], [9, 9], [16, 16], [30, 16], [40, 24]])  // first cell always opens a blank area
  for (let i = 0; i < w * h; i += w * h > 300 ? 7 : 1) {
    const b = new Board(w, h, 9999), opened = b.open(i, random);
    assert(opened.length >= 4 && opened[0] === i && b.cells[i].around === 0 && b.state !== 'lost');
    assert.strictEqual(b.cells.filter(c => c.flower).length, Board.maxFlowers(w, h));
  }

for (let k = 0; k < 300; k++) {  // random games end, save, load and replay correctly
  const b = new Board(18, 14, 40), first = b.open(pick(252), random);
  while (!b.finished) {
    const c = Board.load(b.save());
    assert.strictEqual(c.save(), b.save());
    b.open(pick(252), random);
  }
  if (b.state === 'lost') assert(b.cells[b.stepped].flower);
  assert.strictEqual(Board.load(b.save()), null);
  assert.deepStrictEqual(b.replay(), first);
  assert(b.isReplay && b.state === 'playing');
}

const fixed = rows => {  // chording
  const s = rows.join(''), n = s.split('*').length - 1;
  return Board.load(`1 ${rows[0].length} ${rows.length} ${n} 1 0 -1 ${s.replace(/\./g, 'a').replace(/\*/g, 'b')}`);
};
const rows = ['*..*...*', ...Array(6).fill('........'), '*......*'];
let b = fixed(rows);
b.open(1);
assert.strictEqual(b.chord(1).length, 0);
b.cycleMark(0, false);
assert(b.chord(1).length > 0 && b.state === 'playing');
b = fixed(rows);
b.open(1); b.cycleMark(9, false); b.chord(1);
assert(b.state === 'lost' && b.stepped === 0);
b = fixed(rows);
b.cycleMark(30, true);
assert.strictEqual(b.open(30).length, 0);
for (let i = 0; i < 64; i++) if (!b.cells[i].flower && b.cells[i].mark !== Board.PIN) b.open(i);
assert.strictEqual(b.state, 'playing');
b.cycleMark(30, true); b.open(30);
assert(b.state === 'won' && b.pins === 5);
for (const bad of [undefined, '', 'x', '1 8 8 9 1 0 -1 aaa', '1 99 8 9 0 0 -1 a']) assert.strictEqual(Board.load(bad), null);
console.log('all web tests passed');
