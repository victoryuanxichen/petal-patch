// Game rules. The same rules and save format as src/board.cpp.
(root => {
  const NONE = 0, PIN = 1, QUESTION = 2;
  const clamp = (v, a, b) => Math.min(b, Math.max(a, v));

  class Board {
    static MinW = 8; static MaxW = 40; static MinH = 8; static MaxH = 24; static MinFlowers = 5;
    // Always leaves room for the first cell and its eight neighbours to stay empty.
    static maxFlowers(w, h) { return (w - 1) * (h - 1); }

    constructor(w = 10, h = 10, n = 12) { this.reset(w, h, n); }

    reset(w, h, n) {
      this.w = clamp(w, Board.MinW, Board.MaxW);
      this.h = clamp(h, Board.MinH, Board.MaxH);
      this.n = clamp(n, Board.MinFlowers, Board.maxFlowers(this.w, this.h));
      this.cells = Array.from({ length: this.w * this.h }, () => ({ flower: false, open: false, mark: NONE, around: 0 }));
      this.placed = this.isReplay = false;
      this.stepped = this.start = -1;
      this.state = 'ready';
    }

    get size() { return this.w * this.h; }
    get finished() { return this.state === 'won' || this.state === 'lost'; }
    get pins() { return this.cells.filter(c => c.mark === PIN).length; }

    near(i) {
      const x = i % this.w, y = (i - x) / this.w, out = [];
      for (let b = Math.max(0, y - 1); b <= Math.min(this.h - 1, y + 1); b++)
        for (let a = Math.max(0, x - 1); a <= Math.min(this.w - 1, x + 1); a++)
          if (a !== x || b !== y) out.push(b * this.w + a);
      return out;
    }

    place(first, random) {
      const keep = new Set([first, ...this.near(first)]);
      const pool = this.cells.map((_, i) => i).filter(i => !keep.has(i));
      for (let k = 0; k < this.n; k++) {
        const j = k + Math.floor(random() * (pool.length - k));
        [pool[k], pool[j]] = [pool[j], pool[k]];
        this.cells[pool[k]].flower = true;
      }
      this.count();
      this.placed = true;
      this.start = first;
    }

    count() { this.cells.forEach((c, i) => { c.around = this.near(i).filter(j => this.cells[j].flower).length; }); }

    flood(from, opened) {
      const push = i => { const c = this.cells[i]; c.open = true; c.mark = NONE; opened.push(i); };
      const c = this.cells[from];
      if (c.open || c.mark === PIN) return;
      let head = opened.length;
      push(from);
      if (c.flower) { if (this.stepped < 0) this.stepped = from; return; }
      for (; head < opened.length; head++) {
        const k = this.cells[opened[head]];
        if (k.around || k.flower) continue;
        for (const j of this.near(opened[head])) if (!this.cells[j].open && this.cells[j].mark !== PIN) push(j);
      }
    }

    settle(opened) {
      if (!opened.length) return opened;
      if (this.stepped >= 0) this.state = 'lost';
      else if (this.cells.filter(c => c.open).length === this.size - this.n) {
        this.state = 'won';
        for (const c of this.cells) if (c.flower) c.mark = PIN;
      } else this.state = 'playing';
      return opened;
    }

    // These return the cells they opened, starting with the one asked for.
    open(i, random = Math.random) {
      if (this.finished || this.cells[i].open || this.cells[i].mark === PIN) return [];
      if (!this.placed) this.place(i, random);
      const opened = [];
      this.flood(i, opened);
      return this.settle(opened);
    }

    chord(i) {
      const c = this.cells[i];
      if (this.finished || !c.open || !c.around) return [];
      const near = this.near(i), opened = [];
      if (near.filter(j => this.cells[j].mark === PIN).length !== c.around) return [];
      for (const j of near) this.flood(j, opened);
      return this.settle(opened);
    }

    // Same layout again, with the first blank area already open.
    replay() {
      for (const c of this.cells) { c.open = false; c.mark = NONE; }
      this.isReplay = this.placed;
      this.stepped = -1;
      this.state = 'ready';
      const opened = [];
      if (this.start >= 0) this.flood(this.start, opened);
      return this.settle(opened);
    }

    cycleMark(i, question) {
      const c = this.cells[i];
      if (this.finished || c.open) return false;
      c.mark = c.mark === NONE ? PIN : c.mark === PIN && question ? QUESTION : NONE;
      return true;
    }

    save() {
      const cells = this.cells.map(c => String.fromCharCode(97 + c.flower + 2 * c.open + 4 * c.mark)).join('');
      return ['1', this.w, this.h, this.n, +this.placed, +this.isReplay, this.start, cells].join(' ');
    }

    // Returns null when the text is not a valid unfinished game.
    static load(text) {
      const f = String(text).split(' ');
      if (f.length !== 8 || f[0] !== '1') return null;
      const [w, h, n, placed, replay, start] = f.slice(1, 7).map(Number), body = f[7];
      if (![w, h, n, start].every(Number.isInteger) || w < Board.MinW || w > Board.MaxW || h < Board.MinH || h > Board.MaxH ||
          n < Board.MinFlowers || n > Board.maxFlowers(w, h) || body.length !== w * h || !/^[a-l]+$/.test(body)) return null;
      const b = new Board(w, h, n);
      b.cells.forEach((c, i) => {
        const v = body.charCodeAt(i) - 97;
        c.flower = !!(v & 1); c.open = !!(v & 2); c.mark = v >> 2;
      });
      const open = b.cells.filter(c => c.open).length;
      if (b.cells.some(c => c.open && (c.flower || c.mark)) || b.cells.filter(c => c.flower).length !== (placed ? n : 0) ||
          (open && !placed) || open >= w * h - n) return null;
      if (start < -1 || start >= w * h || (start >= 0 && (!placed || b.cells[start].flower))) return null;
      b.placed = !!placed; b.isReplay = !!replay; b.start = start;
      b.count();
      b.state = open ? 'playing' : 'ready';
      return b;
    }
  }
  Object.assign(Board, { NONE, PIN, QUESTION });
  root.Board = Board;
  if (typeof module !== 'undefined') module.exports = Board;
})(typeof window === 'undefined' ? globalThis : window);
