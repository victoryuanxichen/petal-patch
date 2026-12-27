// The page: input, painting, menus and saved data.
{
const $ = id => document.getElementById(id);
const LEVELS = [[9, 9, 10], [16, 16, 40], [30, 16, 99]];
const TEXT = {
  title: ['藏花园', 'Petal Patch'], music: ['音乐', 'Music'], stats: ['统计', 'Statistics'], options: ['选项', 'Options'], help: ['玩法', 'How to play'],
  level0: ['花坛', 'Flower bed'], level1: ['花园', 'Garden'], level2: ['花海', 'Meadow'], custom: ['自定义', 'Custom'],
  fresh: ['新游戏', 'New game'], again: ['点这里再来一局', 'Click to play again'], won: ['满园花开！', 'In full bloom! '], best: ['新纪录！', 'New record! '],
  lost: ['哎呀，踩到花了', 'Oops, a flower'], pinMode: ['插风车模式', 'Pinwheel mode'], replay: ['重玩本局', 'Replay this board'],
  tip: ['左键翻开，双指点按（右键）插风车，双击数字快开', 'Click to uncover, two-finger click (right-click) for a pinwheel, double-click a number to open around it'],
  tipTouch: ['点一下翻开，长按插风车，点数字快开', 'Tap to uncover, hold for a pinwheel, tap a number to open around it'],
  how1: ['绿叶下面藏着花。翻开所有没有花的格子就赢了，别踩到花。', 'Flowers are hiding under the leaves. Uncover every cell without a flower, and step on none, to win.'],
  how2: ['数字表示周围 8 格里有几朵花。第一次翻开的一定是一片空白。', 'A number tells how many flowers are in the 8 cells around it. Your first cell always opens a blank area.'],
  how3: ['没玩完就关闭也没关系，下次打开会接着玩。重玩的对局和自定义难度不计入统计。', 'Close the page any time and continue later. Replayed and custom boards do not count in the statistics.'],
  sound: ['音效', 'Sound effects'], bgm: ['背景音乐', 'Background music'], animate: ['动画', 'Animation'], question: ['启用问号标记', 'Question marks'],
  confirm: ['放弃对局前询问', 'Ask before abandoning a game'], close: ['关闭', 'Close'], cancel: ['取消', 'Cancel'], start: ['开始', 'Start'],
  width: ['宽度（8–40）', 'Width (8–40)'], height: ['高度（8–24）', 'Height (8–24)'], flowers: ['花朵数量（至少 5）', 'Flowers (at least 5)'],
  fastest: ['最快用时', 'Fastest times'], none: ['暂无', 'None yet'], reset: ['清空', 'Reset'], keep: ['继续玩', 'Keep playing'], abandon: ['放弃', 'Abandon'],
  wonTime: ['恭喜！用时 ', 'Congratulations! Time: '], wonBest: ['恭喜，新纪录！用时 ', 'Congratulations, a new record! '],
  admire: ['继续赏花', 'See the garden'], playAgain: ['再来一局', 'Play again'],
  askLoss: ['放弃当前这局吗？它会计为一次失败。', 'Abandon the current game? It will count as a loss.'], askFree: ['放弃当前这局吗？', 'Abandon the current game?']
};
const KEYS = [
  [['点击', 'Click'], ['翻开格子', 'Uncover a cell']],
  [['双指点按 / 右键 / Control+点按 / 长按', 'Two-finger click / right-click / Control-click / hold'], ['插上或拔掉风车', 'Place or remove a pinwheel']],
  [['双击数字 / 中键 / 左右键同按', 'Double-click a number / middle click / both buttons'], ['风车数量与数字相符时，翻开其余相邻格子', 'When the pinwheels match, uncover the other cells around it']],
  [['方向键、空格、F', 'Arrows, Space, F'], ['移动、翻开、插风车', 'Move, uncover, pinwheel']],
  [['N、R、M', 'N, R, M'], ['新游戏、重玩本局、音乐开关', 'New game, replay, music on or off']]];

// ---- saved data (this browser only)
const KEY = 'petal-patch';
const read = () => { try { return JSON.parse(localStorage.getItem(KEY)) || {}; } catch { return {}; } };
const data = read();
const set = Object.assign({ level: 0, custom: [20, 14, 50], sound: true, music: true, animate: true, question: false, confirm: true,
  english: !/^zh/i.test(navigator.language || 'zh') }, data.settings);
// Version 1.0 used other board sizes and kept its results in data.stats; those times are not comparable.
const stats = [0, 1, 2].map(i => Object.assign({ played: 0, won: 0, streak: 0, bestWins: 0, worstLosses: 0, best: [] }, data.standard?.[i]));
const store = () => {
  const game = board.state === 'playing' ? { board: board.save(), level, ms: Math.round(elapsed()) } : null;
  try { localStorage.setItem(KEY, JSON.stringify({ settings: set, stats: data.stats, standard: stats, game })); } catch { /* private browsing: play on without saving */ }
};
const t = k => TEXT[k][+set.english];

// ---- state
let level = set.level in [0, 1, 2, 3] ? set.level : 0;
let board = new Board(...(level < 3 ? LEVELS[level] : set.custom));
let ms = 0, since = 0, running = false, status = '';
const kept = data.game && Board.load(data.game.board);
if (kept) { board = kept; level = data.game.level in [0, 1, 2, 3] ? data.game.level : 3; ms = Math.max(0, +data.game.ms || 0); }

const elapsed = () => ms + (running ? performance.now() - since : 0);
const clock = on => { if (on === running) return; if (on) since = performance.now(); else ms = elapsed(); running = on; };
const busy = () => document.hidden || !!document.querySelector('dialog[open]');
const syncClock = () => clock(board.state === 'playing' && !busy());
const seconds = v => { const d = Math.floor(v / 100); return `${Math.floor(d / 10)}.${d % 10}${set.english ? ' s' : ' 秒'}`; };

// ---- painting
const canvas = $('board'), g = canvas.getContext('2d');
const dark = matchMedia('(prefers-color-scheme: dark)'), calm = matchMedia('(prefers-reduced-motion: reduce)'), touch = matchMedia('(pointer: coarse)');
const night = () => { const k = document.documentElement.dataset.theme; return k ? k === 'dark' : dark.matches; };
let cell = 36, px = 36, art = null, artKey = '', frame = 0;
let anim = new Map();  // cell -> { at, len }
let hot = -1, focus = -1, down = false, both = false;

function layout() {
  const phone = innerWidth <= 600, pad = phone ? 32 : 56;
  const byWidth = Math.floor((document.documentElement.clientWidth - pad) / board.w);
  const used = document.querySelector('header').offsetHeight + $('hud').offsetHeight + (phone ? 160 : 165);
  const byHeight = Math.floor((innerHeight - used) / board.h);
  // Never too small to hit: a large board scrolls inside the planter instead.
  cell = Math.max(touch.matches ? 32 : 22, Math.min(46, byWidth, Math.max(byHeight, 26)));
  px = Math.round(cell * (devicePixelRatio || 1));
  canvas.width = px * board.w;
  canvas.height = px * board.h;
  canvas.style.width = cell * board.w + 'px';
  canvas.style.height = cell * board.h + 'px';
  canvas.setAttribute('aria-label', `${t('title')} ${board.w} × ${board.h}`);
  const key = px + ':' + night();
  if (key !== artKey) { art = Art.sprites(px, night()); artKey = key; }
  redraw();
}

const redraw = () => { frame ||= requestAnimationFrame(paint); };
const previewed = i => down && hot >= 0 && !board.finished && !board.cells[i].open && board.cells[i].mark !== Board.PIN &&
  (i === hot || (both && board.near(hot).includes(i)));

function paint() {
  frame = 0;
  const now = performance.now();
  g.clearRect(0, 0, canvas.width, canvas.height);
  board.cells.forEach((c, i) => {
    const x = i % board.w * px, y = Math.floor(i / board.w) * px, a = anim.get(i), v = (i * 7 + Math.floor(i / board.w) * 5) % 3;
    let p = 1;
    if (a) { p = Math.min(1, Math.max(0, (now - a.at) / a.len)); if (p >= 1) anim.delete(i); }
    const draw = (name, scale = 1) => { const s = px * scale, o = (px - s) / 2; if (s > 0) g.drawImage(art[name], x + o, y + o, s, s); };
    const pop = p >= 1 ? 1 : p <= 0 ? 0 : 1 + 2.2 * (p - 1) ** 3 + 1.2 * (p - 1) ** 2;
    const pin = c.mark === Board.PIN;
    const shown = c.flower && (c.open || board.state === 'won' || (board.state === 'lost' && !pin));
    if (c.open || shown) {
      draw(c.open && c.flower ? 'hit' : 'soil');
      if (c.flower) {
        if (p <= 0) { draw('leaf' + v); if (pin) draw('pin'); }
        else draw('flower' + (i * 5 + Math.floor(i / board.w) * 3) % 3, pop);
      } else {
        if (c.around && p > .3) draw('n' + c.around);
        if (p < 1) draw('leaf' + v, 1 - p);
      }
      return;
    }
    draw((previewed(i) ? 'down' : i === hot && !down && !board.finished ? 'hot' : 'leaf') + v);
    if (c.mark === Board.QUESTION) draw('question');
    if (pin) { draw('pin', pop); if (board.state === 'lost') { if (!c.flower) draw('cross'); } }
  });
  if (focus >= 0) g.drawImage(art.focus, focus % board.w * px, Math.floor(focus / board.w) * px);
  if (anim.size) redraw();
}

function hud() {
  $('count').textContent = board.n - board.pins;
  const s = Math.floor(elapsed() / 1000), two = n => String(n).padStart(2, '0');
  $('time').textContent = s < 3600 ? `${Math.floor(s / 60)}:${two(s % 60)}` : `${Math.floor(s / 3600)}:${two(Math.floor(s / 60) % 60)}:${two(s % 60)}`;
}
function button() {
  const b = $('again');
  b.textContent = status || t('fresh');
  if (status) { const s = document.createElement('small'); s.textContent = t('again'); b.append(s); }
  $('bReplay').disabled = board.state === 'ready';
}
const animate = (i, delay, len) => { if (set.animate && !calm.matches) anim.set(i, { at: performance.now() + delay, len }); };
const distance = (a, b) => Math.hypot(a % board.w - b % board.w, Math.floor(a / board.w) - Math.floor(b / board.w));

// ---- game flow
// Counts in the statistics: a preset board, not a replay. A game saved by version 1.0 has another size.
const ranked = () => level < 3 && !board.isReplay && [board.w, board.h, board.n].every((v, k) => v === LEVELS[level][k]);
const say = name => { if (set.sound) Sounds.play(name); };

function act(opened, from) {
  if (!opened.length) return;
  for (const i of opened) animate(i, distance(i, from) * 16, 150);
  if (board.finished) finish(from);
  else say(opened.length > 5 ? 'flood' : 'open');
  syncClock();
  after();
}
function after() { hud(); button(); redraw(); store(); }

function finish(from) {
  clock(false);
  const won = board.state === 'won', time = Math.max(1, Math.round(ms));
  board.cells.forEach((c, i) => {
    if (won && c.flower) animate(i, 150 + (i % board.w + Math.floor(i / board.w)) * 22, 420);
    else if (!won && c.flower && c.mark !== Board.PIN && i !== board.stepped) animate(i, 120 + distance(i, from) * 45, 220);
  });
  let record = false;
  if (ranked()) {
    const s = stats[level];
    if (won) {
      const d = new Date(), date = [d.getFullYear(), d.getMonth() + 1, d.getDate()].map(n => String(n).padStart(2, '0')).join('-');
      s.played++; s.won++;
      s.streak = Math.max(s.streak, 0) + 1;
      s.bestWins = Math.max(s.bestWins, s.streak);
      record = !s.best.length || time < s.best[0].ms;
      s.best.push({ ms: time, date });
      s.best.sort((a, b) => a.ms - b.ms);
      s.best.length = Math.min(5, s.best.length);
    } else lose(s);
  }
  status = won ? t(record ? 'best' : 'won') + seconds(time) : t('lost');
  say(won ? 'win' : 'oops');
  if (won) celebrate(t(record ? 'wonBest' : 'wonTime') + seconds(time));
}
// Opens the "You Won!" card once every flower has bloomed, unless a new game has started by then.
let cheer = 0;
function celebrate(text) {
  const last = Math.max(0, ...[...anim.values()].map(a => a.at + a.len - performance.now()));
  cheer = setTimeout(async () => {
    if (document.querySelector('dialog[open]')) return;
    $('wonText').textContent = text;
    if (await ask($('dWon')) === 'again') fresh();
  }, last);
}
function lose(s) { s.played++; s.streak = Math.min(s.streak, 0) - 1; s.worstLosses = Math.max(s.worstLosses, -s.streak); }

async function mayAbandon() {
  if (board.state !== 'playing') return true;
  const counts = ranked();
  if (set.confirm) {
    $('askText').textContent = t(counts ? 'askLoss' : 'askFree');
    if (await ask($('dAsk')) !== 'yes') return false;
  }
  if (counts) lose(stats[level]);
  return true;
}
const show = d => { if (!d.open) { d.returnValue = ''; d.showModal(); syncClock(); } };
const ask = d => new Promise(r => { if (d.open) return r(''); show(d); d.addEventListener('close', () => r(d.returnValue), { once: true }); });

function clear() { clearTimeout(cheer); clock(false); ms = 0; status = ''; anim.clear(); hot = -1; }
async function fresh(to = level) {
  if (!await mayAbandon()) return;
  level = set.level = to;
  board = new Board(...(to < 3 ? LEVELS[to] : set.custom));
  clear();
  if (focus >= 0) focus = middle();
  words();
  layout();
  after();
}
async function replay() {
  if (board.state === 'ready' || !await mayAbandon()) return;
  const opened = board.replay();
  clear();
  act(opened, opened[0]);
  after();
}
const press = i => { if (i >= 0) act(board.cells[i].open ? board.chord(i) : board.open(i), i); };
function mark(i) {
  if (i < 0 || !board.cycleMark(i, set.question)) return;
  anim.delete(i);
  if (board.cells[i].mark === Board.PIN) animate(i, 0, 220);
  say('mark');
  after();
}
const middle = () => (board.h >> 1) * board.w + (board.w >> 1);

// ---- mouse and touch
let pinMode = false, right = false, held = 0, tapped = null, last = { i: -1, at: 0 };
const at = e => {
  const r = canvas.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / cell), y = Math.floor((e.clientY - r.top) / cell);
  return x >= 0 && y >= 0 && x < board.w && y < board.h ? y * board.w + x : -1;
};
const release = () => { down = both = right = false; clearTimeout(held); tapped = null; redraw(); };

canvas.addEventListener('pointerdown', e => {
  focus = -1;
  hot = at(e);
  if (e.pointerType !== 'mouse') {
    // The first touch decides: a tap uncovers, a hold places a pinwheel, a swipe scrolls.
    if (!e.isPrimary) return release();
    const i = tapped = hot;
    held = setTimeout(() => { if (tapped === i) { tapped = null; mark(i); navigator.vibrate?.(15); } }, 380);
    return;
  }
  e.preventDefault();
  canvas.focus({ preventScroll: true });
  canvas.setPointerCapture(e.pointerId);
  if (e.button === 1) { if (hot >= 0 && board.cells[hot].open) press(hot); return; }
  if (e.button === 2 || (e.button === 0 && (e.ctrlKey || pinMode) && !(hot >= 0 && board.cells[hot].open))) { right = e.button === 2; mark(hot); return; }
  if (e.button === 0) { down = true; redraw(); }
});
// With one button held, the browser reports the second one as a move.
canvas.addEventListener('pointermove', e => {
  const i = at(e);
  if (e.pointerType !== 'mouse') return;
  if ((e.buttons & 3) === 3 && !both) { both = down = true; redraw(); }
  if (both && (e.buttons & 3) !== 3) { release(); if (i >= 0 && board.cells[i].open) press(i); hot = i; return; }
  if (i !== hot) { hot = i; redraw(); }
});
canvas.addEventListener('pointerup', e => {
  const i = at(e);
  if (e.pointerType !== 'mouse') {
    const ok = tapped !== null && tapped === i;
    release();
    hot = -1;
    if (ok) { if (pinMode && !board.cells[i].open) mark(i); else press(i); }
    return;
  }
  const single = down && !both, two = both;
  release();
  hot = i;
  if (i < 0) return;
  if (two) { if (board.cells[i].open) press(i); return; }
  if (!single || e.button !== 0) return;
  const now = performance.now(), again = last.i === i && now - last.at < 450;
  last = { i, at: again ? 0 : now };
  if (!board.cells[i].open || again) press(i);
});
canvas.addEventListener('pointercancel', () => { release(); hot = -1; });
canvas.addEventListener('pointerleave', e => { if (!down) { hot = -1; redraw(); } });
canvas.addEventListener('contextmenu', e => e.preventDefault());

// ---- keyboard
addEventListener('keydown', e => {
  Sounds.unlock();
  if (busy() || e.metaKey || e.ctrlKey || e.altKey) return;
  const k = e.key.toLowerCase(), step = { arrowleft: [-1, 0], arrowright: [1, 0], arrowup: [0, -1], arrowdown: [0, 1] }[k];
  if (step) {
    e.preventDefault();
    if (focus < 0) focus = middle();
    else {
      const x = Math.min(board.w - 1, Math.max(0, focus % board.w + step[0])), y = Math.min(board.h - 1, Math.max(0, Math.floor(focus / board.w) + step[1]));
      focus = y * board.w + x;
    }
    canvas.focus({ preventScroll: true });
    const s = $('scroll'), left = focus % board.w * cell, top = Math.floor(focus / board.w) * cell;
    if (left < s.scrollLeft || left + cell > s.scrollLeft + s.clientWidth) s.scrollLeft = left - s.clientWidth / 2;
    if (top < s.scrollTop || top + cell > s.scrollTop + s.clientHeight) s.scrollTop = top - s.clientHeight / 2;
    redraw();
  } else if (k === ' ' && !(e.target instanceof HTMLButtonElement)) {
    e.preventDefault();
    if (board.finished) fresh();
    else if (focus >= 0) press(focus);
  } else if (e.repeat) return;
  else if (k === 'f') { if (focus >= 0) mark(focus); }
  else if (k === 'n') fresh();
  else if (k === 'r') replay();
  else if (k === 'm') option('music', !set.music);
});
addEventListener('pointerdown', () => Sounds.unlock(), true);
addEventListener('pointerup', () => Sounds.unlock(), true);  // Safari accepts sound only from here on touch screens

// ---- menus and dialogs
const BOXES = { oSound: 'sound', oMusic: 'music', oAnimate: 'animate', oQuestion: 'question', oConfirm: 'confirm' };
function option(name, value) {
  set[name] = value;
  if (name === 'music') Sounds.music(value);
  if (name === 'animate') anim.clear();
  words();
  redraw();
  store();
}
function words() {
  document.documentElement.lang = set.english ? 'en' : 'zh-CN';
  document.title = t('title');
  for (const e of document.querySelectorAll('[data-t]')) e.textContent = t(e.dataset.t === 'tip' && touch.matches ? 'tipTouch' : e.dataset.t);
  $('levels').replaceChildren(...['level0', 'level1', 'level2', 'custom'].map((k, i) => {
    const b = document.createElement('button');
    b.id = 'level' + i;
    b.textContent = t(k);
    if (i < 3) b.title = `${LEVELS[i][0]} × ${LEVELS[i][1]}, ${LEVELS[i][2]}`;
    b.setAttribute('aria-pressed', i === level);
    b.onclick = () => i < 3 ? fresh(i) : custom();
    return b;
  }));
  $('keys').replaceChildren(...KEYS.flatMap(([a, b]) => [['dt', a], ['dd', b]].map(([tag, v]) => {
    const e = document.createElement(tag);
    e.textContent = v[+set.english];
    return e;
  })));
  $('bMusic').setAttribute('aria-pressed', set.music);
  $('oLang').textContent = set.english ? '中文' : 'English';
  for (const id in BOXES) $(id).checked = set[BOXES[id]];
  const chosen = $('sLevel').value;
  $('sLevel').replaceChildren(...LEVELS.map((l, i) => new Option(`${t('level' + i)}  ${l[0]} × ${l[1]}, ${l[2]}`, i)));
  $('sLevel').value = chosen || '0';
}
function fillStats() {
  const s = stats[+$('sLevel').value], en = set.english;
  const now = !s.streak ? '–' : en ? `${Math.abs(s.streak)} ${s.streak > 0 ? 'won' : 'lost'} in a row` : `${s.streak > 0 ? '连胜' : '连败'} ${Math.abs(s.streak)} 局`;
  const rows = [['已玩', 'Played', s.played], ['获胜', 'Won', s.won], ['胜率', 'Win rate', (s.played ? Math.round(s.won / s.played * 100) : 0) + '%'],
    ['当前', 'Now', now], ['最长连胜', 'Longest winning run', s.bestWins], ['最长连败', 'Longest losing run', s.worstLosses]];
  $('sBody').replaceChildren(...rows.flatMap(r => [['dt', r[+en]], ['dd', r[2]]].map(([tag, v]) => { const e = document.createElement(tag); e.textContent = v; return e; })));
  $('sTimes').replaceChildren(...s.best.map(b => { const e = document.createElement('li'); e.textContent = `${seconds(b.ms)}   ${b.date}`; return e; }));
  if (!s.best.length) $('sTimes').textContent = t('none');
  $('sReset').disabled = !s.played;
}
function custom() {
  ['cW', 'cH', 'cN'].forEach((id, i) => { $(id).value = set.custom[i]; });
  show($('dCustom'));
}
$('fCustom').onsubmit = e => {
  e.preventDefault();
  const v = ['cW', 'cH', 'cN'].map(id => Math.floor(+$(id).value) || 0), fit = (x, a, b) => Math.min(b, Math.max(a, x));
  const w = fit(v[0], Board.MinW, Board.MaxW), h = fit(v[1], Board.MinH, Board.MaxH), n = fit(v[2], Board.MinFlowers, Board.maxFlowers(w, h));
  // Out-of-range numbers are corrected and shown before the game starts.
  if (w !== v[0] || h !== v[1] || n !== v[2]) { $('cW').value = w; $('cH').value = h; $('cN').value = n; return; }
  set.custom = [w, h, n];
  $('dCustom').close();
  fresh(3);
};
$('cCancel').onclick = () => $('dCustom').close();
$('again').onclick = () => fresh();
$('bReplay').onclick = replay;
$('bPin').onclick = () => { pinMode = !pinMode; $('bPin').setAttribute('aria-pressed', pinMode); };
$('bMusic').onclick = () => option('music', !set.music);
$('bHelp').onclick = () => show($('dHelp'));
$('bOptions').onclick = () => show($('dOptions'));
$('bStats').onclick = () => { $('sLevel').value = level < 3 ? level : 0; fillStats(); show($('dStats')); };
$('sLevel').onchange = fillStats;
$('sReset').onclick = () => {
  Object.assign(stats[+$('sLevel').value], { played: 0, won: 0, streak: 0, bestWins: 0, worstLosses: 0, best: [] });
  fillStats();
  store();
};
$('oLang').onclick = () => { option('english', !set.english); if (board.finished) status = ''; button(); };
for (const id in BOXES) $(id).onchange = e => option(BOXES[id], e.target.checked);
for (const d of document.querySelectorAll('dialog')) d.addEventListener('close', () => { syncClock(); hud(); });

document.addEventListener('visibilitychange', () => { syncClock(); Sounds.pause(document.hidden); store(); });
addEventListener('pagehide', store);
const everything = () => { Art.scene($('scene'), night()); layout(); };
addEventListener('resize', everything);
dark.addEventListener('change', everything);
const themeWatch = new MutationObserver(everything);
themeWatch.observe(document.documentElement, { attributes: true, attributeFilter: ['data-theme'] });
setInterval(() => { if (running) hud(); }, 200);

words();
Art.flower($('icon').getContext('2d'), 68, 0);
[72, 92, 112, 92, 72].forEach((s, i) => {
  const c = $('wonFlowers').getContext('2d');
  c.translate(20 + i * 104 - (s - 64) / 2, (112 - s) / 2);
  Art.flower(c, s, i % 3);
  c.resetTransform();
});
Sounds.music(set.music);
syncClock();
hud();
button();
everything();
document.fonts?.ready.then(() => { artKey = ''; layout(); });
}
