/* Eight editable portrait coats for the offline workshop (4 new flagship + 4 classic). MIT.
 * Coordinates are the usual KuroSpec part spaces. Only the paper layers are
 * painted here. The desktop rig owns the silhouette, blinks, gaze and poses.
 */
(function (global) {
  'use strict';
  const { PART_TEXTURE_SPECS } = global.KuroSpec;
  const tau = Math.PI * 2;

  // Deterministic strokes, so reopening a template never shuffles the fur.
  function nap({ctx},seed,strokes,area,field) {
    const random=()=>((seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296);
    const [x0,y0,w,h]=area;
    ctx.save();
    ctx.lineCap='round';
    for(let n=0;n<strokes;n++){
      const x=x0+random()*w,y=y0+random()*h;
      const [angle,depth]=field(x,y);
      if(depth<.05) continue;
      const a=angle+(random()-.5)*.45, length=.6+random()*2.7;
      const dx=length*Math.cos(a),dy=length*Math.sin(a);
      ctx.strokeStyle=random()>.42?'#FFFAEE':'#52424B';
      ctx.globalAlpha=depth*(.06+.15*random());
      ctx.lineWidth=.16+random()*.26;
      ctx.beginPath();ctx.moveTo(x,y);
      ctx.quadraticCurveTo(x+dx*.5,y+dy*.42,x+dx,y+dy);ctx.stroke();
    }
    ctx.restore();
  }

  // Multi-pigment directional fur engine with coat-matched highlight/shadow hairs.
  function fur({ctx}, seed, strokes, area, field) {
    const random = () => ((seed = (Math.imul(1664525, seed) + 1013904223) >>> 0) / 4294967296);
    const [x0, y0, w, h] = area;
    ctx.save();
    ctx.lineCap = 'round';
    for (let n = 0; n < strokes; n++) {
      const x = x0 + random() * w, y = y0 + random() * h;
      const info = field(x, y, random);
      if (!info || info[1] < 0.04) continue;
      const [angle, depth, lightHex, darkHex, lenScale = 1] = info;
      const a = angle + (random() - 0.5) * 0.36;
      const length = (0.72 + random() * 2.55) * lenScale;
      const dx = length * Math.cos(a), dy = length * Math.sin(a);
      const nx = -Math.sin(a) * (random() - 0.5) * 0.28;
      const ny = Math.cos(a) * (random() - 0.5) * 0.28;
      ctx.strokeStyle = random() > 0.44 ? lightHex : darkHex;
      ctx.globalAlpha = Math.min(0.46, depth * (0.07 + 0.16 * random()));
      ctx.lineWidth = 0.15 + random() * 0.25;
      ctx.beginPath();
      ctx.moveTo(x, y);
      ctx.quadraticCurveTo(x + dx * 0.52 + nx, y + dy * 0.48 + ny, x + dx, y + dy);
      ctx.stroke();
    }
    ctx.restore();
  }

  const both = draw => { draw(-1); draw(1); };
  function brush(key, draw) {
    const {width, height, x0, x1, y0, y1} = PART_TEXTURE_SPECS[key];
    const c = document.createElement('canvas');
    c.width = width; c.height = height;
    const ctx = c.getContext('2d');
    ctx.scale(width / (x1 - x0), height / (y1 - y0));
    ctx.translate(-x0, -y0);
    ctx.lineCap = ctx.lineJoin = 'round';
    const path = (color, d, w) => {
      if (w) { ctx.strokeStyle = color; ctx.lineWidth = w; ctx.stroke(new Path2D(d)); }
      else { ctx.fillStyle = color; ctx.fill(new Path2D(d)); }
    };
    const fill = color => {
      ctx.fillStyle = color; ctx.fillRect(x0, y0, x1-x0, y1-y0);
    };
    const put = (color,x,y,rx,ry=rx,a=0) => {
      ctx.fillStyle=color; ctx.beginPath(); ctx.ellipse(x,y,rx,ry,a,0,tau); ctx.fill();
    };
    const light = (color,x,y,w,h,angle=0,core=0) => {
      ctx.save(); ctx.translate(x,y); ctx.rotate(angle); ctx.scale(w,h);
      const g=ctx.createRadialGradient(0,0,core,0,0,1);
      g.addColorStop(0,color); g.addColorStop(1,color.slice(0,7)+'00');
      ctx.fillStyle=g; ctx.fillRect(-1,-1,2,2); ctx.restore();
    };
    const ramp = (ax,ay,bx,by,...stops) => {
      const g=ctx.createLinearGradient(ax,ay,bx,by);
      for (const [t,c] of stops) g.addColorStop(t,c);
      return g;
    };
    const flip = sign => ctx.setTransform(width/(x1-x0)*sign, 0, 0,
      height/(y1-y0), -x0*width/(x1-x0), -y0*height/(y1-y0));
    draw({ctx,fill,put,path,light,ramp,flip});
    return c;
  }

  // Paint only the iris. The standard eye renderer supplies the moving pupil
  // and its hunt/drag dilation in both the workshop and exported skins.
  function jewelEye({fill, put, light, ramp, path}, cfg, side) {
    const { limbal, deep, mid, glow, caustic, collarette, ringRx, ringRy } = cfg;
    fill(limbal);
    put(ramp(0, -11.4, 0, 11.4,
      [0, limbal], [0.20, deep], [0.55, mid], [0.86, glow], [1, deep]),
      0, 0, 11.55, 10.50);
    // Lower glass-marble caustic crescent bounce reflection
    light(caustic, 1.0 * side, 6.0, 9.3, 4.5, -0.05 * side, 0.10);
    light('#FFFFFF36', 0, 7.1, 6.1, 2.5, 0, 0.08);
    for (let i = 0; i < 52; i++) {
      const a = (tau * i) / 52 + side * 0.026;
      const rOut = 9.7 + Math.sin(i * 4.9) * 0.50;
      const rIn = Math.max(ringRx, ringRy) * 0.82 + 0.35;
      const ca = Math.cos(a), sa = Math.sin(a);
      const tone = i % 3 === 0 ? '#FFFFFF34' : (i % 2 === 0 ? (caustic.slice(0, 7) + '30') : '#08111B24');
      path(tone, `M${(ca * rOut * 1.07).toFixed(2)} ${(sa * rOut * 0.98).toFixed(2)} L${(ca * rIn * 1.03).toFixed(2)} ${(sa * rIn).toFixed(2)}`, 0.21);
    }
    if (collarette) {
      light(collarette, 0, -0.2, ringRx + 2.2, ringRy + 2.1, 0, 0.38);
    }
    // Upper eyelid ambient dome shadow
    path(ramp(0, -11.8, 0, -2.6, [0, '#070D1788'], [0.55, '#070D172E'], [1, '#070D1700']),
      'M-13 -12.5 H13 V-2.4 Q0 -5.6 -13 -2.4 Z');
    light('#DCEFFF3C', -2.8, -5.4, 8.0, 3.4, -0.2, 0.12);
    // Glossy primary studio catchlight at upper left + secondary sparkles
    put('#FFFDF9F8', -3.45, -3.75, 2.36, 1.88, -0.38);
    put('#FFFFFFDA', -0.60, -5.10, 0.76, 0.68);
    put('#FFFFFFC4', 4.10, 4.35, 1.02, 0.78, -0.32);
    path('#FFFFFF7E', 'M-4.7 7.50 Q-1.6 8.70 2.0 8.38', 0.46);
  }

  // Open, delicate anatomical cat ear: refined outer fur rim, spacious shell-pink inner pinna
  // reaching ~78% up the ear cup, and airy cream ear-furnishing wisps sweeping from medial edge.
  function plushEar(b, cfg) {
    const { fill, path, light, ramp } = b;
    const { tip, mid, base, pinnaDeep, pinnaLight, tuft } = cfg;
    fill(ramp(0, -98, 0, 12, [0, tip], [0.50, mid], [1, base]));
    light(tip + '78', 32, -46, 16, 44, -0.16);
    // Open inner pinna cup with natural shell-pink depth
    path(ramp(1, -80, 6, -13, [0, pinnaLight], [0.56, pinnaDeep], [1, base]),
      'M-27 -20 C-18 -56 -7 -80 1.5 -80 C10.5 -80 23 -54 29 -17 Q4 -32 -27 -20 Z');
    light('#FFF7F05C', 2, -45, 10.5, 26, 0.08);
    path(pinnaDeep + '50', 'M-5 -23 Q1 -45 4.5 -61 M6.5 -21 Q11 -39 13.5 -52', 1.0);
    // Lateral antitragus fur pocket
    path(mid + 'D8', 'M31 -15 Q27 -35 15 -51 L19 -33 L13 -39 L16 -17 Z');
    // Delicate translucent cream ear furnishings sweeping from inner margin
    path(tuft + 'C4', 'M-34 -22 Q-19 -38 -8 -57 L-14 -39 L-3 -47 Q-8 -32 -18 -16 Z');
    path('#FFFDF88A', 'M-24 -24 Q-14 -45 -9 -49 L-18 -28 M19 -22 L13 -36 L23 -24');
    fur(b, 311, 210, [-34, -84, 68, 72], (x, y) => {
      const isTuft = x < 2 && y > -60 && y < -13;
      return [isTuft ? -0.44 : -Math.PI * 0.5 + x * 0.01, isTuft ? 0.52 : 0.30, tuft, tip, 1.06];
    });
  }

  // Eye-liner spectacles framing the outer/lower eye perimeter while keeping closed upper eyelids natural!
  function eyeSpectacles(b, linerHex, upperLidHex) {
    const { light } = b;
    both(s => {
      light(linerHex, s * 17.0, 2.2, 15.2, 11.2, s * 0.06, 0.35);
      light(linerHex, s * 8.2, -2.5, 6.2, 8.5, -s * 0.15, 0.2);
      light(upperLidHex, s * 17.4, -6.2, 12.6, 7.6, s * 0.05, 0.25);
    });
  }

  // Soft feathery V-tufts for chest ruff (organic longhair fluff, never rigid horizontal lines!)
  function chestFluffTufts(b, shadowHex, snowHex, rows) {
    const { path } = b;
    for (const [y, spread, drop] of rows) {
      path(shadowHex,
        `M${-spread} ${y} Q${-spread * 0.58} ${y + drop * 0.5} ${-spread * 0.35} ${y + drop * 0.85} L${-spread * 0.22} ${y + drop * 0.42} Q0 ${y + drop * 1.05} 0 ${y + drop * 1.12} Q0 ${y + drop * 1.05} ${spread * 0.22} ${y + drop * 0.42} L${spread * 0.35} ${y + drop * 0.85} Q${spread * 0.58} ${y + drop * 0.5} ${spread} ${y} Q0 ${y + drop * 0.38} ${-spread} ${y} Z`);
      path(snowHex,
        `M${-spread + 2} ${y - 1.4} Q${-spread * 0.45} ${y + drop * 0.55} 0 ${y + drop * 0.92} Q${spread * 0.45} ${y + drop * 0.55} ${spread - 2} ${y - 1.4} Q0 ${y + drop * 0.22} ${-spread + 2} ${y - 1.4} Z`);
    }
  }

  function babyMuzzle(b, dotColor, padMilk, noseGlow) {
    const { light, put, path } = b;
    if (noseGlow) light(noseGlow, 0, 8.2, 5.8, 3.8, 0, 0.15);
    both(s => {
      light(padMilk, s * 8.2, 11.6, 10.8, 7.2, s * 0.11, 0.28);
      for (const [x, y, r] of [[6.4, 9.6, 0.40], [9.3, 9.3, 0.42], [12.0, 9.8, 0.36], [7.6, 11.8, 0.41], [10.6, 11.7, 0.38]]) {
        put(dotColor, s * x, y, r, r * 0.82);
      }
    });
    path('#9E887926', 'M-14.2 15.8 Q-7.8 18.2 -1.4 14.8 M1.4 14.8 Q7.8 18.2 14.2 15.8', 0.74);
    light('#FFFFFFF2', 0, 20.8, 17, 8.8, 0, 0.28);
  }

  // ============================================================================
  // 1. 霜糖 — 幼年蓝金渐层英短奶团 (Blue-Golden Shaded Baby British Shorthair)
  // ============================================================================
  function frostingFace(b) {
    const { fill, light, path, ramp, flip } = b;
    // Soft British Shorthair Blue-Golden Shaded vertical base:
    // misty powder-slate crown -> creamy champagne-apricot mid -> porcelain-milk lower jaw ruff
    fill(ramp(0, -50, 0, 38,
      [0.00, '#8A95A5'],
      [0.27, '#AEB5BF'],
      [0.50, '#E9D6B8'],
      [0.73, '#F6EAD7'],
      [0.88, '#FCF8F1'],
      [1.00, '#FCF9F4']));

    // Misty blue-silver crown tipping dipping softly toward the upper brow bridge
    light('#7B8799AC', 0, -35, 34, 21, 0, 0.15);
    light('#939DAA78', 0, -18, 16, 14, 0, 0.10);
    both(s => light('#909AA966', s * 25, -27, 20, 16, s * 0.18));

    // Warm toasted champagne-apricot golden undercoat blooming across temples & chubby baby cheeks
    both(s => {
      light('#EBD1A9CA', s * 28.5, -3.5, 21, 18, s * 0.12, 0.15);
      light('#F3DFC2BA', s * 19.5, -14, 13, 11, s * 0.32);
      light('#9BA4B13A', s * 44, -3, 12, 18, s * 0.18);
      light('#E6DDD354', s * 46, 18, 16, 15);
    });

    // Continuous snowy baby ruff across lower cheeks & chin (zero-seam 3D head-turn guarantee)
    light('#FCF9F3FA', 0, 25.5, 34, 16, 0, 0.44);
    both(s => light('#FAF2E5EE', s * 25, 21.5, 19, 13, -s * 0.14, 0.22));

    // Crisp cream-white lower/inner eye-liner spectacles + natural champagne-oat upper eyelids
    eyeSpectacles(b, '#FFFDF9F4', '#E3CFB5D8');
    // Pale milk nose-bridge highlight above rosy terracotta nose
    light('#FFFDF9EE', 0, 2.5, 5.8, 9.6, 0, 0.24);

    // Whisper-soft baby silver-blue forehead wisps (feathery & subtle, never wide cartoon stripes)
    both(s => {
      flip(s);
      path(ramp(0, -38, 0, -10, [0, '#6F7B8D3A'], [0.65, '#7D889924'], [1, '#7D889900']),
        'M3.4 -37 Q4.8 -23 2.4 -10.5 Q7.2 -17.5 6.8 -34 Z M10.6 -36 Q13.8 -23.5 9.8 -13.5 Q15.8 -20 15.8 -34.5 Z M18.8 -32.5 Q22.2 -23 18.4 -16 Q24.2 -20.5 23.8 -30.5 Z');
      path('#FFF8EA7A', 'M6.8 -28 Q8.0 -19 6.2 -11.5 Q9.8 -17.5 9.4 -27 Z');
      path('#A6927E22', 'M29 -0.5 Q37 -4 44 -7.5 Q38 -1 29 1.6 Z M30 5.5 Q38 4 43.5 2.2 Q38.5 6.6 30 7.0 Z');
    });
    flip(1);

    // 3,400 multi-pigment baby fur wisps: misty silver-blue crown, champagne-gold cheeks, snowy milk ruff
    fur(b, 2026, 3400, [-54, -46, 108, 84], (x, y) => {
      const ax = Math.abs(x);
      if (Math.hypot(ax - 17.2, y + 2.0) < 12.2) return null;
      const a = y < -8 ? (-Math.PI * 0.5 + 0.80 * Math.tanh(x / 17)) : Math.atan2(y * 0.56 + 4, x * 1.05);
      if (y < -15 || (ax < 13 && y < -7)) {
        return [a, 0.72, '#F2F5F9', '#717D90', 0.96];
      } else if (y < 10 && ax > 11) {
        return [a, 0.60, '#FFF9EE', '#C8A575', 0.92];
      }
      return [a, 0.40, '#FFFFFF', '#DFD2C0', 0.86];
    });

    babyMuzzle(b, '#8F7A6D64', '#FFFFFFF8', '#D48A8442');
  }

  // ============================================================================
  // 2. 海盐奶盖 · 海双布偶 — 正八字开脸 · 冰川琉璃蓝瞳 (Seal Bicolor Ragdoll)
  // ============================================================================
  function ragdoll2Face(b) {
    const { fill, light, path, ramp, flip } = b;
    fill(ramp(0, -48, 0, 26,
      [0.00, '#442E25'],
      [0.36, '#66493B'],
      [0.68, '#977663'],
      [1.00, '#FCF8F2']));

    both(s => {
      light('#3B271F8C', s * 22, -15, 21, 21, s * 0.14);
      light('#8E6D5A78', s * 37, -2, 16, 19);
    });

    // Caramel-latte soft transition halo bordering the inverted-V blaze
    path('#A6836E7A',
      'M0 -23 C5.5 -14 10 -4 17 2.2 C25 8 36 8 58 6 L64 56 L-64 56 L-58 6 C-36 8 -25 8 -17 2.2 C-10 -4 -5.5 -14 0 -23 Z');

    // Symmetrical inverted-V porcelain-cream blaze ("甜美正八字奶白开脸")
    path(ramp(0, -21, 0, 34, [0, '#FBF4EA'], [0.35, '#FDF9F4'], [1, '#FCF8F2']),
      'M0 -20.5 C3.6 -13 6.8 -4.5 13.8 2.2 C21.8 8.6 34.5 8.4 58 6.8 L64 56 L-64 56 L-58 6.8 C-34.5 8.4 -21.8 8.6 -13.8 2.2 C-6.8 -4.5 -3.6 -13 0 -20.5 Z');
    light('#FFFDF9F4', 0, 15, 38, 24, 0, 0.50);
    light('#FCF5EBD8', 0, -2.5, 6.4, 15, 0, 0.22);

    both(s => {
      light('#F2A8B038', s * 23.5, 9.8, 9.8, 5.2, s * 0.08);
      light('#593E32B8', s * 17.8, -6.5, 11.8, 7.2);
      flip(s);
      path('#6E50404E', 'M3.0 -15.5 Q6.4 -10.5 8.2 -5 Q4.4 -9 2.2 -13 Z M8.6 -3.5 Q13.8 1.2 19 4.2 Q12.4 2.4 7.8 -1.2 Z M19.5 5 Q27.5 7.6 36.5 7.2 Q27.5 9.2 19 6.6 Z');
    });
    flip(1);

    fur(b, 4102, 2900, [-54, -46, 108, 84], (x, y) => {
      const ax = Math.abs(x);
      if (Math.hypot(ax - 17.2, y + 2.0) < 12.2) return null;
      const inBlaze = y > -19.5 && ax < (y + 21) * 0.88 + (y > 2 ? (y - 2) * 2.5 : 0);
      const a = y < -8 ? (-Math.PI * 0.5 + 0.72 * Math.tanh(x / 18)) : Math.atan2(y * 0.52 + 5, x);
      return inBlaze
        ? [a, 0.42, '#FFFFFF', '#E2D6C9', 1.14]
        : [a, 0.66, '#B89783', '#38241C', 1.12];
    });

    babyMuzzle(b, '#B58B8550', '#FFFFFFF8', '#EA9CA54A');
  }

  // ============================================================================
  // 3. 绯月 · 阿比西尼亚 — 暖杏红棕 · 鎏金橄榄翠瞳 (Sorrel / Ruddy Ticked Abyssinian)
  // ============================================================================
  function abyss2Face(b) {
    const { fill, light, path, ramp, flip } = b;
    fill(ramp(0, -48, 0, 38,
      [0.00, '#923B1A'],
      [0.28, '#BE5A29'],
      [0.56, '#E48F4E'],
      [0.82, '#F4C086'],
      [1.00, '#FAE4C4']));

    light('#7C2D129E', 0, -34, 30, 20, 0, 0.16);
    light('#CA622F80', 0, -1.5, 6.8, 12.5, 0, 0.2);
    both(s => {
      light('#F6BA78B8', s * 27, -2, 19, 18, s * 0.15);
      light('#B54F2352', s * 42, -8, 13, 20, s * 0.2);
    });

    light('#FCEAD0EE', 0, 24.5, 28, 15, 0, 0.36);
    both(s => light('#F3BE85DA', s * 28, 20, 18, 13));

    eyeSpectacles(b, '#FFF5E4EA', '#CE6B34E6');

    both(s => {
      flip(s);
      path('#63241076',
        'M28.2 -3.0 Q34.6 -6.2 39.2 -9.2 Q35.0 -3.4 28.5 -0.8 Z M4.2 -37 Q6.2 -23 3.4 -11.5 Q8.6 -18.5 8.0 -35 Z M12.5 -35.5 Q15.8 -23.5 11.6 -14 Q18.2 -20.5 17.8 -34.5 Z');
      path('#7E301754', 'M27.2 4.5 Q35 3.5 40.8 0.8 Q35.8 6.0 27.5 6.4 Z');
    });
    flip(1);

    fur(b, 6309, 3000, [-52, -46, 104, 82], (x, y) => {
      const ax = Math.abs(x);
      if (Math.hypot(ax - 17.2, y + 2.0) < 12.2) return null;
      const a = y < -8 ? (-Math.PI * 0.5 + 0.84 * Math.tanh(x / 15)) : Math.atan2(y * 0.62 + 3, x);
      return y < 10
        ? [a, 0.72, '#FFD89E', '#70270F', 0.90]
        : [a, 0.44, '#FFF5E4', '#CA743D', 0.85];
    });

    babyMuzzle(b, '#91482C60', '#FFF7E8F4', '#D46B5342');
  }

  // ============================================================================
  // 4. 雾樱 · 淡彩三花 — 雾蓝蜜杏 · 蜜茶琥珀瞳 (Japanese Pastel Dilute Calico)
  // ============================================================================
  function sakura2Face(b) {
    const { fill, light, path, ramp } = b;
    fill(ramp(0, -46, 0, 38, [0, '#F8F2EA'], [0.55, '#FBF7F1'], [1, '#FCF8F2']));

    // Left brow & outer temple watercolor patch: dusty Morandi lavender-slate blue
    path(ramp(-36, -46, -6, 6, [0, '#747F96'], [0.60, '#939EB3'], [1, '#B8C1D100']),
      'M-58 -52 L-1.5 -52 C-2.2 -33 -5.2 -20 -12.5 -13.2 C-20.5 -6 -27.5 -9.5 -32.5 -1.5 C-36.5 4.2 -46 5.2 -58 3.5 Z');
    light('#6E7990CA', -26, -26, 25, 19, -0.22, 0.18);
    path('#5E687E4E', 'M-13.5 -39 Q-15.5 -25 -11.8 -15 Q-18.5 -22 -18.5 -37 Z M-24.5 -36 Q-27.5 -24 -22.5 -15.5 Q-30.5 -21.5 -29.5 -34 Z');

    // Right brow & outer temple watercolor patch: soft honey-peach apricot
    path(ramp(36, -46, 8, 6, [0, '#DF9966'], [0.60, '#EEB88C'], [1, '#F7D8BB00']),
      'M58 -52 L6.5 -52 C8.2 -34 11.8 -21.5 18.8 -14.5 C26.5 -7.5 32.5 -9.5 37.5 -2 C41.5 3.8 49.5 4.5 58 2.5 Z');
    light('#DC9460C2', 28, -25, 23, 18, 0.24, 0.18);
    path('#C278464A', 'M16.5 -37 Q18.5 -25 15 -15.5 Q21.5 -21.5 21 -35 Z M27.5 -34 Q30.5 -23 26 -15.5 Q33.5 -21 32.5 -32 Z');

    light('#949FB3CC', -18.5, -6.5, 11.5, 7.0);
    light('#ECBA90C8', 19.5, -6.5, 11.5, 7.0);
    both(s => {
      light('#FFFDF9E6', s * 17.0, 2.5, 14.5, 10.5, 0, 0.35);
      light('#F4A6A842', s * 25.5, 9.2, 10.5, 5.5, s * 0.08);
    });
    light('#FCF9F4FA', 0, 24, 39, 16, 0, 0.52);

    fur(b, 8817, 2800, [-54, -46, 108, 84], (x, y) => {
      const ax = Math.abs(x);
      if (Math.hypot(ax - 17.2, y + 2.0) < 12.2) return null;
      const a = y < -8 ? (-Math.PI * 0.5 + 0.78 * Math.tanh(x / 17)) : Math.atan2(y * 0.55 + 4, x);
      if (x < -3 && y < 3) return [a, 0.64, '#EEF2F8', '#646F85', 1.0];
      if (x > 6 && y < 2) return [a, 0.62, '#FFF6EC', '#C87E4B', 1.0];
      return [a, 0.36, '#FFFFFF', '#E3D8CC', 0.92];
    });

    babyMuzzle(b, '#B58D864E', '#FFFFFFF8', '#EA9CA244');
  }

  // ============================================================================
  // Classic 4 designs from Rev 65 (preserved intact)
  // ============================================================================
  function eye({fill,put,light,ramp,path}, colors, seed) {
    const [rim,shadow,mid,base,glint]=colors;
    fill(rim);
    put(ramp(0,-11,0,11,[0,rim],[.24,shadow],[.65,mid],[.88,base],[1,shadow]),0,0,11.25,10.15);
    light(glint,1.4,6,9.7,4.4,-.04,.1);
    for(let i=0;i<40;i++) {
      const a=tau*i/40+seed*.035;
      const r=8.7+Math.sin(i*5.2)*.6;
      const x=Math.cos(a), y=Math.sin(a);
      path(i%3===0?'#FFFFFF35':'#0C192520','M'+(x*r*1.14)+' '+(y*r)+' L'+(x*6.4)+' '+(y*6.7),.24);
    }
    light('#BCDFFF42',-3,-5.9,9,4,-.22,.15);
    put('#FFFDF6F2',-3.9,-4.45,1.95,1.63,-.4);
    put('#FFFFFFD0',-.72,-5.3,.71);
    put('#FFFFFF95',-6.6,-2.5,.44);
    put('#FFFFFFB8',4.65,4.75,.89,.69,-.34);
    path('#FFFFFF87','M-5.6 7.1 Q-3.4 8.35 -1.1 8.25',.48);
  }

  function ear({fill,path,light,ramp}, outside, edge, inside) {
    fill(ramp(0,-96,0,-20,[0,edge],[.54,outside],[1,outside]));
    path(ramp(2,-87,8,-13,[0,inside],[1,edge]),
      'M-30 -23 Q-6 -87 1 -81 Q12 -89 33 -18 Q7 -36 -30 -23');
    light('#FFF7DD54',-18,-48,12,37,.3);
    path(edge+'B3','M-35 -26 Q-19 -41 -10 -61 L-14 -42 L-3 -51 Q-7 -35 -17 -16 Z');
    path(outside+'DA','M31 -16 Q29 -36 13 -55 L18 -34 L11 -41 L14 -19 Z');
    path('#FFF9EB7E','M-23 -27 Q-14 -50 -9 -52 L-18 -30 M20 -24 L13 -39 L24 -26');
  }

  function muzzle(b, dot, milk, r) {
    const {light,put}=b;
    both(s=>{
      light(milk,s*6.6,11.4,10,7.7,s*.1,.28);
      for(const [x,y] of [[6.7,9.1],[9.4,8.8],[8.2,11.2]]) put(dot,s*x,y,.51,.41);
    });
    light('#FFFFFF38',0,18.5,7,r);
  }

  function andyFace(b) {
    const {fill,light,path,ramp,flip}=b;
    fill(ramp(0,-34,0,28,[0,'#9097A0'],[.29,'#BEC0BD'],[.52,'#E4D7C0'],[.77,'#F4E8D2'],[1,'#FFFAEE']));
    light('#747B878A',0,-28,27,31,0,.15);
    light('#FBEDD8C0',1,-11,7,20,-.06);
    light('#FAF6EDA4',0,1,7,10);
    light('#CEB69C66',0,14,19,5,0,.1);
    both(s=>{
      flip(s);
      light('#EBC892B0',30,-8,20,29,.1);
      light('#F6E5C8',18,-15,12,16,.65);
      light('#82848D92',40,9,17,30,.32);
      light('#FFFCF4',15,10,21,11,-.23,.38);
      light('#FFFBEFE6',6,6,8,19,.4);
      path(ramp(0,-31,0,-5,[0,'#7379825C'],[.68,'#69728037'],[1,'#747B8900']),
        'M4 -40 Q5 -21 2 -8 Q12 -15 10 -33 Z M13 -39 Q18 -29 9 -15 Q22 -23 22 -39 Z');
      path('#FFF5DDBA','M5 -6 Q6 -15 16 -21 Q11 -16 13 -10 Z');
      path('#8979663D','M24 0 Q34 -6 45 -11 Q37 -4 24 3 M28 6 Q40 2 45 -1 Q37 6 28 7');
      path('#B4997C50','M23 8 Q35 7 42 6 Q40 10 28 10');
      light('#B49B804D',30,14,10,7,-.4);
    });
    flip(1);
    nap(b,79,2550,[-46,-32,92,64],(x,y)=>{
      const width=Math.abs(x), brow=y<0;
      const a=brow?(-Math.PI*.5+.83*Math.tanh(x/15)):Math.atan2(y*.65,x);
      return [a,Math.min(.83,Math.max(0,(-y-4)/16,(width-15)/20))];
    });
    light('#C3977663',0,12.8,18,5.6,.05,.1);
    light('#A9795A5A',0,14,6,2.5);
    muzzle(b,'#98796999','#FFFDF4',3);
  }

  function calicoFace(b) {
    const {fill,light,path,ramp,put}=b;
    fill(ramp(-10,-24,6,25,[0,'#292A39'],[.62,'#4E4451'],[1,'#383342']));
    path(ramp(20,-24,22,15,[0,'#B55832'],[.54,'#E58443'],[1,'#F9B565']),
      'M-9 -50 L60 -50 L60 39 L2 39 Q-8 17 0 2 C6 -7 -5 -9 -2 -15 C-1 -21 -11 -30 -9 -50');
    path('#9B482DC0','M6 -40 Q16 -21 7 -12 Q11 -25 1 -36 Z M21 -32 Q24 -24 18 -18 Q19 -24 14 -36 Z M27 4 Q38 0 56 -13 L52 -4 Q38 4 27 4');
    path('#D48145','M-36 -30 Q-12 -28 -14 -20 Q-15 -16 -23 -16 Q-34 -15 -36 -30');
    put('#F6BF77',-28,-15,2.4,1.6,-.35);
    path('#221F3190','M-47 -9 Q-35 -8 -27 -2 Q-37 -5 -47 -4 Z M-49 0 Q-33 -1 -28 4 L-49 3Z');
    path('#FFF4DA','M-70 14 C-52 -3 -39 9 -29 10 C-9 12 -7 5 -6 -6 Q-3 -17 -5 -22 Q1 -16 3 -6 Q4 4 18 8 C26 9 30 14 49 9 L64 54 L-65 54 Z');
    light('#F6A86A9A',-24,16,9,6,-.1,.42);
    put('#33313E',12.5,13,1.5,1.35,-.23);
    light('#EDC2854D',-22,-22,21,11,-.12);
    light('#FFE3B756',29,-9,13,13);
    light('#CF765339',11,17,12,4,-.09);
    nap(b,11,900,[-40,-28,80,34],(x,y)=>[Math.atan2(y-9,x),.54]);
    muzzle(b,'#AF6D535A','#FFFFF3AE',4);
  }

  function snowFace(b) {
    const {fill,light,path,ramp,flip}=b;
    fill(ramp(3,-33,0,27,[0,'#978779'],[.44,'#CFBFA5'],[.68,'#EDE2CA'],[1,'#FFFAEE']));
    light('#FFF5D4DE',0,3,7,19,0,.25);
    both(s=>{
      flip(s);
      path('#756252','M1 -39 Q1 -26 5 -13 Q8 -22 6 -26 Q11 -21 10 -16 Q16 -24 16 -38 L11 -37 L10 -28 Q6 -32 6 -40 Z M24 -36 C24 -25 27 -18 20 -15 Q22 -24 16 -35');
      path('#5B5149DC','M21 3 C31 2 37 -10 52 -8 Q40 -4 34 2 Q30 5 21 3 M29 8 Q34 6 49 3 Q40 9 29 10 M32 14 L44 12 Q40 16 32 16');
      light('#FFFBEE',16,-12,13,4,-.23,.25);
      light('#FFFFF3',15,10,18,7,.15,.52);
      path('#73595099','M8 5 Q7 11 13 14 Q7 13 6 8 Z');
    });
    flip(1);
    nap(b,76,850,[-44,-31,88,45],(x,y)=>[Math.atan2(y-4,x),.58]);
    muzzle(b,'#604639B5','#FFFEF5EF',5);
  }

  function smokeFace(b) {
    const {fill,light,path,ramp,flip}=b;
    fill(ramp(0,-33,0,33,[0,'#434358'],[.4,'#272738'],[.75,'#212332'],[1,'#3D3C50']));
    light('#A7A1C12E',-16,-24,29,12,-.3);
    light('#0D0E1ED1',0,-10,13,27);
    both(s=>{
      flip(s);
      light('#706E958D',32,10,11,24,.83);
      path('#9F96AB55','M27 11 Q36 9 46 2 Q41 9 27 11 M30 15 Q38 13 43 9 Q39 14 30 15');
      light('#716A7F65',20,-14,6,2,-.15);
    });
    flip(1);
    nap(b,96,1100,[-42,-30,84,46],(x,y)=>[Math.atan2(y-2,x),.34]);
    muzzle(b,'#AC92AE87','#A298B43B',4);
  }

  function rosette(b,x,y,w,h,a) {
    const {ctx,path}=b;
    ctx.save(); ctx.translate(x,y); ctx.rotate(a); ctx.scale(w,h);
    path('#746052','M-.25 -1 C.78 -1.3 1.3 .13 .65 .71 L.26 .32 Q.37 -.5 -.22 -.36 Z M-.94 .49 Q-1.42 -.3 -.61 -.93 Q-.78 .28 .1 .7 Q-.66 1.08 -.94 .49');
    path('#AD8B6D96','M-.66 -.28 Q.6 -.98 .56 .24 Q-.18 1 -.66 -.28');
    path('#584742','M-.36 .94 Q.21 .38 .52 .85 Q.08 1.27 -.36 .94');ctx.restore();
  }

  function coat(b,kind) {
    const {fill,path,light,ramp,flip}=b;
    if (kind === 'frosting') {
      fill(ramp(0, -112, 0, 22,
        [0.00, '#F2E7D6'],
        [0.28, '#DDD3C6'],
        [0.64, '#A9B1BD'],
        [1.00, '#8691A2']));
      both(s => {
        light('#7B8697C2', s * 48, -12, 24, 52, s * 0.06, 0.22);
        light('#EAD0A8BC', s * 26, -28, 17, 56, -s * 0.06, 0.16);
      });
      light('#FCF9F3FA', 0, -82, 44, 34, 0, 0.46);
      light('#FCF8F2F6', 0, -28, 28, 68, 0, 0.58);
      // Organic feathery V-shaped baby chest fluff tufts
      chestFluffTufts(b, '#D7C7B242', '#FFFFFFCC', [[-67, 23, 6.5], [-54, 19, 5.8], [-42, 15, 4.8]]);
      fur(b, 2680, 2400, [-56, -96, 112, 116], (x, y) => {
        const ax = Math.abs(x);
        const a = Math.atan2(38 - y * 0.35, x * 1.15) * 0.55 + Math.PI * 0.5 * 0.45;
        if (ax < 21) return [Math.PI * 0.5 + x * 0.014, 0.42, '#FFFFFF', '#DED0BD', 1.08];
        if (ax < 35) return [a, 0.56, '#FFF8EC', '#C8A575', 1.0];
        return [a, 0.68, '#ECF1F7', '#6E798B', 1.0];
      });
    } else if (kind === 'ragdoll2') {
      fill('#FCF8F2');
      both(s => {
        path(ramp(s * 66, -42, s * 22, 18, [0, '#523A2F'], [0.55, '#7A5B4B'], [1, '#B08F7B00']),
          `M${s * 72} -54 C${s * 42} -48 ${s * 32} -28 ${s * 30} 24 L${s * 72} 24 Z`);
        light('#543B30C2', s * 54, -8, 22, 42, s * 0.08, 0.24);
      });
      light('#FCF9F4FF', 0, -76, 52, 38, 0, 0.56);
      chestFluffTufts(b, '#E0D4C84A', '#FFFFFFD8', [[-63, 27, 7.2], [-49, 21, 6.0]]);
      fur(b, 4280, 2200, [-58, -92, 116, 112], (x, y) => {
        const ax = Math.abs(x);
        const inSaddle = y > -48 && ax > 31;
        const a = Math.PI * 0.5 + x * 0.01;
        return inSaddle
          ? [a, 0.64, '#C2A18D', '#3E2920', 1.15]
          : [a, 0.40, '#FFFFFF', '#E2D6C8', 1.14];
      });
    } else if (kind === 'abyss2') {
      fill(ramp(0, -110, 0, 22,
        [0.00, '#F6CFA0'],
        [0.34, '#E89D5C'],
        [0.72, '#CE6F36'],
        [1.00, '#AD4D21']));
      both(s => light('#8F3717BE', s * 48, -14, 21, 56, s * 0.05, 0.2));
      light('#FCE8CBEB', 0, -84, 34, 28, 0, 0.38);
      light('#F9D6A7D8', 0, -32, 22, 64, 0, 0.42);
      fur(b, 6490, 2400, [-52, -96, 104, 116], (x) => {
        const ax = Math.abs(x);
        return [Math.PI * 0.5 + x * 0.009, ax > 22 ? 0.72 : 0.46, '#FFD89E', '#752910', 0.92];
      });
    } else if (kind === 'sakura2') {
      fill('#FCF8F2');
      path(ramp(-64, -46, -18, 20, [0, '#788399'], [0.62, '#99A3B6'], [1, '#B9C1D000']),
        'M-72 -50 C-44 -48 -28 -30 -31 -6 C-34 10 -24 18 -26 26 L-72 26 Z');
      path(ramp(64, -48, 20, 12, [0, '#E19C69'], [0.64, '#F0BE94'], [1, '#FADBC000']),
        'M72 -52 C42 -48 29 -30 33 -10 C36 6 44 14 72 10 Z');
      light('#7D889EC8', 49, 10, 18, 17, -0.25, 0.25);
      light('#FCF9F4FF', 0, -78, 52, 36, 0, 0.56);
      chestFluffTufts(b, '#E3D8CC46', '#FFFFFFD8', [[-61, 23, 6.2]]);
      fur(b, 8920, 2100, [-58, -90, 116, 112], (x, y) => {
        const a = Math.PI * 0.5 + x * 0.01;
        if (x < -28 && y > -48) return [a, 0.62, '#EEF2F8', '#657086', 1.0];
        if (x > 29 && y > -50 && y < 6) return [a, 0.60, '#FFF6EC', '#C87F4D', 1.0];
        return [a, 0.35, '#FFFFFF', '#E4D9CD', 1.0];
      });
    } else if(kind==='andy') {
      fill(ramp(-12,-102,14,16,[0,'#DFD4BC'],[.57,'#B3B3AE'],[1,'#828897']));
      both(s=>light('#F0D29CB4',s*26,-37,16,53,s*-.08));
      light('#FFFBEE',0,-49,32,75,0,.69);
      light('#FFFCEF',0,-78,43,23,0,.3);
      both(s=>{
        flip(s);
        path('#FDF6E6B8','M2 -41 Q29 -56 34 -68 Q32 -58 24 -50 L30 -55 Q22 -42 2 -41Z');
        path('#54566E42','M36 -39 Q50 -51 59 -50 L54 -44 Q48 -47 36 -39 M35 -32 Q45 -38 53 -37 L51 -32 Z');
      });
      flip(1);
      light('#B9A79580',0,-69,33,8,.02);
      light('#CCB69F6C',1,-62,25,4,.06);
      nap(b,680,1760,[-50,-78,100,82],(x,y)=>[Math.atan2(42-y,x*1.1),.47]);
    } else if(kind==='calico') {
      fill('#FFF3DE');
      path('#3C3642','M-60 -111 Q-5 -77 -29 -54 C-42 -32 -9 -25 -11 16 L-69 28 Z');
      path('#D5783A','M60 -99 Q20 -103 28 -64 C40 -43 26 -43 28 -22 Q31 -2 58 -11Z');
      path('#373441','M65 -71 Q27 -54 34 -35 Q43 -24 44 -6 L63 -7Z');
      light('#DE783B87',-14,-10,8,15,-.62,.75);
      light('#E5A16E70',-22,-24,5.2,6,-.55,.56);
      light('#8F748736',-38,-36,13,50,.15);
      light('#C4795A50',-3,-68,32,8);
      light('#F2C3844A',-2,-53,19,5);
      path('#AE4D2C','M47 -57 Q36 -61 34 -66 L52 -64 M50 -71 Q35 -76 31 -72 Q35 -70 52 -67');
    } else if(kind==='snow') {
      fill(ramp(0,-84,0,16,[0,'#E8DCC3'],[1,'#C7B192']));
      light('#FFFBEC',0,-48,30,67,0,.57);
      light('#8A715457',0,-69,35,7);
      path('#A2876280','M-13 -62 Q0 -52 13 -62 Q0 -49 -13 -62 M-10 -53 Q0 -47 10 -53 Q0 -44 -10 -53');
      both(s=>{
        flip(s);
        for(const [i,row] of [[34,-62,6,9,-.4],[42,-46,5,7,-.52],[30,-38,5,6,.28],[42,-24,7,9,.4],[30,-13,6,6,-.28],[41,-5,6,8,.12]].entries())
          rosette(b,row[0],row[1]+(s>0?Math.sin(i*4)*4:0),row[2],row[3],row[4]);
      });
    } else {
      fill(ramp(0,-79,0,7,[0,'#20202E'],[.48,'#363548'],[1,'#171827']));
      light('#8984A845',-36,-18,16,28,-.28);
      light('#9996B853',31,-38,18,35,.36);
      light('#63698A73',0,-62,25,13);
      path('#9992A744','M-18 -48 L-1 -34 L15 -44 Q4 -34 1 -28 Q-6 -38 -18 -48');
      path('#FFF0CD','M.2 -36 Q.6 -32 2.6 -31 Q.1 -30 .1 -26 Q-.5 -30 -2.5 -31 Q-.5 -32 .2 -36');
      path(ramp(0,-65,0,-38,[0,'#C8CEDD'],[1,'#FFFAE8']),
        'M-21 -70 Q-21 -53 -2 -52 Q13 -51 20 -63 C16 -54 16 -50 8 -46 L11 -46 Q3 -42 -1 -38 Q-6 -44 -15 -47 L-11 -47 Q-24 -57 -21 -70Z');
    }
    flip(1);
  }

  function pawClefts(path, color) {
    path(color, 'M95 -4.2 Q103 -3.8 110 -3.2 M95 4.2 Q103 3.8 110 3.2', 0.82);
  }

  function limb(b, kind, side) {
    const { fill, ramp, path, light } = b;
    if (kind === 'frosting') {
      fill(ramp(0, 0, 104, 0,
        [0, '#FAF5EC00'], [0.24, '#F8F1E4'], [0.58, '#EFE2CA'], [0.84, '#FCF9F3'], [1, '#FFFDF9']));
      light('#949DA928', 54, 0, 15, 13);
      path('#88909D24', 'M46 -11 Q54 0 48 11 L52 11 Q58 0 50 -11 Z M63 -10 Q70 0 65 10 L68 10 Q73 0 66 -10 Z');
      pawClefts(path, '#CBBFB26E');
    } else if (kind === 'ragdoll2') {
      fill(ramp(0, 0, 104, 0,
        [0, '#FCF8F200'], [0.26, '#FAF4EB'], [0.56, '#EFE4D7'], [0.78, '#FCF9F4'], [1, '#FFFFFF']));
      light('#8C6B582C', 44, 3, 18, 10);
      pawClefts(path, '#D4C7BA6C');
    } else if (kind === 'abyss2') {
      fill(ramp(0, 0, 106, 0,
        [0, '#F5C99600'], [0.24, '#E89B5A'], [0.68, '#D67B3E'], [0.90, '#F3C38C'], [1, '#FAE2C2']));
      fur(b, side < 0 ? 6511 : 6529, 320, [22, -13, 76, 26], () => [0, 0.55, '#FFD79C', '#7D2E13', 0.9]);
      pawClefts(path, '#A6562B66');
    } else if (kind === 'sakura2') {
      // Porcelain-milk limbs; left foreleg carries a soft watercolor honey-peach outer half-sleeve
      fill(ramp(0, 0, 104, 0,
        [0, '#FCF8F200'], [0.25, '#FBF7F1'], [0.82, '#FCF9F4'], [1, '#FFFFFF']));
      if (side < 0) {
        path(ramp(24, -14, 72, 10, [0, '#FBF7F100'], [0.35, '#ECBA90D8'], [0.8, '#E4A373C8'], [1, '#FBF7F100']),
          'M24 -14 H70 Q76 -2 64 9 Q44 12 24 4 Z');
        fur(b, 8955, 160, [26, -13, 46, 22], () => [0, 0.48, '#FFF8F0', '#C97F4C', 0.95]);
      }
      pawClefts(path, '#D6C9BD6C');
    } else if(kind==='andy'){
      fill(ramp(0,0,100,0,[0,'#FFF7E600'],[.28,'#FFF7E6'],[.65,'#E2D6BF'],[1,'#F6ECD5']));
      light('#C2B19970',70,1,20,12);
      path('#9F94855A','M54 -11 Q67 0 60 13 L65 12 Q69 1 54 -11 M71 13 Q74 0 67 -8 Q80 -2 75 11 Z');
    }else if(kind==='calico'){
      const color=side<0?'#D77B40':'#393443';
      fill(ramp(0,0,31,0,[0,'#FFF3DE00'],[.35,'#FFF3DE'],[.83,color],[1,color]));
      if(side<0) path('#A9552D','M34 -14 Q49 1 34 14 L42 15 Q52 4 46 -15 M54 -14 L61 -14 Q64 -4 57 3 Z');
      else light('#D78449',40,7,13,11,0,.67);
      path('#FFF6E3','M'+(side<0?66:78)+' -15 q7 13 -3 30 H128 V-15 Z');
    }else if(kind==='snow'){
      fill(ramp(0,0,100,0,[0,'#FFFAED00'],[.33,'#E5D5BA'],[.76,'#E1CEAC'],[1,'#FFF8E9']));
      for(const x of [36,54,72])
        path('#796450BF','M'+x+' -14 q12 13 3 27 l7 0 q5 -14 -2 -27 Z');
    }else{
      fill(ramp(0,0,90,0,[0,'#26283900'],[.28,'#282835'],[1,'#191928']));
      path('#F1EDE0','M90 -14 Q96 -3 88 14 H129 V-14 Z');
    }
    light('#FFFFFF3D',60,-5,53,6);
  }

  function tail(b, kind) {
    const { fill, path, ramp, light } = b;
    const band=(x,w,shade)=>path(shade,'M'+x+' -11 q7 11 -1 22 h'+w+' q7 -12 0 -22Z');
    if (kind === 'frosting') {
      fill(ramp(0, 0, 108, 0,
        [0.00, '#DFD4C2'], [0.34, '#AEB5C0'], [0.74, '#838E9F'], [1.00, '#646F81']));
      for (const x of [44, 62, 79]) band(x, 5.5, '#5C677930');
      fur(b, 2790, 420, [4, -10, 106, 20], (x) => [0, 0.58, x < 45 ? '#F6ECDA' : '#DDE3EC', '#5A6577', 1.0]);
    } else if (kind === 'ragdoll2') {
      fill(ramp(0, 0, 108, 0,
        [0.00, '#967663'], [0.28, '#6B4E40'], [0.72, '#4D352A'], [1.00, '#3C271F']));
      fur(b, 4390, 460, [2, -10, 108, 20], () => [0, 0.62, '#B3927E', '#2E1D16', 1.18]);
    } else if (kind === 'abyss2') {
      fill(ramp(0, 0, 108, 0,
        [0.00, '#DC8142'], [0.62, '#BF5926'], [0.86, '#963A18'], [1.00, '#6E260E']));
      path('#7E2D1268', 'M0 -10 H114 V-2.5 H0 Z');
      fur(b, 6590, 420, [2, -10, 108, 20], () => [0, 0.64, '#F8C382', '#64210B', 0.9]);
    } else if (kind === 'sakura2') {
      fill(ramp(0, 0, 108, 0, [0, '#FAF5ED'], [0.3, '#8994A9'], [0.65, '#E5A372'], [0.9, '#FCF8F2']));
      band(24, 24, '#7E899F');
      band(56, 22, '#E29E6B');
      light('#FCF9F4F5', 100, 0, 22, 12, 0, 0.35);
      fur(b, 8990, 380, [4, -10, 106, 20], (x) => [0, 0.48, '#FFFFFF', x < 52 ? '#646F85' : '#C67E4C', 1.0]);
    } else if(kind==='andy'){
      fill(ramp(0,0,100,0,[0,'#CFC7B7'],[.62,'#989BA3'],[1,'#656B7C']));
      for(const x of [49,63,78])band(x,5,'#5E637844');
      band(91,36,'#64687A');
    } else if(kind==='calico'){
      fill('#37313D');band(29,21,'#D67939');band(69,15,'#C56332');band(87,30,'#FFF1D3');
    } else if(kind==='snow'){
      fill('#DDC7A7');
      for(const x of [11,27,43,59,75,89])band(x,x===89?31:7,'#61524D');
    } else {
      fill(ramp(0,0,98,0,[0,'#272838'],[.5,'#474960'],[1,'#191923']));
      band(94,30,'#EAE6DD');
    }
    fill(ramp(0,-8,0,8,[0,'#FFFFFF44'],[.5,'#FFFFFF00'],[1,'#17111E3C']));
  }

  const designs=[
    // --- Four jewel-iris templates ---
    { id:'frosting', name:'霜糖', tag:'蓝金渐层 · 奶团幼猫', face:frostingFace, flagship:true,
      jewel:{ limbal:'#19293A', deep:'#27445D', mid:'#4D7590', glow:'#82A9BF', caustic:'#B7DCEB', collarette:'#A8D0E03E', ringRx:5.26, ringRy:5.92 },
      earLeft:{ tip:'#98A1AE', mid:'#B5BAC2', base:'#E7D7C1', pinnaDeep:'#CC999E', pinnaLight:'#ECC7CA', tuft:'#FFFDF8' },
      earRight:{ tip:'#98A1AE', mid:'#B5BAC2', base:'#E7D7C1', pinnaDeep:'#CC999E', pinnaLight:'#ECC7CA', tuft:'#FFFDF8' },
      shape:{ build:'standard', bodyWidth:0.99, headScale:1.15, cheekFullness:1.10, neckWidth:1.05,
        earSize:0.96, earBaseWidth:1.22, earPointiness:0.76, earSpacing:1.13,
        tailThickness:1.28, tailLength:0.92, armLength:0.88, armRootY:3, armSpacing:0.96, pawStagger:0.42 },
      palette:{ body:'#F0E4D0', headBody:'#F0E4D0', belly:'#FCF9F3', legs:'#F6ECDC', paws:'#FFFDF9',
        pawPads:'#E6A3A6', nose:'#BA726E', mouth:'#745759', whiskers:'#99887D8E',
        outline:'#756E6856', crease:'#8C7E7354', tail:'#8C96A6', earOuter:'#A5ADB8', earInner:'#DBAAB0', iris:'#27445D' } },

    { id:'ragdoll2', name:'海盐奶盖 · 海双布偶', tag:'正八字开脸 · 冰川蓝瞳', face:ragdoll2Face, flagship:true,
      jewel:{ limbal:'#142E54', deep:'#22538C', mid:'#4B92D3', glow:'#8FD2F7', caustic:'#D6F6FF', collarette:'#BEEBFF48', ringRx:5.02, ringRy:5.92 },
      earLeft:{ tip:'#3E2920', mid:'#5A3F33', base:'#826251', pinnaDeep:'#C88D94', pinnaLight:'#ECBDC2', tuft:'#FFFDF9' },
      earRight:{ tip:'#3E2920', mid:'#5A3F33', base:'#826251', pinnaDeep:'#C88D94', pinnaLight:'#ECBDC2', tuft:'#FFFDF9' },
      shape:{ build:'standard', bodyWidth:1.08, headScale:1.10, cheekFullness:1.13, neckWidth:1.12,
        earSize:1.02, earBaseWidth:1.14, earPointiness:0.84, earSpacing:1.08,
        tailThickness:1.36, tailLength:1.12, armSpacing:1.02, pawStagger:0.55 },
      palette:{ body:'#FCF8F2', headBody:'#FCF8F2', belly:'#FFFFFF', legs:'#FAF4EC', paws:'#FFFFFF',
        pawPads:'#ECA6B0', nose:'#DF8B96', mouth:'#855D63', whiskers:'#A7968E88',
        outline:'#6E5A5052', crease:'#9C897E50', tail:'#543B30', earOuter:'#543B30', earInner:'#D9A1A7', iris:'#22538C' } },

    { id:'abyss2', name:'绯月 · 阿比西尼亚', tag:'暖杏红棕 · 鎏金翠瞳', face:abyss2Face, flagship:true,
      jewel:{ limbal:'#153020', deep:'#235736', mid:'#479655', glow:'#8FD16E', caustic:'#D9F9A8', collarette:'#F2BA446A', ringRx:3.42, ringRy:6.32 },
      earLeft:{ tip:'#591E0B', mid:'#9E421D', base:'#DA8346', pinnaDeep:'#C57868', pinnaLight:'#ECAE9B', tuft:'#FCE5C5' },
      earRight:{ tip:'#591E0B', mid:'#9E421D', base:'#DA8346', pinnaDeep:'#C57868', pinnaLight:'#ECAE9B', tuft:'#FCE5C5' },
      shape:{ build:'sleek', bodyWidth:0.98, headScale:1.04, cheekFullness:0.97, neckWidth:0.94,
        earSize:1.16, earBaseWidth:1.15, earPointiness:1.14, earSpacing:1.06,
        tailLength:1.18, tailThickness:0.92, armLength:1.08, armSpacing:0.98, pawStagger:0.65 },
      palette:{ body:'#DF884A', headBody:'#DF884A', belly:'#FAE3C4', legs:'#E08A4B', paws:'#FAE2C2',
        pawPads:'#CE7462', nose:'#C65D4B', mouth:'#6E3524', whiskers:'#8248309A',
        outline:'#6B2E1862', crease:'#9E4E275A', tail:'#B85223', earOuter:'#9E421D', earInner:'#D99180', iris:'#235736' } },

    { id:'sakura2', name:'雾樱 · 淡彩三花', tag:'雾蓝蜜杏 · 蜜茶琥珀瞳', face:sakura2Face, flagship:true,
      jewel:{ limbal:'#361D0E', deep:'#6C3611', mid:'#C17826', glow:'#F1B857', caustic:'#FFEDB8', collarette:'#FFD07450', ringRx:4.92, ringRy:5.78 },
      earLeft:{ tip:'#6D788E', mid:'#8B96AB', base:'#B8C1D0', pinnaDeep:'#CE9DA3', pinnaLight:'#F0C7CB', tuft:'#FFFDF9' },
      earRight:{ tip:'#CE834F', mid:'#E5A372', base:'#F4C9A4', pinnaDeep:'#D49999', pinnaLight:'#F2C5C3', tuft:'#FFFDF9' },
      shape:{ build:'standard', bodyWidth:1.05, headScale:1.11, cheekFullness:1.11, neckWidth:1.05,
        earSize:1.01, earBaseWidth:1.13, earPointiness:0.83, earSpacing:1.07,
        tailThickness:1.20, tailLength:1.06, armSpacing:1.0, pawStagger:0.48 },
      palette:{ body:'#FCF8F2', headBody:'#FCF8F2', belly:'#FFFFFF', legs:'#FBF7F1', paws:'#FFFFFF',
        pawPads:'#ECA6AF', nose:'#DC8D95', mouth:'#845E63', whiskers:'#A4938B88',
        outline:'#786B6552', crease:'#A2928850', tail:'#969FB2', earOuter:'#8B96AB', earInner:'#DDA8AE', iris:'#6C3611' } },

    // --- 4 Classic Portrait Templates (Rev 65) ---
    { id:'andy', name:'Andy的小猫', tag:'蓝金渐层 · 幼猫', face:andyFace,
      eye:['#1D2632','#273B51','#587B93','#97BAC5','#BEDFD6'],
      ears:['#A8A4A6','#A8A4A6','#DFDDD3','#B98083'],
      shape:{build:'standard',bodyWidth:.96,headScale:1.13,cheekFullness:1.06,earSize:.95,
        earBaseWidth:1.29,earPointiness:.74,earSpacing:1.12,tailThickness:1.32,tailLength:.94,armSpacing:.98},
      palette:{body:'#E5DCCB',legs:'#F2E8D2',paws:'#FFF6E0',nose:'#A46968',mouth:'#725657',
        whiskers:'#8B776D8D',outline:'#7B726965',crease:'#87786D64',tail:'#8A8990'} },
    { id:'calico', name:'柿灯 · 玳瑁白', tag:'橘黑分脸 · 碧玉瞳',face:calicoFace,
      eye:['#182E2C','#1B453D','#64B19B','#B3DCA1','#E6F4AE'],
      ears:['#322E3B','#B6542B','#F0AA79','#A85051'],
      shape:{build:'standard',bodyWidth:1.12,headScale:1.08,cheekFullness:1.13,earSize:1,
        earPointiness:.88,earSpacing:1.08,tailThickness:1.14,tailLength:1.06},
      palette:{body:'#FFF3DE',legs:'#FFF1DB',paws:'#FFFAF1',nose:'#B87265',mouth:'#75453E',
        whiskers:'#986B5BA0',outline:'#52363A6B',crease:'#894F365D',tail:'#40303D'} },
    { id:'snow', name:'初雪 · 雪豹猫', tag:'玫瑰斑 · 湖水蓝瞳',face:snowFace,
      eye:['#27342C','#315348','#61A99A','#A9DDCE','#D7F7F5'],
      ears:['#695B55','#695B55','#D6C5AB','#A4746B'],
      shape:{build:'sleek',bodyWidth:1.02,headScale:1.03,cheekFullness:.98,earSize:1.06,
        earPointiness:.96,earBaseWidth:1.11,tailLength:1.15,tailThickness:1.28,armLength:1.04},
      palette:{body:'#D6C6AB',legs:'#DDC9AF',paws:'#FFFBF0',nose:'#986258',mouth:'#654F4E',
        whiskers:'#715D56BA',outline:'#69534A6B',crease:'#795C5061',tail:'#D7BF9E'} },
    { id:'smoke', name:'弦月 · 黑烟猫', tag:'月牙白领 · 琥珀瞳',face:smokeFace,
      eye:['#5A2B21','#9E431F','#EE8A27','#FFDC69','#FFF59E'],
      ears:['#29293C','#29293C','#555168','#9A6878'],
      shape:{build:'sleek',bodyWidth:1.03,headScale:1.08,cheekFullness:1.02,earSize:1.13,
        earPointiness:1.12,earBaseWidth:.98,earSpacing:.98,tailLength:1.19,tailThickness:1.18},
      palette:{body:'#2F2C3D',legs:'#242430',paws:'#F2EEE5',nose:'#C78789',mouth:'#C199A0',
        whiskers:'#D4CBDDB3',outline:'#12112594',crease:'#87859798',tail:'#3A374B'} }
  ];

  function build(d) {
    const papers={
      head:brush('head',d.face),
      body:brush('body',b=>coat(b,d.id)),
      tail:brush('tail',b=>tail(b,d.id))
    };
    if (d.flagship) {
      papers.hindLeg = brush('hindLeg', b => limb(b, d.id, 1));
      both(side => {
        const prefix = side < 0 ? 'left' : 'right';
        papers[prefix + 'Iris'] = brush(prefix + 'Iris', b => jewelEye(b, d.jewel, side));
        papers[prefix + 'Ear'] = brush(prefix + 'Ear', b => plushEar(b, side < 0 ? d.earLeft : d.earRight));
        papers[prefix + 'Arm'] = brush(prefix + 'Arm', b => limb(b, d.id, side));
      });
    } else {
      both(side=>{
        const prefix=side<0?'left':'right';
        papers[prefix+'Iris']=brush(prefix+'Iris',b=>eye(b,d.eye,side));
        papers[prefix+'Ear']=brush(prefix+'Ear',b=>ear(b,d.ears[side<0?0:1],d.ears[2],d.ears[3]));
        papers[prefix+'Arm']=brush(prefix+'Arm',b=>limb(b,d.id,side));
      });
    }
    const basePalette = d.flagship
      ? { pawPads:'#E9A8A3', pupil:'#101620', ...d.palette }
      : { ...d.palette, earOuter:d.ears[0], earInner:d.ears[3], iris:d.eye[0], pupil:'#121721', pawPads:'#E9A8A3' };
    const spec={formatVersion:1,name:d.name,author:'Cat',headSurface:'dome',shape:d.shape,
      palette:basePalette,
      partTextureOptions:{hideDefaultPupil:false,hideDefaultNose:false,hideDefaultMouth:false},
      regions:[], marks:[]};
    return {spec,tag:d.tag,papers};
  }
  global.KuroKittenPresets = { build: () => designs.map(build) };
})(window);
