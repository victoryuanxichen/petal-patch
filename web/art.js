// All pictures are drawn in code, matching src/art.cpp.
(root => {
  const DAY = {
    leaf: ['#86c558', '#529a3f'], sprig: '#a9db78', vein: '#6fb04c', soil: '#fbf6e4', edge: '#ddd9b4', hit: '#ffc9be',
    numbers: ['#7a6a1e', '#23794a', '#c74a22', '#7b4fb0', '#b23a6b', '#2571a0', '#4a4a3a', '#76674e'],
    sky: ['#cfeaf5', '#f4f8dc'], sun: '#fff3b8', hills: ['#c4e2a6', '#a3d07f', '#7fbb5c'], lawn: '#5fa246'
  };
  const NIGHT = {
    leaf: ['#3f7a4a', '#2a5a38'], sprig: '#5b9c5e', vein: '#356940', soil: '#1e2e25', edge: '#33493a', hit: '#7a4038',
    numbers: ['#e8d27a', '#7fdba0', '#ffa27f', '#cbadf7', '#f796be', '#8ccbf2', '#e8e8dc', '#bdb09a'],
    sky: ['#14283a', '#1f4242'], sun: '#eef0d2', hills: ['#23483d', '#1d3e33', '#18342a'], lawn: '#132a21'
  };

  const shade = (hex, by) => '#' + [1, 3, 5].map(i => Math.min(255, Math.max(0, parseInt(hex.slice(i, i + 2), 16) + by)).toString(16).padStart(2, '0')).join('');

  function leaf(g, x, y, len, deg, fill, vein) {
    g.save();
    g.translate(x, y);
    g.rotate(deg * Math.PI / 180);
    g.beginPath();
    g.moveTo(0, 0);
    g.bezierCurveTo(len * .25, -len * .42, len * .75, -len * .32, len, 0);
    g.bezierCurveTo(len * .75, len * .32, len * .25, len * .42, 0, 0);
    g.fillStyle = fill;
    g.fill();
    g.strokeStyle = vein;
    g.lineWidth = len * .07;
    g.beginPath();
    g.moveTo(len * .08, 0);
    g.lineTo(len * .8, 0);
    g.stroke();
    g.restore();
  }

  function tile(g, s, r, fill) {
    const m = Math.max(.5, s * .03);
    g.beginPath();
    g.roundRect(m, m, s - 2 * m, s - 2 * m, r);
    g.fillStyle = fill;
    g.fill();
  }

  const SPRIGS = [[[.24, .44, -38], [.50, .76, -8]], [[.74, .34, 158], [.30, .80, -30]], [[.28, .26, 22], [.76, .78, 200]]];
  function hedge(g, s, t, kind, light) {
    const k = g.createLinearGradient(0, 0, 0, s);
    k.addColorStop(0, shade(t.leaf[0], light));
    k.addColorStop(1, shade(t.leaf[1], light));
    tile(g, s, s * .22, k);
    for (const [x, y, a] of SPRIGS[kind]) leaf(g, x * s, y * s, s * .3, a, shade(t.sprig, light), shade(t.vein, light));
  }

  function soil(g, s, fill, edge) {
    tile(g, s, s * .1, edge);
    const m = Math.max(.5, s * .03) + Math.max(.6, s * .02);
    g.beginPath();
    g.roundRect(m, m, s - 2 * m, s - 2 * m, s * .09);
    g.fillStyle = fill;
    g.fill();
  }

  function glyph(g, s, text, colour, size) {
    g.font = `800 ${s * size}px "Nunito", "Avenir Next", system-ui, sans-serif`;
    g.textAlign = 'center';
    const m = g.measureText(text);
    g.fillStyle = colour;
    g.fillText(text, s / 2, s / 2 + (m.actualBoundingBoxAscent - m.actualBoundingBoxDescent) / 2);
  }

  function pinwheel(g, s) {
    const cx = s * .5, cy = s * .4, r = s * .31;
    g.strokeStyle = '#7a4e28';
    g.lineWidth = Math.max(1.5, s * .07);
    g.lineCap = 'round';
    g.beginPath();
    g.moveTo(cx, cy);
    g.lineTo(cx, s * .9);
    g.stroke();
    for (let i = 0; i < 4; i++) {
      g.save();
      g.translate(cx, cy);
      g.rotate((90 * i + 12) * Math.PI / 180);
      for (const [fill, pts] of [[i % 2 ? '#ffd046' : '#f05448', [[0, -r], [r * .92, -r * .62]]], [i % 2 ? '#e2a024' : '#c03438', [[r * .92, -r * .62], [r * .56, -r * .06]]]]) {
        g.beginPath();
        g.moveTo(0, 0);
        for (const p of pts) g.lineTo(...p);
        g.fillStyle = fill;
        g.fill();
      }
      g.restore();
    }
    disc(g, cx, cy, s * .055, '#fff');
  }

  function disc(g, x, y, r, fill) { g.beginPath(); g.arc(x, y, r, 0, 7); g.fillStyle = fill; g.fill(); }
  function petals(g, c, n, turn, from, length, width, fill) {
    g.fillStyle = fill;
    for (let i = 0; i < n; i++) {
      g.save();
      g.translate(c, c);
      g.rotate((360 * i / n + turn) * Math.PI / 180);
      g.beginPath();
      g.ellipse(from + length / 2, 0, length / 2, width / 2, 0, 0, 7);
      g.fill();
      g.restore();
    }
  }
  function flower(g, s, kind) {
    const c = s / 2, green = '#5c9e48', dark = '#3e7634';
    if (kind === 0) {  // coral blossom
      for (const a of [30, 150, 270]) leaf(g, c, c, s * .44, a, green, dark);
      petals(g, c, 5, -90, s * .02, s * .36, s * .3, '#ff8070');
      petals(g, c, 5, -90, s * .06, s * .2, s * .1, '#ffb8a0');
      disc(g, c, c, s * .1, '#ffe26e');
      disc(g, c, c, s * .045, '#e8a030');
    } else if (kind === 1) {  // violet tulip
      g.strokeStyle = dark;
      g.lineWidth = Math.max(1.5, s * .06);
      g.beginPath();
      g.moveTo(c, s * .5);
      g.lineTo(c, s * .92);
      g.stroke();
      leaf(g, c, s * .9, s * .36, -36, green, dark);
      leaf(g, c, s * .9, s * .36, -144, green, dark);
      leaf(g, c, s * .62, s * .5, -122, '#8e62d6', '#8e62d6');
      leaf(g, c, s * .62, s * .5, -58, '#8e62d6', '#8e62d6');
      leaf(g, c, s * .64, s * .54, -90, '#b892f4', '#d6bcff');
    } else {  // blue star
      for (const a of [-20, 100, 220]) leaf(g, c, c, s * .45, a, green, dark);
      petals(g, c, 9, 20, s * .05, s * .36, s * .13, '#468ed6');
      petals(g, c, 9, 0, s * .04, s * .27, s * .11, '#96cef8');
      disc(g, c, c, s * .1, '#ffb03a');
      disc(g, c, c, s * .05, '#ffe08c');
    }
  }

  function cross(g, s) {
    g.strokeStyle = '#d62828';
    g.lineWidth = Math.max(2, s * .09);
    g.lineCap = 'round';
    g.beginPath();
    g.moveTo(s * .2, s * .2); g.lineTo(s * .8, s * .8);
    g.moveTo(s * .8, s * .2); g.lineTo(s * .2, s * .8);
    g.stroke();
  }

  // Every sprite at the current cell size, in device pixels.
  function sprites(px, night) {
    const t = night ? NIGHT : DAY, out = {};
    const make = (name, draw) => {
      const c = document.createElement('canvas');
      c.width = c.height = px;
      draw(c.getContext('2d'));
      out[name] = c;
    };
    for (let i = 0; i < 3; i++) {
      make('leaf' + i, g => hedge(g, px, t, i, i * 4 - 4));
      make('hot' + i, g => hedge(g, px, t, i, 22));
      make('down' + i, g => hedge(g, px, t, i, -26));
      make('flower' + i, g => flower(g, px, i));
    }
    make('soil', g => soil(g, px, t.soil, t.edge));
    make('hit', g => soil(g, px, t.hit, t.hit));
    t.numbers.forEach((c, i) => make('n' + (i + 1), g => glyph(g, px, String(i + 1), c, .66)));
    make('pin', g => pinwheel(g, px));
    make('question', g => glyph(g, px, '?', '#fffae8', .64));
    make('cross', g => cross(g, px));
    make('focus', g => {
      const w = Math.max(2, px * .09);
      g.beginPath();
      g.roundRect(w / 2, w / 2, px - w, px - w, px * .18);
      g.lineWidth = w;
      g.strokeStyle = '#ffa61a';
      g.stroke();
    });
    return out;
  }

  // The hills and flower beds behind the game.
  function scene(canvas, night) {
    const d = Math.min(2, devicePixelRatio || 1), w = innerWidth, h = innerHeight, t = night ? NIGHT : DAY, g = canvas.getContext('2d');
    canvas.width = w * d;
    canvas.height = h * d;
    g.scale(d, d);
    const sky = g.createLinearGradient(0, 0, 0, h * .7);
    sky.addColorStop(0, t.sky[0]);
    sky.addColorStop(1, t.sky[1]);
    g.fillStyle = sky;
    g.fillRect(0, 0, w, h);
    disc(g, w * .86, h * .13, Math.min(w, h) * .075, t.sun);
    if (night) for (let i = 0; i < 50; i++) disc(g, (i * 137.5) % w, (i * 61.8) % (h * .4), i % 5 ? .7 : 1.3, '#dfeee0');
    const hill = (base, amp, wave, phase, fill) => {
      g.beginPath();
      g.moveTo(0, h);
      for (let x = 0; x <= w + 8; x += 8) g.lineTo(x, h * base - Math.sin(x / wave + phase) * amp - Math.sin(x / wave * 2.3 + phase) * amp * .3);
      g.lineTo(w, h);
      g.fillStyle = fill;
      g.fill();
    };
    hill(.42, h * .06, w * .19 + 60, .6, t.hills[0]);
    hill(.55, h * .05, w * .14 + 60, 2.4, t.hills[1]);
    hill(.70, h * .04, w * .17 + 60, 4.4, t.hills[2]);
    hill(.86, h * .02, w * .2 + 60, 1.2, t.lawn);
    // Flowers grow larger towards the front; the order keeps near ones on top.
    const n = Math.round(w / 26);
    for (let i = 0; i < n; i++) {
      const depth = i / n, s = 20 + depth * 34, x = (i * 0.618034 % 1) * (w + 40) - 20, y = h * (.88 + depth * .1);
      g.save();
      g.translate(x - s / 2, y - s / 2);
      if (night) g.globalAlpha = .55;
      flower(g, s, i % 3);
      g.restore();
    }
  }
  root.Art = { sprites, scene, flower };
})(window);
