// Sound effects and music, synthesised like src/synth.cpp. Nothing is downloaded.
(root => {
  const RATE = 32000, TAU = Math.PI * 2;
  const hz = midi => 440 * 2 ** ((midi - 69) / 12);

  class Track {
    constructor(seconds, wrap = false) { this.v = new Float32Array(Math.ceil(seconds * RATE)); this.wrap = wrap; }
    put(i, x) {
      if (this.wrap) i %= this.v.length;
      if (i < this.v.length) this.v[i] += x;
    }
    // A wooden bar struck with a soft mallet.
    bar(at, midi, gain, ring = .55) {
      const f = hz(midi) * TAU / RATE, start = Math.floor(at * RATE), n = Math.floor(ring * 4 * RATE);
      for (let i = 0; i < n; i++) {
        const t = i / RATE, env = gain * Math.min(1, t / .003) * Math.min(1, (n - i) / 400);
        let x = Math.sin(f * i) * Math.exp(-t / ring);
        if (t < .4) x += .28 * Math.sin(3.93 * f * i) * Math.exp(-t / .06) + .08 * Math.sin(9.2 * f * i) * Math.exp(-t / .02);
        this.put(start + i, env * x);
      }
    }
    bass(at, midi, gain) {
      const f = hz(midi) * TAU / RATE, start = Math.floor(at * RATE);
      for (let i = 0; i < RATE; i++) {
        const t = i / RATE;
        this.put(start + i, gain * Math.min(1, t / .008) * Math.exp(-t / .28) * (1 - t) * (Math.sin(f * i) + .3 * Math.sin(2 * f * i)));
      }
    }
    tick(at, gain) {
      const start = Math.floor(at * RATE), n = RATE / 25;
      let last = 0;
      for (let i = 0; i < n; i++) {
        const x = Math.random() * 2 - 1;
        this.put(start + i, gain * (x - last) * .5 * Math.exp(-6 * i / n) * Math.min(1, i / 60));
        last = x;
      }
    }
  }

  const SCALE = [74, 76, 79, 81, 83, 86, 88];
  const EFFECTS = {
    open(step) { const t = new Track(.64); t.bar(0, SCALE[step * 3 % 7], .42, .16); return t.v; },
    flood() { const t = new Track(1.1); for (let i = 0; i < 5; i++) t.bar(i * .055, SCALE[i + 1], .3, .22); return t.v; },
    mark() { const t = new Track(.87); t.bar(0, 86, .26, .1); t.bar(.07, 91, .26, .2); return t.v; },
    oops() { const t = new Track(2.5); [71, 69, 67].forEach((n, i) => t.bar(i * .16, n, .4, .2)); t.bar(.5, 62, .5, .5); return t.v; },
    win() {
      const t = new Track(4.2);
      [67, 71, 74, 76, 79, 83, 86].forEach((n, i) => t.bar(i * .09, n, .3, .4));
      for (const n of [74, 79, 83, 91]) t.bar(.8, n, .22, .8);
      t.bar(1, 95, .15, .8);
      return t.v;
    }
  };

  // Sixteen bars of eighth notes, written for this game. 0 is a rest.
  const MELODY = [
    [79, 0, 74, 76, 0, 79, 0, 0], [83, 0, 81, 0, 79, 76, 0, 0], [76, 0, 79, 0, 84, 0, 83, 79], [81, 0, 0, 78, 74, 0, 0, 0],
    [79, 0, 74, 76, 0, 79, 0, 83], [86, 0, 83, 0, 81, 0, 79, 0], [84, 83, 0, 79, 0, 76, 0, 78], [79, 0, 0, 0, 74, 0, 0, 0],
    [88, 0, 86, 0, 83, 0, 79, 0], [83, 0, 0, 81, 79, 0, 76, 0], [84, 0, 0, 83, 84, 0, 88, 0], [86, 0, 0, 0, 81, 0, 78, 0],
    [76, 0, 79, 83, 0, 88, 0, 0], [86, 0, 83, 0, 79, 0, 74, 0], [76, 79, 0, 84, 0, 81, 0, 78], [79, 0, 0, 74, 67, 0, 0, 0]];
  const G = [43, 59, 62, 67], Em = [40, 59, 64, 67], C = [36, 60, 64, 67], D = [38, 57, 62, 66], Bm = [47, 59, 62, 66];
  const CHORDS = [G, Em, C, D, G, Bm, C, G, Em, Em, C, D, Em, G, [38, 60, 62, 66], G];

  // Renders one bar at a time so the page never freezes.
  async function song() {
    const e8 = 60 / 108 / 2, t = new Track(16 * 8 * e8, true);
    for (let b = 0; b < 16; b++) {
      const bar = b * 8 * e8, c = CHORDS[b];
      MELODY[b].forEach((n, e) => {
        const at = bar + (e + (e % 2 ? .12 : 0)) * e8;
        if (n) t.bar(at, n, e % 4 ? .24 : .28, .38);
        if (e % 2) t.tick(at, .05);
      });
      t.bass(bar, c[0], .3);
      t.bass(bar + 4 * e8, c[0] + 7, .22);
      for (const e of [2, 5.12, 6]) for (let k = 1; k < 4; k++) t.bar(bar + e * e8, c[k], .055, .25);
      await new Promise(r => setTimeout(r));
    }
    return t.v;
  }

  let ctx = null, musicGain = null, loading = false, wantMusic = false, step = 0;
  const cache = {};
  const buffer = v => { const b = ctx.createBuffer(1, v.length, RATE); b.copyToChannel(v, 0); return b; };

  root.Sounds = {
    // Browsers allow sound only after a click or key press: call this from one.
    unlock() {
      try {
        ctx ??= new (root.AudioContext || root.webkitAudioContext)();
        if (ctx.state !== 'running' && !document.hidden) ctx.resume().catch(() => {});
        if (wantMusic) this.music(true);
      } catch { ctx = null; }
    },
    play(name) {
      if (!ctx) return;
      const key = name === 'open' ? name + step++ % 7 : name;
      const s = ctx.createBufferSource(), g = ctx.createGain();
      s.buffer = cache[key] ??= buffer(EFFECTS[name](step));
      g.gain.value = .68;
      s.connect(g).connect(ctx.destination);
      s.start();
    },
    async music(on) {
      wantMusic = on;
      if (!ctx) return;
      if (on && !musicGain && !loading) {
        loading = true;
        const v = await song(), s = ctx.createBufferSource();
        musicGain = ctx.createGain();
        musicGain.gain.value = 0;
        s.buffer = buffer(v);
        s.loop = true;
        s.connect(musicGain).connect(ctx.destination);
        s.start();
      }
      if (musicGain) musicGain.gain.setTargetAtTime(wantMusic ? .38 : 0, ctx.currentTime, .15);
    },
    pause(hidden) { if (ctx) (hidden ? ctx.suspend() : ctx.resume()).catch(() => {}); }
  };
  root.SoundsInternals = { EFFECTS, song, RATE };
})(typeof window === 'undefined' ? globalThis : window);
