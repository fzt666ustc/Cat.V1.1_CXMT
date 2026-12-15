/* KuroCat .kurocat v1 specification helpers, validator, defaults, and preset generators */
(function (global) {
  'use strict';

  const DEFAULT_AUTHOR = 'Cat_支持自定义';
  // Old workshop placeholders are not personal credits. Preserve names such as
  // "Cat", the built-in "KuroCat" attribution, and any other non-empty byline.
  function skinAuthor(value) {
    const name = typeof value === 'string' ? value.trim().slice(0, 40) : '';
    return !name || name === 'KuroCat 皮肤工坊' || name === 'KuroCat 皮肤工厂'
      ? DEFAULT_AUTHOR : name;
  }

  const VALID_SPACES = ['head', 'skull', 'body', 'tail', 'leftEar', 'rightEar', 'leftArm', 'rightArm', 'hindLeg'];
  const PART_TEXTURE_KEYS = [
    'head', 'body', 'leftEar', 'rightEar', 'leftArm', 'rightArm', 'hindLeg', 'tail',
    'leftIris', 'rightIris', 'leftHindPaw', 'rightHindPaw'
  ];
  const PART_TEXTURE_SPECS = {
    head:         { width: 384, height: 384, x0: -76, y0: -66, x1: 76,  y1: 66 },
    body:         { width: 384, height: 384, x0: -72, y0: -132, x1: 72, y1: 24 },
    leftEar:      { width: 256, height: 256, x0: -75, y0: -125, x1: 75, y1: 25 },
    rightEar:     { width: 256, height: 256, x0: -75, y0: -125, x1: 75, y1: 25 },
    leftArm:      { width: 256, height: 256, x0: -8,  y0: -14, x1: 122, y1: 14 },
    rightArm:     { width: 256, height: 256, x0: -8,  y0: -14, x1: 122, y1: 14 },
    hindLeg:      { width: 256, height: 256, x0: -8,  y0: -14, x1: 122, y1: 14 },
    tail:         { width: 256, height: 256, x0: -10, y0: -10, x1: 114, y1: 10 },
    leftIris:     { width: 128, height: 128, x0: -14, y0: -13, x1: 14,  y1: 13 },
    rightIris:    { width: 128, height: 128, x0: -14, y0: -13, x1: 14,  y1: 13 },
    leftHindPaw:  { width: 128, height: 128, x0: -1.1, y0: -1.1, x1: 1.1, y1: 1.1 },
    rightHindPaw: { width: 128, height: 128, x0: -1.1, y0: -1.1, x1: 1.1, y1: 1.1 }
  };
  const PART_TEXTURE_MAX_DIM = 512;
  const PART_TEXTURE_MAX_BYTES = 512 * 1024;
  const MAX_SKIN_BYTES = 2 * 1024 * 1024;
  const VALID_BRUSHES = ['round', 'soft', 'airbrush', 'smudge'];
  const PALETTE_KEYS = [
    'body', 'headBody', 'bodyShade', 'belly', 'legs', 'paws', 'pawPads',
    'hindLeg', 'hindPaw',
    'earOuter', 'earInner', 'nose', 'mouth',
    'iris', 'irisLeft', 'irisRight', 'pupil', 'pupilLeft', 'pupilRight',
    'tail', 'tailTip', 'stripes', 'whiskers', 'crease',
    'outline', 'points', 'pointsMid'
  ];

  const SHAPE_RANGES = {
    bodyWidth: [0.85, 1.35, 1.0],
    headScale: [0.90, 1.15, 1.0],
    cheekFullness: [0.85, 1.25, 1.0],
    neckWidth: [0.65, 1.40, 1.0],
    earSize: [0.80, 1.25, 1.0],
    earBaseWidth: [0.65, 1.40, 1.0],
    earPointiness: [0.50, 1.50, 1.0],
    earSpacing: [0.65, 1.35, 1.0],
    tailLength: [0.70, 1.30, 1.0],
    tailThickness: [0.70, 1.50, 1.0],
    tailRootY: [-14.0, 14.0, 0.0],
    armSpacing: [0.55, 1.60, 1.0],
    armRootY: [-18.0, 18.0, 0.0],
    armLength: [0.65, 1.45, 1.0],
    hindLegRootX: [-16.0, 16.0, 0.0],
    hindLegRootY: [-14.0, 14.0, 0.0],
    hindLegWidth: [0.70, 1.45, 1.0],
    hindLegReach: [0.75, 1.35, 1.0],
    pawStagger: [0.0, 1.0, 1.0]
  };

  // What the desktop parser clamps to (KuroCat/shared/SkinSpec.hpp, Sources/CatPhysics.swift). SHAPE_RANGES above is
  // the editor's slider range and may be narrower; parsing a file always clamps to these so the web pet and the
  // desktop draw the same cat from the same numbers.
  const SHAPE_LIMITS = {
    bodyWidth: [0.85, 1.35], headScale: [0.90, 1.15], cheekFullness: [0.85, 1.25], neckWidth: [0.65, 1.40],
    earSize: [0.80, 1.25], earBaseWidth: [0.65, 1.40], earPointiness: [0.50, 1.50], earSpacing: [0.60, 1.50],
    tailLength: [0.70, 1.30], tailThickness: [0.70, 1.50], tailRootY: [-30.0, 30.0],
    armSpacing: [0.50, 1.60], armRootY: [-30.0, 30.0], armLength: [0.60, 1.50],
    hindLegRootX: [-24.0, 24.0], hindLegRootY: [-24.0, 24.0], hindLegWidth: [0.60, 1.60], hindLegReach: [0.65, 1.50],
    pawStagger: [0.0, 1.0]
  };

  function clamp(v, lo, hi) {
    return Math.min(hi, Math.max(lo, v));
  }

  function round2(v) {
    return Math.round(v * 100) / 100;
  }

  function isValidHex(str) {
    return typeof str === 'string' && /^#([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/.test(str);
  }

  function parseHexColor(str) {
    if (!isValidHex(str)) return null;
    const r = parseInt(str.slice(1, 3), 16) / 255;
    const g = parseInt(str.slice(3, 5), 16) / 255;
    const b = parseInt(str.slice(5, 7), 16) / 255;
    const a = str.length === 9 ? parseInt(str.slice(7, 9), 16) / 255 : 1;
    return { r, g, b, a };
  }

  function rgbaToCss(c, alphaMul) {
    if (!c) return 'rgba(0,0,0,0)';
    const a = clamp((c.a === undefined ? 1 : c.a) * (alphaMul === undefined ? 1 : alphaMul), 0, 1);
    return `rgba(${Math.round(clamp(c.r, 0, 1) * 255)}, ${Math.round(clamp(c.g, 0, 1) * 255)}, ${Math.round(clamp(c.b, 0, 1) * 255)}, ${a.toFixed(4)})`;
  }

  function rgbToHex(r, g, b, a) {
    const h = (n) => clamp(Math.round(n), 0, 255).toString(16).padStart(2, '0').toUpperCase();
    if (a !== undefined && a < 0.996) {
      return '#' + h(r) + h(g) + h(b) + h(a * 255);
    }
    return '#' + h(r) + h(g) + h(b);
  }

  function luminance(c) {
    return 0.2126 * c.r + 0.7152 * c.g + 0.0722 * c.b;
  }

  function sameColor(a, b) {
    if (!a || !b) return false;
    return Math.abs(a.r - b.r) < 1e-4 && Math.abs(a.g - b.g) < 1e-4 &&
           Math.abs(a.b - b.b) < 1e-4 && Math.abs(a.a - b.a) < 1e-4;
  }

  function cubicPoint(a, b, t) {
    const u = 1 - t;
    const outX = a.outX !== undefined ? a.outX : a.x;
    const outY = a.outY !== undefined ? a.outY : a.y;
    const inX = b.inX !== undefined ? b.inX : b.x;
    const inY = b.inY !== undefined ? b.inY : b.y;
    return {
      x: u * u * u * a.x + 3 * u * u * t * outX + 3 * u * t * t * inX + t * t * t * b.x,
      y: u * u * u * a.y + 3 * u * u * t * outY + 3 * u * t * t * inY + t * t * t * b.y
    };
  }

  function flattenRegion(anchors) {
    const flat = [];
    const n = anchors.length;
    for (let i = 0; i < n; i++) {
      const a = anchors[i];
      const b = anchors[(i + 1) % n];
      for (let step = 0; step < 16; step++) {
        flat.push(cubicPoint(a, b, step / 16));
      }
    }
    return flat;
  }

  // Open path through the anchors (pen tool preview): 16 steps per cubic, endpoints included.
  function flattenOpen(anchors) {
    const flat = [];
    for (let i = 0; i + 1 < anchors.length; i++) {
      for (let step = 0; step < 16; step++) flat.push(cubicPoint(anchors[i], anchors[i + 1], step / 16));
    }
    if (anchors.length) flat.push({ x: anchors[anchors.length - 1].x, y: anchors[anchors.length - 1].y });
    return flat;
  }

  function pointInPolygon(pt, poly) {
    let inside = false;
    for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
      const a = poly[i], b = poly[j];
      if ((a.y > pt.y) !== (b.y > pt.y) && pt.x < (b.x - a.x) * (pt.y - a.y) / (b.y - a.y) + a.x) inside = !inside;
    }
    return inside;
  }

  // Pen tool 「分割线」: an open curve drawn across a part splits it in two. Each side becomes an ordinary
  // closed region: the curve, straight extensions from both ends (along the end tangents) out to a box that
  // covers the whole part, and the box corners on that side. Regions are clipped to their part when drawn,
  // so the box only has to be big enough; the tail box stays small because tail space bends along the tail.
  const SPLIT_BOX = {
    head: { x0: -300, y0: -300, x1: 300, y1: 300 },
    skull: { x0: -300, y0: -300, x1: 300, y1: 300 },
    body: { x0: -300, y0: -300, x1: 300, y1: 300 },
    tail: { x0: -4, y0: -40, x1: 104, y1: 40 },
    leftEar: { x0: -200, y0: -260, x1: 200, y1: 60 },
    rightEar: { x0: -200, y0: -260, x1: 200, y1: 60 },
    leftArm: { x0: -4, y0: -24, x1: 104, y1: 24 },
    rightArm: { x0: -4, y0: -24, x1: 104, y1: 24 }
  };

  function unitVec(x, y) {
    const len = Math.hypot(x, y);
    return len > 1e-9 ? { x: x / len, y: y / len } : null;
  }

  function rayToBox(p, d, box) {
    let t = Infinity;
    if (d.x > 1e-9) t = Math.min(t, (box.x1 - p.x) / d.x);
    if (d.x < -1e-9) t = Math.min(t, (box.x0 - p.x) / d.x);
    if (d.y > 1e-9) t = Math.min(t, (box.y1 - p.y) / d.y);
    if (d.y < -1e-9) t = Math.min(t, (box.y0 - p.y) / d.y);
    if (!isFinite(t) || t < 0) t = 0;
    const q = { x: clamp(p.x + d.x * t, box.x0, box.x1), y: clamp(p.y + d.y * t, box.y0, box.y1) };
    // a point that started outside the box is pushed onto its nearest edge
    const dl = q.x - box.x0, dr = box.x1 - q.x, dt = q.y - box.y0, db = box.y1 - q.y;
    const m = Math.min(dl, dr, dt, db);
    if (m > 1e-6) {
      if (m === dl) q.x = box.x0; else if (m === dr) q.x = box.x1; else if (m === dt) q.y = box.y0; else q.y = box.y1;
    }
    return q;
  }

  // perimeter parameter in [0,4): top edge left->right, right edge down, bottom edge right->left, left edge up
  function boxParam(q, box) {
    const w = box.x1 - box.x0, h = box.y1 - box.y0, eps = 1e-6;
    if (Math.abs(q.y - box.y0) < eps && q.x < box.x1 - eps) return (q.x - box.x0) / w;
    if (Math.abs(q.x - box.x1) < eps && q.y < box.y1 - eps) return 1 + (q.y - box.y0) / h;
    if (Math.abs(q.y - box.y1) < eps && q.x > box.x0 + eps) return 2 + (box.x1 - q.x) / w;
    return 3 + (box.y1 - q.y) / h;
  }

  function boxCornersBetween(sFrom, sTo, forward, box) {
    const corners = [
      { s: 0, x: box.x0, y: box.y0 }, { s: 1, x: box.x1, y: box.y0 },
      { s: 2, x: box.x1, y: box.y1 }, { s: 3, x: box.x0, y: box.y1 }
    ];
    const span = forward ? (sTo - sFrom + 4) % 4 || 4 : (sFrom - sTo + 4) % 4 || 4;
    return corners
      .map((c) => ({ c, k: forward ? (c.s - sFrom + 4) % 4 : (sFrom - c.s + 4) % 4 }))
      .filter((e) => e.k > 1e-9 && e.k < span - 1e-9)
      .sort((a, b) => a.k - b.k)
      .map((e) => ({ x: e.c.x, y: e.c.y }));
  }

  // Returns both sides of an open pen curve as closed anchor lists (null when the curve is too short).
  function splitSides(anchors, space) {
    if (!anchors || anchors.length < 2) return null;
    const box = SPLIT_BOX[space] || SPLIT_BOX.body;
    const n = anchors.length;
    const A0 = anchors[0], An = anchors[n - 1];
    const chord = unitVec(An.x - A0.x, An.y - A0.y) || { x: 1, y: 0 };
    const startRef = A0.outX !== undefined && Math.hypot(A0.outX - A0.x, A0.outY - A0.y) > 0.05
      ? { x: A0.outX, y: A0.outY } : anchors[1];
    const endRef = An.inX !== undefined && Math.hypot(An.inX - An.x, An.inY - An.y) > 0.05
      ? { x: An.inX, y: An.inY } : anchors[n - 2];
    const d0 = unitVec(A0.x - startRef.x, A0.y - startRef.y) || { x: -chord.x, y: -chord.y };
    const d1 = unitVec(An.x - endRef.x, An.y - endRef.y) || chord;
    const E0 = rayToBox(A0, d0, box), E1 = rayToBox(An, d1, box);
    E0.x = round2(E0.x); E0.y = round2(E0.y); E1.x = round2(E1.x); E1.y = round2(E1.y);
    const s0 = boxParam(E0, box), s1 = boxParam(E1, box);
    const curve = anchors.map((a, i) => {
      const c = { x: a.x, y: a.y };
      if (i > 0 && a.inX !== undefined) { c.inX = a.inX; c.inY = a.inY; }
      if (i < n - 1 && a.outX !== undefined) { c.outX = a.outX; c.outY = a.outY; }
      return c;
    });
    const make = (forward) => curve.concat([{ x: E1.x, y: E1.y }], boxCornersBetween(s1, s0, forward, box), [{ x: E0.x, y: E0.y }]);
    return { sides: [make(true), make(false)], ends: [{ from: A0, to: E0 }, { from: An, to: E1 }] };
  }

  // The side of a pen curve that contains pt (part-space point), as closed region anchors.
  function pickSplitSide(anchors, space, pt) {
    const split = splitSides(anchors, space);
    if (!split) return null;
    for (const side of split.sides) if (pointInPolygon(pt, flattenRegion(side))) return side;
    return null;
  }

  // Exact match to shared/SkinSpec.hpp skinJawSide()
  function jawSide(headSide, cheekFullness) {
    const c = cheekFullness;
    const edgeY = headSide ? -400 : 400;
    const pts = [{ x: -400, y: edgeY }, { x: 400, y: edgeY }, { x: 400, y: 8 }, { x: 44 * c, y: 8 }];
    const cubicTo = (p0, p1, p2, p3) => {
      for (let i = 1; i <= 16; i++) {
        const t = i / 16, u = 1 - t;
        pts.push({
          x: u * u * u * p0.x + 3 * u * u * t * p1.x + 3 * u * t * t * p2.x + t * t * t * p3.x,
          y: u * u * u * p0.y + 3 * u * u * t * p1.y + 3 * u * t * t * p2.y + t * t * t * p3.y
        });
      }
    };
    cubicTo({ x: 44 * c, y: 8 }, { x: 44 * c, y: 22 }, { x: 24 * c, y: 34 }, { x: 0, y: 34 });
    cubicTo({ x: 0, y: 34 }, { x: -24 * c, y: 34 }, { x: -44 * c, y: 22 }, { x: -44 * c, y: 8 });
    pts.push({ x: -400, y: 8 });
    return pts;
  }

  // Validate a raw JSON object against formatVersion 1 rules (matching shared/SkinSpec.hpp)
  // --- Decorations (stickers): base64 PNG helpers shared by the editor and 喵包机 ---
  // Desk offsets are relative to (184,226) on the fixed 360 × 320 preview.
  const DESK_BOUNDS = Object.freeze({minX:-184,maxX:176,minY:-226,maxY:94});
  const WORN_BOUNDS = Object.freeze({minX:-120,maxX:120,minY:-120,maxY:120});
  function decorationBounds(anchor) { return anchor === 'desk' ? DESK_BOUNDS : WORN_BOUNDS; }

  const DECO_ANCHORS = ['headTop', 'face', 'neck', 'tailTip', 'desk'];
  const PENDANT_MODES = ['collarSplit', 'topRing'];

  function round4(v) {
    return Math.round(v * 10000) / 10000;
  }

  function normalizedPhotoHead(d) {
    const fit = d.photoHead;
    if (d.anchor !== 'face' || !fit || fit.version !== 1 ||
        !Number.isFinite(fit.noseX) || !Number.isFinite(fit.noseY)) return null;
    const out={version:1,noseX:clamp(fit.noseX,.05,.95),noseY:clamp(fit.noseY,.05,.95)};
    if(fit.coat===true)out.coat=true;
    for(const k of ['snout','flat'])if(Number.isFinite(fit[k]))out[k]=clamp(fit[k],0,1);
    // A 64 × 96 RGBA sample has exactly 32768 base64 characters, no padding.
    for(const k of ['left','right','back']){
      const data=fit.views?.[k];
      if(typeof data==='string' && data.length===32768 && !/[^A-Za-z0-9+/]/.test(data)){
        (out.views ||= {})[k]=data;
        const profile=fit.profiles?.[k];
        if(Array.isArray(profile)&&profile.length===16&&profile.every(v=>Number.isFinite(v)&&v>=.72&&v<=1.28))
          (out.profiles ||= {})[k]=profile.slice();
      }
    }
    if(/^#[a-f0-9]{6}$/i.test(fit.neckFur||''))out.neckFur=fit.neckFur;
    if(Array.isArray(fit.eyes)&&fit.eyes.length===4&&fit.eyes.every(v=>Number.isFinite(v)&&v>=0&&v<=1)&&fit.eyes[2]>fit.eyes[0])out.eyes=fit.eyes.slice();
    return out;
  }

  // Promote the original photo export before changing its transparent body.
  // A normal face sticker must never turn off the cat underneath it.
  function photoLayer(skin) {
    const layers=skin.decorations||[];
    const tagged=layers.find(d=>normalizedPhotoHead(d) && pngInfo(d.png));
    if(tagged)return tagged;
    const p=skin.palette||{}, o=skin.partTextureOptions||{};
    if(!skin.partTextures?.body || !o.hideDefaultNose || !o.hideDefaultMouth ||
        ![p.body,p.earOuter].every(v=>typeof v==='string' && v.endsWith('00') && v.length===9))return null;
    return layers.find(d=>{
      if(d.anchor!=='face'||d.offsetX||d.rotation)return false;
      const png=pngInfo(d.png);if(!png)return false;
      const w=png.width*d.scale/2,h=png.height*d.scale/2;
      return Math.abs(d.offsetY-(36-h/2))<.8 && (Math.abs(w-94)<.8||Math.abs(h-106)<.8);
    })||null;
  }
  function isPhotoFacePart(key) {
    return ['head','skull','leftEar','rightEar','leftIris','rightIris','leftPupil','rightPupil'].includes(key);
  }
  function normalizePendant(rawPendant, anchor) {
    if (anchor !== 'neck' || !rawPendant || typeof rawPendant !== 'object') return null;
    const mode = rawPendant.mode;
    if (!PENDANT_MODES.includes(mode)) return null;
    if (mode === 'collarSplit') {
      const splitY = typeof rawPendant.splitY === 'number' && isFinite(rawPendant.splitY)
        ? round4(clamp(rawPendant.splitY, 0.05, 0.95))
        : round4(84 / 216);
      const slide = typeof rawPendant.slide === 'number' && isFinite(rawPendant.slide)
        ? round2(clamp(rawPendant.slide, 0, 20))
        : 6.4;
      return { mode, splitY, slide };
    }
    const hingeY = typeof rawPendant.hingeY === 'number' && isFinite(rawPendant.hingeY)
      ? round4(clamp(rawPendant.hingeY, 0.02, 0.95))
      : 0.16;
    const slide = typeof rawPendant.slide === 'number' && isFinite(rawPendant.slide)
      ? round2(clamp(rawPendant.slide, 0, 20))
      : 5.6;
    return { mode, hingeY, slide };
  }

  function stripDataUrl(b64) {
    return typeof b64 === 'string' ? b64.replace(/^data:image\/png;base64,/, '').replace(/\s+/g, '') : '';
  }

  // { bytes, width, height } of a base64 PNG, or null (signature + IHDR only, like skinjson::pngSize)
  function pngInfo(b64) {
    const clean = stripDataUrl(b64);
    if (!clean || !/^[A-Za-z0-9+/]*={0,2}$/.test(clean)) return null;
    let head;
    try { head = atob(clean.slice(0, 48)); } catch (_) { return null; }
    const sig = '\x89PNG\r\n\x1a\n';
    if (head.length < 24 || head.slice(0, 8) !== sig || head.slice(12, 16) !== 'IHDR') return null;
    const u32 = (o) => ((head.charCodeAt(o) << 24) >>> 0) + (head.charCodeAt(o + 1) << 16) + (head.charCodeAt(o + 2) << 8) + head.charCodeAt(o + 3);
    const pad = clean.endsWith('==') ? 2 : clean.endsWith('=') ? 1 : 0;
    return { bytes: Math.floor(clean.length / 4) * 3 - pad, width: u32(16), height: u32(20) };
  }

  // --- Left/right mirroring (face and body centre line is x = 0; ears swap sides, tails have no mirror) ---
  const MIRROR_EAR = { leftEar: 'rightEar', rightEar: 'leftEar', leftArm: 'rightArm', rightArm: 'leftArm' };

  function canMirror(space) {
    return space !== 'tail';
  }

  function mirrorAnchors(anchors) {
    return anchors.map((a) => {
      const m = { x: round2(-a.x), y: a.y };
      if (a.inX !== undefined) { m.inX = round2(-a.inX); m.inY = a.inY; }
      if (a.outX !== undefined) { m.outX = round2(-a.outX); m.outY = a.outY; }
      return m;
    });
  }

  function mirrorRegion(r) {
    const copy = JSON.parse(JSON.stringify(r));
    if (MIRROR_EAR[r.space]) copy.space = MIRROR_EAR[r.space];
    else copy.anchors = mirrorAnchors(r.anchors);
    return copy;
  }

  function mirrorMark(m) {
    const copy = JSON.parse(JSON.stringify(m));
    if (MIRROR_EAR[m.space]) copy.space = MIRROR_EAR[m.space];
    else copy.points = m.points.map(([x, y]) => [round2(-x), y]);
    return copy;
  }

  function validateRawSkin(raw) {
    if (!raw || typeof raw !== 'object' || Array.isArray(raw)) {
      return { ok: false, error: '皮肤文件最外层必须是 JSON 对象' };
    }
    if (!Number.isInteger(raw.formatVersion) || raw.formatVersion < 1) {
      return { ok: false, error: 'formatVersion 必须是正整数' };
    }
    if (raw.formatVersion > FORMAT_VERSION_MAX) {
      return { ok: false, error: `这个皮肤使用了更新的格式（formatVersion ${raw.formatVersion}），请刷新工坊页面` };
    }
    if (raw.minAppVersion !== undefined && !isVersionString(raw.minAppVersion)) {
      return { ok: false, error: 'minAppVersion 必须是形如 "1.5.3" 的版本号' };
    }
    const name = typeof raw.name === 'string' ? raw.name.trim() : '';
    if (!name) return { ok: false, error: '皮肤名称 name 不能为空' };
    if (name.length > 40) return { ok: false, error: '皮肤名称不能超过 40 字' };
    if (raw.author !== undefined && raw.author !== null) {
      if (typeof raw.author !== 'string') return { ok: false, error: 'author 必须是字符串' };
    }
    if (!raw.palette || typeof raw.palette !== 'object') {
      return { ok: false, error: '缺少 palette 调色板' };
    }
    if (!isValidHex(raw.palette.body)) {
      return { ok: false, error: 'palette.body 必须是 #RRGGBB 或 #RRGGBBAA' };
    }
    for (const key of PALETTE_KEYS) {
      const val = raw.palette[key];
      if (val !== undefined && val !== null && !isValidHex(val)) {
        return { ok: false, error: `palette.${key} 颜色格式无效 (${val})` };
      }
    }
    if (raw.shape) {
      if (raw.shape.build && raw.shape.build !== 'standard' && raw.shape.build !== 'sleek') {
        return { ok: false, error: 'shape.build 必须是 standard 或 sleek' };
      }
      for (const [k, [lo, hi]] of Object.entries(SHAPE_RANGES)) {
        if (raw.shape[k] !== undefined && (typeof raw.shape[k] !== 'number' || !isFinite(raw.shape[k]))) {
          return { ok: false, error: `shape.${k} 必须是数字` };
        }
      }
    }
    if (raw.idleLegs != null && raw.idleLegs !== 'legs' && raw.idleLegs !== 'chest') {
      return { ok: false, error: 'idleLegs 必须是 legs 或 chest' };
    }
    if (raw.headSurface && raw.headSurface !== 'dome' && raw.headSurface !== 'plane') {
      return { ok: false, error: 'headSurface 必须是 dome 或 plane' };
    }
    if (raw.regions) {
      if (!Array.isArray(raw.regions)) return { ok: false, error: 'regions 必须是数组' };
      if (raw.regions.length > 64) return { ok: false, error: 'regions 最多 64 个分区' };
      for (let i = 0; i < raw.regions.length; i++) {
        const r = raw.regions[i];
        if (!VALID_SPACES.includes(r.space)) return { ok: false, error: `regions[${i}].space 无效` };
        if (!isValidHex(r.fill)) return { ok: false, error: `regions[${i}].fill 颜色无效` };
        if (!Array.isArray(r.anchors) || r.anchors.length < 2 || r.anchors.length > 128) {
          return { ok: false, error: `regions[${i}].anchors 需要 2-128 个锚点` };
        }
        for (let k = 0; k < r.anchors.length; k++) {
          const a = r.anchors[k];
          if (typeof a.x !== 'number' || typeof a.y !== 'number') {
            return { ok: false, error: `regions[${i}].anchors[${k}] 缺少 x/y` };
          }
        }
      }
    }
    if (raw.marks) {
      if (!Array.isArray(raw.marks)) return { ok: false, error: 'marks 必须是数组' };
      if (raw.marks.length > MAX_MARKS) return { ok: false, error: `marks 最多 ${MAX_MARKS} 条` };
      for (let i = 0; i < raw.marks.length; i++) {
        const m = raw.marks[i];
        if (!VALID_SPACES.includes(m.space)) return { ok: false, error: `marks[${i}].space 无效` };
        if (m.kind !== 'polygon' && m.kind !== 'stroke') return { ok: false, error: `marks[${i}].kind 无效` };
        if (m.color && !isValidHex(m.color)) return { ok: false, error: `marks[${i}].color 无效` };
        if (!m.color && !isValidHex(raw.palette.stripes)) {
          return { ok: false, error: `marks[${i}] 缺少 color 且无 palette.stripes` };
        }
        const minPts = m.kind === 'stroke' ? 2 : 3;
        if (!Array.isArray(m.points) || m.points.length < minPts || m.points.length > 512) {
          return { ok: false, error: `marks[${i}].points 数量无效` };
        }
      }
    }
    if (raw.decorations) {
      if (!Array.isArray(raw.decorations)) return { ok: false, error: 'decorations 必须是数组' };
      if (raw.decorations.length > 8) return { ok: false, error: 'decorations 最多 8 个贴纸' };
      for (let i = 0; i < raw.decorations.length; i++) {
        const d = raw.decorations[i];
        if (!d || typeof d !== 'object') return { ok: false, error: `decorations[${i}] 必须是对象` };
        const info = pngInfo(d.png);
        if (!info) return { ok: false, error: `decorations[${i}].png 必须是 base64 编码的 PNG` };
        if (info.bytes > 1024 * 1024) return { ok: false, error: `decorations[${i}].png 超过 1 MB` };
        if (info.width > 1024 || info.height > 1024) return { ok: false, error: `decorations[${i}].png 尺寸超过 1024×1024` };
        if (!DECO_ANCHORS.includes(d.anchor)) return { ok: false, error: `decorations[${i}].anchor 必须是 headTop / face / neck / tailTip / desk 之一` };
        for (const k of ['offsetX', 'offsetY', 'scale', 'rotation']) {
          if (d[k] !== undefined && (typeof d[k] !== 'number' || !isFinite(d[k]))) return { ok: false, error: `decorations[${i}].${k} 必须是数字` };
        }
        if (d.pendant !== undefined && d.pendant !== null) {
          if (typeof d.pendant !== 'object' || Array.isArray(d.pendant)) return { ok: false, error: `decorations[${i}].pendant 必须是对象` };
          if (!PENDANT_MODES.includes(d.pendant.mode)) return { ok: false, error: `decorations[${i}].pendant.mode 无效` };
        }
      }
    }
    if (raw.partTextures !== undefined && raw.partTextures !== null) {
      if (typeof raw.partTextures !== 'object' || Array.isArray(raw.partTextures)) {
        return { ok: false, error: 'partTextures 必须是对象' };
      }
      for (const k of PART_TEXTURE_KEYS) {
        const val = raw.partTextures[k];
        if (val === undefined || val === null || val === '') continue;
        const info = pngInfo(val);
        if (!info) return { ok: false, error: `partTextures.${k} 必须是 base64 编码的 PNG` };
        if (info.bytes > PART_TEXTURE_MAX_BYTES) return { ok: false, error: `partTextures.${k} 超过 512 KB` };
        if (info.width < 1 || info.height < 1 || info.width > PART_TEXTURE_MAX_DIM || info.height > PART_TEXTURE_MAX_DIM) {
          return { ok: false, error: `partTextures.${k} 尺寸超过 ${PART_TEXTURE_MAX_DIM}×${PART_TEXTURE_MAX_DIM}` };
        }
      }
    }
    if (raw.partTextureOptions !== undefined && raw.partTextureOptions !== null) {
      if (typeof raw.partTextureOptions !== 'object' || Array.isArray(raw.partTextureOptions)) {
        return { ok: false, error: 'partTextureOptions 必须是对象' };
      }
      for (const k of ['hideDefaultPupil', 'hideDefaultNose', 'hideDefaultMouth']) {
        const val = raw.partTextureOptions[k];
        if (val !== undefined && typeof val !== 'boolean') {
          return { ok: false, error: `partTextureOptions.${k} 必须是布尔值` };
        }
      }
      for (const k of ['irisOpacity', 'pupilOpacity']) {
        const val = raw.partTextureOptions[k];
        if (val !== undefined && (typeof val !== 'number' || !Number.isFinite(val) || val < 0 || val > 1)) {
          return { ok: false, error: `partTextureOptions.${k} 必须是 0–1 的数字` };
        }
      }
    }
    return { ok: true, error: '' };
  }

  // Resolve defaults for runtime rendering (exact match to shared/SkinSpec.hpp lines 450-482)
  function resolveSkin(raw) {
    const pal = {};
    for (const k of PALETTE_KEYS) {
      pal[k] = raw.palette && raw.palette[k] ? parseHexColor(raw.palette[k]) : null;
    }
    if (!pal.body) pal.body = parseHexColor('#161618');
    if (!pal.legs) pal.legs = { ...pal.body };
    if (!pal.paws) pal.paws = pal.points ? { ...pal.points } : { ...pal.legs };
    if (!pal.hindLeg) pal.hindLeg = Object.assign({}, pal.legs);
    if (!pal.hindPaw) pal.hindPaw = Object.assign({}, pal.paws);
    if (!pal.irisLeft && pal.iris) pal.irisLeft = Object.assign({}, pal.iris);
    if (!pal.irisRight && pal.iris) pal.irisRight = Object.assign({}, pal.iris);
    if (!pal.pupilLeft && pal.pupil) pal.pupilLeft = Object.assign({}, pal.pupil);
    if (!pal.pupilRight && pal.pupil) pal.pupilRight = Object.assign({}, pal.pupil);
    if (!pal.earOuter) pal.earOuter = pal.points ? { ...pal.points } : { ...pal.legs };
    if (!pal.tail) pal.tail = { ...pal.earOuter };
    if (pal.points && !pal.pointsMid) {
      pal.pointsMid = {
        r: (pal.points.r + pal.body.r) * 0.5,
        g: (pal.points.g + pal.body.g) * 0.5,
        b: (pal.points.b + pal.body.b) * 0.5,
        a: 1
      };
    }
    const darkBody = luminance(pal.body) < 0.45;
    if (!pal.whiskers) {
      pal.whiskers = darkBody
        ? { r: 0.88, g: 0.90, b: 0.92, a: 0.68 }
        : { r: 0x8D / 255, g: 0x81 / 255, b: 0x70 / 255, a: 0.68 };
    }
    if (!pal.crease) {
      pal.crease = darkBody
        ? { r: 0.82, g: 0.92, b: 0.89, a: 0.76 }
        : { r: 0x8B / 255, g: 0x81 / 255, b: 0x71 / 255, a: 0.60 };
    }

    const shape = { build: (raw.shape && raw.shape.build === 'sleek') ? 'sleek' : 'standard' };
    for (const [k, [, , def]] of Object.entries(SHAPE_RANGES)) {
      const [lo, hi] = SHAPE_LIMITS[k];
      const v = raw.shape && typeof raw.shape[k] === 'number' ? raw.shape[k] : def;
      shape[k] = clamp(v, lo, hi);
    }

    const regions = (raw.regions || []).filter((r) => r && !r._hidden).map((r) => {
      const fill = parseHexColor(r.fill) || { r: 1, g: 1, b: 1, a: 1 };
      const alpha = typeof r.alpha === 'number' ? clamp(r.alpha, 0, 1) : 1;
      const anchors = r.anchors.map((a) => ({
        x: clamp(a.x, -400, 400),
        y: clamp(a.y, -400, 400),
        inX: clamp(a.inX !== undefined ? a.inX : a.x, -400, 400),
        inY: clamp(a.inY !== undefined ? a.inY : a.y, -400, 400),
        outX: clamp(a.outX !== undefined ? a.outX : a.x, -400, 400),
        outY: clamp(a.outY !== undefined ? a.outY : a.y, -400, 400)
      }));
      return {
        space: r.space,
        fill: { ...fill, a: fill.a * alpha },
        anchors,
        flat: flattenRegion(anchors)
      };
    });

    const marks = (raw.marks || []).filter((m) => m && !m._hidden).map((m) => {
      const baseCol = m.color ? parseHexColor(m.color) : pal.stripes;
      const col = baseCol ? Object.assign({}, baseCol) : { r: 0.2, g: 0.2, b: 0.2, a: 1 };
      const alpha = typeof m.alpha === 'number' ? clamp(m.alpha, 0, 1) : 1;
      col.a *= alpha;
      const brush = VALID_BRUSHES.includes(m.brush) ? m.brush : 'round';
      const softness = typeof m.softness === 'number' ? clamp(m.softness, 0, 1) : 0.65;
      return {
        space: m.space,
        stroke: m.kind === 'stroke',
        width: m.kind === 'stroke' ? clamp(typeof m.width === 'number' ? m.width : 2, 0.2, 24) : 0,
        brush,
        softness,
        color: col,
        points: m.points.map(([x, y]) => ({ x: clamp(x, -400, 400), y: clamp(y, -400, 400) }))
      };
    });

    const partGradients = {};
    if (raw.partGradients && typeof raw.partGradients === 'object') {
      for (const sp of VALID_SPACES) {
        const g = raw.partGradients[sp];
        if (g && isValidHex(g.from) && isValidHex(g.to)) {
          partGradients[sp] = {
            from: parseHexColor(g.from),
            to: parseHexColor(g.to),
            stop: typeof g.stop === 'number' ? clamp(g.stop, 0.1, 0.9) : 0.5
          };
        }
      }
    }

    const partTextures = {};
    if (raw.partTextures && typeof raw.partTextures === 'object') {
      for (const k of PART_TEXTURE_KEYS) {
        const val = raw.partTextures[k];
        if (val && pngInfo(val)) partTextures[k] = stripDataUrl(val);
      }
    }
    const pto = raw.partTextureOptions && typeof raw.partTextureOptions === 'object' ? raw.partTextureOptions : {};
    const partTextureOptions = {
      hideDefaultPupil: Boolean(pto.hideDefaultPupil),
      hideDefaultNose: Boolean(pto.hideDefaultNose),
      hideDefaultMouth: Boolean(pto.hideDefaultMouth),
      irisOpacity: typeof pto.irisOpacity === 'number' && Number.isFinite(pto.irisOpacity) ? clamp(pto.irisOpacity, 0, 1) : 1,
      pupilOpacity: typeof pto.pupilOpacity === 'number' && Number.isFinite(pto.pupilOpacity) ? clamp(pto.pupilOpacity, 0, 1) : 1
    };
    const livePartTextures = raw._livePartTextures && typeof raw._livePartTextures === 'object' ? raw._livePartTextures : null;
    const livePartTextureRev = raw._livePartTextureRev && typeof raw._livePartTextureRev === 'object' ? raw._livePartTextureRev : null;

    const resolved = {
      name: (raw.name || '未命名皮肤').trim().slice(0, 40),
      author: skinAuthor(raw.author),
      palette: pal,
      shape,
      partGradients,
      partTextures,
      partTextureOptions,
      _livePartTextures: livePartTextures,
      _livePartTextureRev: livePartTextureRev,
      headSurface: raw.headSurface === 'plane' ? 'plane' : 'dome',
      renderStyle: (raw.renderStyle === 'douni' || raw.renderStyle === 'dazed' || raw.renderStyle === 'damiao' || raw.renderStyle === 'naimi' || raw.renderStyle === 'beagle') ? raw.renderStyle : 'standard',
      typingStyle: raw.typingStyle === 'douni' ? 'douni' : 'standard',
      // "legs" (default): sitting front legs tinted with palette.legs; "chest": built-in coat look
      idleLegsTinted: raw.idleLegs !== 'chest',
      regions,
      marks,
      decorations: (raw.decorations || []).filter((d) => d && DECO_ANCHORS.includes(d.anchor) && pngInfo(d.png)).slice(0, 8).map((d) => {
        const bounds = decorationBounds(d.anchor);
        const card = global.KuroDecorations?.currentCard(d.countdown, d.offworkTime);
        const out = {
          png: card ? card.png : stripDataUrl(d.png),
          anchor: d.anchor,
          offsetX: clamp(typeof d.offsetX === 'number' ? d.offsetX : 0, bounds.minX, bounds.maxX),
          offsetY: clamp(typeof d.offsetY === 'number' ? d.offsetY : 0, bounds.minY, bounds.maxY),
          scale: clamp(typeof d.scale === 'number' ? d.scale : 1, 0.05, 4),
          rotation: clamp(typeof d.rotation === 'number' ? d.rotation : 0, -180, 180)
        };
        const photoHead = normalizedPhotoHead(d);
        if (photoHead) out.photoHead = photoHead;
        if (card) out.countdown = card.countdown;
        if (card?.countdown === 'offwork') out.offworkTime = global.KuroDecorations.offworkTime(d.offworkTime);
        const pendant = normalizePendant(d.pendant, d.anchor);
        if (pendant) out.pendant = pendant;
        return out;
      }),
      colorpoint: Boolean(pal.points)
    };
    const photo=photoLayer(raw);
    if(photo && resolved.renderStyle==='standard'){
      resolved.hasPhotoHead=true;
      resolved.photoCoat=photo.photoHead?.coat===true&&!!resolved.partTextures.body;
      const head=resolved.decorations.find(d=>d.png===stripDataUrl(photo.png)&&d.anchor==='face');
      if(head){
        head.photoHead ||= {version:1,noseX:.5,noseY:.62};
        resolved.decorations=[head,...resolved.decorations.filter(d=>d!==head&&!d.photoHead)];
      }
      resolved.regions=resolved.regions.filter(r=>!isPhotoFacePart(r.space));
      resolved.marks=resolved.marks.filter(r=>!isPhotoFacePart(r.space));
      delete resolved.partGradients.head;
      for(const k of Object.keys(resolved.partTextures))if(isPhotoFacePart(k))delete resolved.partTextures[k];
      resolved.palette.headBody=null;
    }
    resolved.hasPartTexture = (key) => !(resolved.hasPhotoHead && isPhotoFacePart(key)) && Boolean(
      (resolved._livePartTextures && resolved._livePartTextures[key]) || resolved.partTextures[key]
    );
    resolved.hasPartArt = (space) =>
      resolved.hasPartTexture(space)
      || resolved.regions.some((r) => r.space === space)
      || resolved.marks.some((m) => m.space === space);
    return resolved;
  }

  // Produce a clean, minimal, spec-strict .kurocat v1 JSON object for export
  function sanitizeForExport(raw, previewBase64) {
    const clean = {
      formatVersion: 1,
      name: ((raw.name || '我的小猫').trim() || '我的小猫').slice(0, 40)
    };
    clean.author = skinAuthor(raw.author);

    clean.palette = {};
    for (const k of PALETTE_KEYS) {
      const v = raw.palette && raw.palette[k];
      if (!isValidHex(v)) continue;
      // Omit fully transparent nose so all desktop versions cleanly hide the default nose
      // and reveal any hand-painted multi-color nose marks underneath.
      if (k === 'nose') {
        const parsed = parseHexColor(v);
        if (parsed && parsed.a < 0.01) continue;
      }
      clean.palette[k] = v.toUpperCase();
    }
    if (!clean.palette.body) clean.palette.body = '#161618';

    const shape = {};
    if (raw.shape && raw.shape.build === 'sleek') shape.build = 'sleek';
    else shape.build = 'standard';
    for (const [k, [, , def]] of Object.entries(SHAPE_RANGES)) {
      const [lo, hi] = SHAPE_LIMITS[k];
      const v = raw.shape && typeof raw.shape[k] === 'number' ? clamp(raw.shape[k], lo, hi) : def;
      if (Math.abs(v - def) > 0.004) shape[k] = round2(v);
    }
    clean.shape = shape;
    clean.headSurface = raw.headSurface === 'plane' ? 'plane' : 'dome';
    if (raw.renderStyle === 'douni' || raw.renderStyle === 'dazed' || raw.renderStyle === 'damiao' || raw.renderStyle === 'naimi' || raw.renderStyle === 'beagle') clean.renderStyle = raw.renderStyle;
    if (raw.typingStyle === 'douni') clean.typingStyle = 'douni';
    if (raw.idleLegs === 'chest') clean.idleLegs = 'chest';

    if (raw.regions && raw.regions.length > 0) {
      // Unknown spaces and hidden workshop layers are dropped, never re-labelled.
      clean.regions = raw.regions.filter((r) => r && !r._hidden && VALID_SPACES.includes(r.space)).slice(0, 64).map((r) => {
        const out = {
          space: r.space,
          fill: isValidHex(r.fill) ? r.fill.toUpperCase() : '#FAF6EE',
          anchors: r.anchors.slice(0, 128).map((a) => {
            const pt = { x: round2(clamp(a.x, -400, 400)), y: round2(clamp(a.y, -400, 400)) };
            if (a.inX !== undefined && (Math.abs(a.inX - a.x) > 0.05 || Math.abs(a.inY - a.y) > 0.05)) {
              pt.inX = round2(clamp(a.inX, -400, 400));
              pt.inY = round2(clamp(a.inY, -400, 400));
            }
            if (a.outX !== undefined && (Math.abs(a.outX - a.x) > 0.05 || Math.abs(a.outY - a.y) > 0.05)) {
              pt.outX = round2(clamp(a.outX, -400, 400));
              pt.outY = round2(clamp(a.outY, -400, 400));
            }
            return pt;
          })
        };
        if (typeof r.alpha === 'number' && r.alpha < 0.999) out.alpha = round2(clamp(r.alpha, 0, 1));
        return out;
      });
    }

    if (raw.marks && raw.marks.length > 0) {
      clean.marks = raw.marks.filter((m) => m && !m._hidden && VALID_SPACES.includes(m.space)).slice(0, MAX_MARKS).map((m) => {
        const out = {
          space: m.space,
          kind: m.kind === 'stroke' ? 'stroke' : 'polygon',
          color: isValidHex(m.color) ? m.color.toUpperCase() : (clean.palette.stripes || '#3A3A3A'),
          points: m.points.slice(0, 512).map(([x, y]) => [round2(clamp(x, -400, 400)), round2(clamp(y, -400, 400))])
        };
        if (typeof m.alpha === 'number' && m.alpha < 0.999) out.alpha = round2(clamp(m.alpha, 0, 1));
        if (out.kind === 'stroke') {
          out.width = round2(clamp(typeof m.width === 'number' ? m.width : 2.2, 0.2, 24));
          if (VALID_BRUSHES.includes(m.brush) && m.brush !== 'round') {
            out.brush = m.brush;
            if (typeof m.softness === 'number') out.softness = round2(clamp(m.softness, 0, 1));
          }
        }
        return out;
      });
    }

    if (raw.partGradients && typeof raw.partGradients === 'object') {
      const pgOut = {};
      let pgCount = 0;
      for (const sp of VALID_SPACES) {
        const g = raw.partGradients[sp];
        if (g && isValidHex(g.from) && isValidHex(g.to)) {
          pgOut[sp] = {
            from: g.from.toUpperCase(),
            to: g.to.toUpperCase(),
            stop: round2(clamp(typeof g.stop === 'number' ? g.stop : 0.5, 0.1, 0.9))
          };
          pgCount++;
        }
      }
      if (pgCount > 0) clean.partGradients = pgOut;
    }

    if (raw.decorations && raw.decorations.length > 0) {
      const decos = raw.decorations.filter((d) => d && DECO_ANCHORS.includes(d.anchor) && pngInfo(d.png)).slice(0, 8);
      if (decos.length) {
        clean.decorations = decos.map((d) => {
          const bounds = decorationBounds(d.anchor);
          const card = global.KuroDecorations?.currentCard(d.countdown, d.offworkTime);
          const out = {
            png: card ? card.png : stripDataUrl(d.png),
            anchor: d.anchor,
            offsetX: round2(clamp(typeof d.offsetX === 'number' ? d.offsetX : 0, bounds.minX, bounds.maxX)),
            offsetY: round2(clamp(typeof d.offsetY === 'number' ? d.offsetY : 0, bounds.minY, bounds.maxY)),
            scale: round2(clamp(typeof d.scale === 'number' ? d.scale : 1, 0.05, 4)),
            rotation: round2(clamp(typeof d.rotation === 'number' ? d.rotation : 0, -180, 180))
          };
          const photoHead = normalizedPhotoHead(d);
          if (photoHead) out.photoHead = photoHead;
          if (card) out.countdown = card.countdown;
          if (card?.countdown === 'offwork') out.offworkTime = global.KuroDecorations.offworkTime(d.offworkTime);
          const pendant = normalizePendant(d.pendant, d.anchor);
          if (pendant) out.pendant = pendant;
          return out;
        });
      }
    }

    if (raw.partTextures && typeof raw.partTextures === 'object') {
      const ptOut = {};
      let ptCount = 0;
      for (const k of PART_TEXTURE_KEYS) {
        const val = raw.partTextures[k];
        if (val && pngInfo(val)) {
          ptOut[k] = stripDataUrl(val);
          ptCount++;
        }
      }
      if (ptCount > 0) clean.partTextures = ptOut;
    }

    if (raw.partTextureOptions && typeof raw.partTextureOptions === 'object') {
      const ptoOut = {};
      let hasOpt = false;
      for (const k of ['hideDefaultPupil', 'hideDefaultNose', 'hideDefaultMouth']) {
        // A painted head may explicitly keep a live nose or mouth. Omitting
        // false would switch both off when re-opening the exported skin.
        if (raw.partTextureOptions[k] === true ||
            (clean.partTextures?.head && k !== 'hideDefaultPupil' && raw.partTextureOptions[k] === false)) {
          ptoOut[k] = raw.partTextureOptions[k];
          hasOpt = true;
        }
      }
      for (const k of ['irisOpacity', 'pupilOpacity']) {
        const v = raw.partTextureOptions[k];
        if (typeof v === 'number' && Number.isFinite(v) && v < 0.999) {
          ptoOut[k] = Math.round(clamp(v, 0, 1) * 100) / 100;
          hasOpt = true;
        }
      }
      if (hasOpt) clean.partTextureOptions = ptoOut;
    }

    if (previewBase64 && typeof previewBase64 === 'string') {
      clean.preview = previewBase64;
    }
    const need = requiredAppVersion(clean).version;
    clean.formatVersion = compareVersions(need, LAST_FORMAT1_APP_VERSION) > 0 ? 2 : 1;
    if (compareVersions(need, BASE_APP_VERSION) > 0) {
      // Keep it right after name/author in the file, where people look.
      const { formatVersion, name, author, ...rest } = clean;
      return Object.assign({ formatVersion, name }, author ? { author } : {}, { minAppVersion: need }, rest);
    }
    return clean;
  }

  // Reusable Bezier region & mark builders
  function makePresetRegion(kind, color) {
    const fill = color || '#FAF4EA';
    switch (kind) {
      case 'whiteBelly':
        return {
          _label: '白肚皮与围脖',
          space: 'body',
          fill,
          anchors: [
            { x: -34, y: -112, inX: -36, inY: -106, outX: -12, outY: -112 },
            { x: 34, y: -112, inX: 12, inY: -112, outX: 36, outY: -106 },
            { x: 38, y: -44, inX: 40, inY: -76, outX: 35, outY: -16 },
            { x: 0, y: 2, inX: 24, inY: 2, outX: -24, outY: 2 },
            { x: -38, y: -44, inX: -35, inY: -16, outX: -40, outY: -76 }
          ]
        };
      case 'blazeFace':
        return {
          _label: '八字白脸',
          space: 'head',
          fill,
          anchors: [
            { x: 0, y: -16, inX: -4, inY: -12, outX: 4, outY: -12 },
            { x: 14, y: 7, inX: 7, inY: -4, outX: 25, outY: 13 },
            { x: 40, y: 24, inX: 34, inY: 17, outX: 44, outY: 36 },
            { x: 0, y: 46, inX: 26, inY: 46, outX: -26, outY: 46 },
            { x: -40, y: 24, inX: -44, inY: 36, outX: -34, outY: 17 },
            { x: -14, y: 7, inX: -25, inY: 13, outX: -7, outY: -4 }
          ]
        };
      case 'muzzleWhite':
        return {
          _label: '圆润白嘴套',
          space: 'head',
          fill,
          anchors: [
            { x: 0, y: 3, inX: -15, inY: 3, outX: 15, outY: 3 },
            { x: 26, y: 18, inX: 26, inY: 8, outX: 27, outY: 30 },
            { x: 0, y: 44, inX: 18, inY: 44, outX: -18, outY: 44 },
            { x: -26, y: 18, inX: -27, inY: 30, outX: -26, outY: 8 }
          ]
        };
      case 'leftPatch':
        return {
          _label: '左额头花斑',
          space: 'head',
          fill: color || '#D9803B',
          anchors: [
            { x: -62, y: -56, inX: -62, inY: -36, outX: -32, outY: -56 },
            { x: 4, y: -54, inX: -14, inY: -54, outX: 8, outY: -32 },
            { x: -4, y: -12, inX: 2, inY: -22, outX: -14, outY: -2 },
            { x: -30, y: 8, inX: -18, inY: 6, outX: -46, outY: 12 },
            { x: -62, y: 4, inX: -54, inY: 10, outX: -62, outY: -24 }
          ]
        };
      case 'rightPatch':
        return {
          _label: '右额头花斑',
          space: 'head',
          fill: color || '#2C2725',
          anchors: [
            { x: -4, y: -54, inX: -8, inY: -32, outX: 18, outY: -56 },
            { x: 62, y: -56, inX: 34, inY: -56, outX: 62, outY: -24 },
            { x: 62, y: 6, inX: 62, inY: -18, outX: 52, outY: 12 },
            { x: 28, y: 10, inX: 44, inY: 12, outX: 16, outY: 4 },
            { x: 6, y: -14, inX: 14, inY: -4, outX: 0, outY: -26 }
          ]
        };
      case 'earTips':
        return [
          {
            _label: '左耳尖配色',
            space: 'leftEar',
            fill: color || '#B36324',
            anchors: [
              { x: -60, y: -42, inX: -60, inY: -42, outX: -20, outY: -38 },
              { x: 60, y: -42, inX: 20, inY: -38, outX: 60, outY: -42 },
              { x: 60, y: -118, inX: 60, inY: -118, outX: 60, outY: -118 },
              { x: -60, y: -118, inX: -60, inY: -118, outX: -60, outY: -118 }
            ]
          },
          {
            _label: '右耳尖配色',
            space: 'rightEar',
            fill: color || '#B36324',
            anchors: [
              { x: -60, y: -42, inX: -60, inY: -42, outX: -20, outY: -38 },
              { x: 60, y: -42, inX: 20, inY: -38, outX: 60, outY: -42 },
              { x: 60, y: -118, inX: 60, inY: -118, outX: 60, outY: -118 },
              { x: -60, y: -118, inX: -60, inY: -118, outX: -60, outY: -118 }
            ]
          }
        ];
      default:
        return null;
    }
  }

  function makeEllipseRegion(space, label, cx, cy, rx, ry, fill, alpha) {
    const k = 0.5523;
    const reg = {
      _label: label,
      space,
      fill,
      anchors: [
        { x: round2(cx), y: round2(cy - ry), inX: round2(cx - rx * k), inY: round2(cy - ry), outX: round2(cx + rx * k), outY: round2(cy - ry) },
        { x: round2(cx + rx), y: round2(cy), inX: round2(cx + rx), inY: round2(cy - ry * k), outX: round2(cx + rx), outY: round2(cy + ry * k) },
        { x: round2(cx), y: round2(cy + ry), inX: round2(cx + rx * k), inY: round2(cy + ry), outX: round2(cx - rx * k), outY: round2(cy + ry) },
        { x: round2(cx - rx), y: round2(cy), inX: round2(cx - rx), inY: round2(cy + ry * k), outX: round2(cx - rx), outY: round2(cy - ry * k) }
      ]
    };
    if (typeof alpha === 'number' && alpha < 0.999) reg.alpha = alpha;
    return reg;
  }

  function makeDragonLiSpec() {
    const dark = '#261E18';
    const midDark = '#3B2F25';
    const buff = '#F2E7D3';
    return {
      formatVersion: 1,
      name: '中华狸花猫',
      author: DEFAULT_AUTHOR,
      palette: {
        body: '#9D886E', bodyShade: '#7D6A53', belly: buff,
        legs: '#947E65', paws: '#89745C', pawPads: '#2B231E',
        earOuter: '#382E25', earInner: '#C9A393',
        nose: '#C86D5B', mouth: '#3D3027', iris: '#9BB946',
        tail: '#8D7860', tailTip: '#211B16', stripes: dark,
        outline: '#4D3F3258', whiskers: '#F5EFE4CC', crease: '#4A3C308A'
      },
      shape: { build: 'standard', bodyWidth: 1.04, cheekFullness: 1.05, earSize: 1.03, earPointiness: 1.06, pawStagger: 0 },
      headSurface: 'dome',
      regions: [
        // Deeper agouti dorsal mantle along upper back & flanks
        {
          _label: '背脊深褐底毛', space: 'body', fill: '#715D48', alpha: 0.48,
          anchors: [
            { x: -64, y: -116 }, { x: 64, y: -116 }, { x: 66, y: 12 },
            { x: 30, y: 8, inX: 46, inY: 10, outX: 28, outY: -46 },
            { x: 0, y: -82, inX: 16, inY: -82, outX: -16, outY: -82 },
            { x: -30, y: 8, inX: -28, inY: -46, outX: -46, outY: 10 },
            { x: -66, y: 12 }
          ]
        },
        // Warm cream-buff wild chest bib
        {
          _label: '浅米胸腹围脖', space: 'body', fill: buff, _fromBelly: true,
          anchors: [
            { x: -28, y: -108, inX: -30, inY: -102, outX: -10, outY: -108 },
            { x: 28, y: -108, inX: 10, inY: -108, outX: 30, outY: -102 },
            { x: 32, y: -42, inX: 34, inY: -74, outX: 30, outY: -14 },
            { x: 0, y: 2, inX: 20, inY: 2, outX: -20, outY: 2 },
            { x: -32, y: -42, inX: -30, inY: -14, outX: -34, outY: -74 }
          ]
        },
        // Signature pale cream eye-spectacle rings & peanut whisker pads
        makeEllipseRegion('head', '左眼浅米眼圈', -17.2, -2.0, 14.6, 13.0, buff, 0.72),
        makeEllipseRegion('head', '右眼浅米眼圈', 17.2, -2.0, 14.6, 13.0, buff, 0.72),
        {
          _label: '浅米花生嘴套', space: 'head', fill: '#F6EDE0',
          anchors: [
            { x: 0, y: 5, inX: -12, inY: 4, outX: 12, outY: 4 },
            { x: 21, y: 15, inX: 21, inY: 8, outX: 22, outY: 24 },
            { x: 0, y: 34, inX: 14, inY: 34, outX: -14, outY: 34 },
            { x: -21, y: 15, inX: -22, inY: 24, outX: -21, outY: 8 }
          ]
        },
        // Dark wild nose bridge bar
        makeEllipseRegion('head', '鼻梁棕褐绒毛', 0, 1.5, 5.2, 6.2, '#7D664E', 0.65)
      ],
      marks: [
        // Classic 5-prong Dragon Li forehead "M" + crown sweeps
        { space: 'head', kind: 'stroke', color: dark, alpha: 0.90, width: 2.7, points: [[-18, -16], [-15.5, -30], [-7.5, -20.5], [0, -32.5], [7.5, -20.5], [15.5, -30], [18, -16]] },
        { space: 'head', kind: 'stroke', color: dark, alpha: 0.80, width: 2.4, points: [[0, -33], [0, -41]] },
        { space: 'head', kind: 'stroke', color: midDark, alpha: 0.78, width: 2.3, points: [[-24, -22], [-21, -33], [-14, -39]] },
        { space: 'head', kind: 'stroke', color: midDark, alpha: 0.78, width: 2.3, points: [[24, -22], [21, -33], [14, -39]] },
        // Outer Cleopatra kohl eyeliner flicks
        { space: 'head', kind: 'stroke', color: dark, alpha: 0.88, width: 2.4, points: [[-29.2, -2.2], [-36.5, -5.2], [-43.0, -3.0]] },
        { space: 'head', kind: 'stroke', color: dark, alpha: 0.88, width: 2.4, points: [[29.2, -2.2], [36.5, -5.2], [43.0, -3.0]] },
        // Double mackerel cheek swirls
        { space: 'head', kind: 'stroke', color: dark, alpha: 0.80, width: 2.3, points: [[-28.5, 5.5], [-36.5, 9.2], [-44.5, 7.2]] },
        { space: 'head', kind: 'stroke', color: midDark, alpha: 0.74, width: 2.1, points: [[-26.0, 13.5], [-35.0, 17.5], [-43.0, 15.8]] },
        { space: 'head', kind: 'stroke', color: dark, alpha: 0.80, width: 2.3, points: [[28.5, 5.5], [36.5, 9.2], [44.5, 7.2]] },
        { space: 'head', kind: 'stroke', color: midDark, alpha: 0.74, width: 2.1, points: [[26.0, 13.5], [35.0, 17.5], [43.0, 15.8]] },
        // Double broken tabby chest necklaces
        { space: 'body', kind: 'stroke', color: dark, alpha: 0.80, width: 2.7, points: [[-27, -69], [-14, -62], [0, -60], [14, -62], [27, -69]] },
        { space: 'body', kind: 'stroke', color: midDark, alpha: 0.74, width: 2.6, points: [[-30, -55], [-16, -48], [-5, -46.5]] },
        { space: 'body', kind: 'stroke', color: midDark, alpha: 0.74, width: 2.6, points: [[5, -46.5], [16, -48], [30, -55]] },
        // Mackerel fishbone flank stripes (left & right)
        { space: 'body', kind: 'stroke', color: dark, alpha: 0.82, width: 3.3, points: [[-52, -52], [-43, -50], [-34, -45]] },
        { space: 'body', kind: 'stroke', color: dark, alpha: 0.82, width: 3.4, points: [[-53, -37], [-43, -35], [-33, -29]] },
        { space: 'body', kind: 'stroke', color: dark, alpha: 0.80, width: 3.3, points: [[-52, -22], [-42, -20], [-33, -14]] },
        { space: 'body', kind: 'stroke', color: midDark, alpha: 0.75, width: 3.0, points: [[-50, -8], [-41, -6], [-33, -2]] },
        { space: 'body', kind: 'stroke', color: dark, alpha: 0.82, width: 3.3, points: [[52, -52], [43, -50], [34, -45]] },
        { space: 'body', kind: 'stroke', color: dark, alpha: 0.82, width: 3.4, points: [[53, -37], [43, -35], [33, -29]] },
        { space: 'body', kind: 'stroke', color: dark, alpha: 0.80, width: 3.3, points: [[52, -22], [42, -20], [33, -14]] },
        { space: 'body', kind: 'stroke', color: midDark, alpha: 0.75, width: 3.0, points: [[50, -8], [41, -6], [33, -2]] },
        // Forearm & hind-leg tabby bracelets
        ...makeArmRingMarks(dark, 0.82, 3, 2.9),
        { space: 'hindLeg', kind: 'stroke', color: dark, alpha: 0.80, width: 3.0, points: [[34, -11], [36.5, 0], [34, 11]] },
        { space: 'hindLeg', kind: 'stroke', color: dark, alpha: 0.80, width: 3.0, points: [[60, -11], [62.5, 0], [60, 11]] },
        // 5 bold raccoon/tiger tail rings
        { space: 'tail', kind: 'stroke', color: dark, alpha: 0.82, width: 3.5, points: [[18, -9], [18, 9]] },
        { space: 'tail', kind: 'stroke', color: dark, alpha: 0.85, width: 3.8, points: [[34, -9], [34, 9]] },
        { space: 'tail', kind: 'stroke', color: dark, alpha: 0.88, width: 4.0, points: [[50, -9], [50, 9]] },
        { space: 'tail', kind: 'stroke', color: dark, alpha: 0.90, width: 4.2, points: [[66, -9], [66, 9]] },
        { space: 'tail', kind: 'stroke', color: dark, alpha: 0.92, width: 4.4, points: [[80, -9], [80, 9]] }
      ]
    };
  }

  function makeTortoiseshellSpec() {
    const gold = '#EDA34C';
    const honey = '#F6C97E';
    const rust = '#BD5924';
    return {
      formatVersion: 1,
      name: '琥珀玳瑁猫',
      author: DEFAULT_AUTHOR,
      palette: {
        body: '#241E1C', bodyShade: '#181412',
        legs: '#241E1C', paws: '#E69A48', pawPads: '#3A2925',
        earOuter: '#241E1C', earInner: '#C98F82',
        nose: '#D97868', mouth: '#9E7868', iris: '#E59B34',
        tail: '#241E1C', tailTip: '#EC9E46',
        outline: '#4A382E52', whiskers: '#EFE6D8B8', crease: '#6E523E78'
      },
      shape: { build: 'standard', bodyWidth: 1.06, cheekFullness: 1.07, pawStagger: 0 },
      headSurface: 'dome',
      regions: [
        // Iconic asymmetric split-face ("阴阳脸") golden half-blaze reaching right cheek edge cleanly
        {
          _label: '阴阳脸暖金半面', space: 'head', fill: gold, alpha: 0.94,
          anchors: [
            { x: 0.5, y: -42, inX: 0, inY: -22, outX: 22, outY: -44 },
            { x: 58, y: -24, inX: 40, inY: -40, outX: 64, outY: -6 },
            { x: 60, y: 18, inX: 64, inY: 4, outX: 46, outY: 32 },
            { x: 1.5, y: 38, inX: 24, inY: 38, outX: 0.5, outY: 20 }
          ]
        },
        makeEllipseRegion('head', '右颊蜜糖高光', 18, 12, 12, 9.5, honey, 0.82),
        // Left brow rust-amber flame + chin fleck
        makeEllipseRegion('head', '左眉琥珀火斑', -22, -20, 14, 9, rust, 0.90),
        makeEllipseRegion('head', '左腮碎金斑', -32, 10, 9.5, 7, gold, 0.85),
        makeEllipseRegion('head', '下巴蜜金斑', -6, 25, 9, 6, honey, 0.88),
        // Mottled left ear & right ear tip
        {
          _label: '左耳琥珀玳瑁斑', space: 'leftEar', fill: gold, alpha: 0.92,
          anchors: [{ x: -56, y: -14 }, { x: 46, y: -36 }, { x: 48, y: -115 }, { x: -56, y: -115 }]
        },
        {
          _label: '右耳尖赤金斑', space: 'rightEar', fill: rust, alpha: 0.90,
          anchors: [{ x: -48, y: -56 }, { x: 52, y: -48 }, { x: 52, y: -118 }, { x: -48, y: -118 }]
        },
        // Mottled tortoiseshell body patches (amber, rust & honey)
        makeEllipseRegion('body', '胸口蜜金火焰', 4, -68, 18, 14, honey, 0.88),
        makeEllipseRegion('body', '左肩赤金斑', -34, -64, 18, 16, rust, 0.90),
        makeEllipseRegion('body', '左腹琥珀斑', -26, -28, 20, 15, gold, 0.88),
        makeEllipseRegion('body', '右腰琥珀大斑', 32, -46, 22, 18, gold, 0.90),
        makeEllipseRegion('body', '右胯赤橘斑', 26, -16, 17, 13, rust, 0.88),
        makeEllipseRegion('body', '肚皮碎金斑', -6, -14, 13, 10, honey, 0.82)
      ],
      marks: [
        // Feathered mottled fur strokes blending black, amber & honey across coat, limbs & tail
        { space: 'head', kind: 'stroke', color: rust, alpha: 0.82, width: 4.2, points: [[8, -26], [18, -20], [28, -12]] },
        { space: 'head', kind: 'stroke', color: honey, alpha: 0.80, width: 3.4, points: [[-16, -24], [-24, -18], [-30, -13]] },
        { space: 'body', kind: 'stroke', color: honey, alpha: 0.82, width: 4.6, points: [[-38, -54], [-26, -48], [-16, -44]] },
        { space: 'body', kind: 'stroke', color: rust, alpha: 0.84, width: 4.8, points: [[18, -58], [30, -52], [42, -42]] },
        { space: 'body', kind: 'stroke', color: honey, alpha: 0.78, width: 4.0, points: [[20, -28], [32, -24], [40, -18]] },
        { space: 'leftArm', kind: 'stroke', color: gold, alpha: 0.78, width: 5.6, points: [[34, -9], [38, 0], [35, 9]] },
        { space: 'leftArm', kind: 'stroke', color: rust, alpha: 0.76, width: 5.0, points: [[60, 8], [63, 0], [60, -8]] },
        { space: 'rightArm', kind: 'stroke', color: rust, alpha: 0.78, width: 5.4, points: [[28, 8], [32, 0], [29, -8]] },
        { space: 'rightArm', kind: 'stroke', color: honey, alpha: 0.78, width: 5.0, points: [[56, -8], [60, 0], [57, 8]] },
        { space: 'hindLeg', kind: 'stroke', color: gold, alpha: 0.86, width: 5.0, points: [[30, -8], [44, 3], [58, 8]] },
        { space: 'tail', kind: 'stroke', color: rust, alpha: 0.88, width: 5.5, points: [[22, -7], [34, 6]] },
        { space: 'tail', kind: 'stroke', color: gold, alpha: 0.90, width: 5.8, points: [[48, 7], [62, -6]] },
        { space: 'tail', kind: 'stroke', color: honey, alpha: 0.88, width: 5.2, points: [[70, -6], [80, 6]] }
      ]
    };
  }

  function makeGoldenShadedSpec() {
    const liner = '#3D2618';
    const brow = '#B87430';
    return {
      formatVersion: 1,
      name: '招财金渐层',
      author: DEFAULT_AUTHOR,
      palette: {
        body: '#E8B878', bodyShade: '#F6E2C1', belly: '#FCF2DE',
        legs: '#F2D2A2', paws: '#FDF5E6', pawPads: '#4A3122',
        earOuter: '#D89E56', earInner: '#F3C5BA',
        nose: '#D97468', mouth: '#78513B', iris: '#76B882',
        tail: '#E4AE68', tailTip: '#4E311E', stripes: brow,
        outline: '#BA8F5C52', whiskers: '#FFFBF2CC', crease: '#B5895772'
      },
      partGradients: {
        head: { from: '#DC9E54', to: '#FBF0DA', stop: 0.68 },
        body: { from: '#E4AF6C', to: '#FDF3E1', stop: 0.62 },
        leftArm: { from: '#EDD0A0', to: '#FDF5E6', stop: 0.68 },
        rightArm: { from: '#EDD0A0', to: '#FDF5E6', stop: 0.68 },
        tail: { from: '#E4AE66', to: '#563722', stop: 0.74 }
      },
      shape: { build: 'standard', bodyWidth: 1.11, cheekFullness: 1.14, earSize: 0.95, earPointiness: 0.80, tailThickness: 1.22, pawStagger: 0 },
      headSurface: 'dome',
      regions: [
        ...makePresetRegion('earTips', '#7E4E28').map((r) => Object.assign(r, { alpha: 0.42 })),
        // Warm golden-apricot dorsal shading along back & shoulders
        {
          _label: '暖金背毛晕染', space: 'body', fill: '#D18E42', alpha: 0.24,
          anchors: [
            { x: -64, y: -116 }, { x: 64, y: -116 }, { x: 64, y: -32 },
            { x: 26, y: -26, inX: 46, inY: -26, outX: 16, outY: -26 },
            { x: 0, y: -64, inX: 14, inY: -64, outX: -14, outY: -64 },
            { x: -26, y: -26, inX: -16, inY: -26, outX: -46, outY: -26 },
            { x: -64, y: -32 }
          ]
        },
        Object.assign(makePresetRegion('whiteBelly', '#FCF2DE'), { _fromBelly: true, alpha: 0.82 }),
        makeEllipseRegion('head', '左眼奶油微光', -17.2, -2.0, 13.8, 12.4, '#FDF5E6', 0.48),
        makeEllipseRegion('head', '右眼奶油微光', 17.2, -2.0, 13.8, 12.4, '#FDF5E6', 0.48),
        Object.assign(makePresetRegion('muzzleWhite', '#FDF5E6'), { alpha: 0.78 }),
        makeEllipseRegion('head', '左颊杏桃腮红', -27, 11.5, 7.6, 4.2, '#F0A48C', 0.28),
        makeEllipseRegion('head', '右颊杏桃腮红', 27, 11.5, 7.6, 4.2, '#F0A48C', 0.28)
      ],
      marks: [
        // NY12 signature smooth cat-eye dark espresso upper-outer eyeliner
        { space: 'head', kind: 'stroke', color: liner, alpha: 0.78, width: 2.0, points: [[-8.2, -9.8], [-17.2, -13.0], [-26.2, -9.4], [-29.8, -3.4], [-33.6, -5.0]] },
        { space: 'head', kind: 'stroke', color: liner, alpha: 0.78, width: 2.0, points: [[8.2, -9.8], [17.2, -13.0], [26.2, -9.4], [29.8, -3.4], [33.6, -5.0]] },
        // Soft subtle golden forehead M-whisper
        { space: 'head', kind: 'stroke', color: brow, alpha: 0.30, width: 2.2, points: [[-10, -32], [-8.5, -24], [-6.5, -17]] },
        { space: 'head', kind: 'stroke', color: brow, alpha: 0.32, width: 2.4, points: [[0, -33], [0, -24], [0, -16]] },
        { space: 'head', kind: 'stroke', color: brow, alpha: 0.30, width: 2.2, points: [[10, -32], [8.5, -24], [6.5, -17]] },
        { space: 'head', kind: 'stroke', color: brow, alpha: 0.24, width: 1.8, points: [[-40, 4], [-34, 6.5]] },
        { space: 'head', kind: 'stroke', color: brow, alpha: 0.24, width: 1.8, points: [[40, 4], [34, 6.5]] },
        { space: 'tail', kind: 'stroke', color: '#6E4526', alpha: 0.30, width: 3.4, points: [[56, -9], [56, 9]] },
        { space: 'tail', kind: 'stroke', color: '#5A361D', alpha: 0.36, width: 3.6, points: [[72, -9], [72, 9]] }
      ]
    };
  }

  function makeSilverShadedSpec() {
    const liner = '#2E333C';
    const silver = '#6E7785';
    return {
      formatVersion: 1,
      name: '仙气银渐层',
      author: DEFAULT_AUTHOR,
      palette: {
        body: '#E3E7EE', bodyShade: '#F5F7FA', belly: '#FCFDFE',
        legs: '#E8ECF2', paws: '#FCFDFE', pawPads: '#404550',
        earOuter: '#9BA4B2', earInner: '#EEC5CE',
        nose: '#DE7F8C', mouth: '#5D6470', iris: '#6FB8A2',
        tail: '#C4CBD6', tailTip: '#444A54', stripes: silver,
        outline: '#8E97A652', whiskers: '#828B99A8', crease: '#939CA970'
      },
      partGradients: {
        head: { from: '#B1BAC8', to: '#FAFBFD', stop: 0.64 },
        body: { from: '#BAC2CF', to: '#FAFBFD', stop: 0.58 },
        leftArm: { from: '#CFD6E0', to: '#FCFDFE', stop: 0.68 },
        rightArm: { from: '#CFD6E0', to: '#FCFDFE', stop: 0.68 },
        tail: { from: '#C8CFD9', to: '#464D58', stop: 0.72 }
      },
      shape: { build: 'standard', bodyWidth: 1.11, cheekFullness: 1.14, earSize: 0.95, earPointiness: 0.82, tailThickness: 1.24, pawStagger: 0 },
      headSurface: 'dome',
      regions: [
        ...makePresetRegion('earTips', '#565E6A').map((r) => Object.assign(r, { alpha: 0.45 })),
        // Translucent silver-mist dorsal saddle for soft 3D volume
        {
          _label: '银雾背毛晕染', space: 'body', fill: '#8B95A4', alpha: 0.25,
          anchors: [
            { x: -64, y: -116 }, { x: 64, y: -116 }, { x: 64, y: -32 },
            { x: 26, y: -26, inX: 46, inY: -26, outX: 16, outY: -26 },
            { x: 0, y: -64, inX: 14, inY: -64, outX: -14, outY: -64 },
            { x: -26, y: -26, inX: -16, inY: -26, outX: -46, outY: -26 },
            { x: -64, y: -32 }
          ]
        },
        Object.assign(makePresetRegion('whiteBelly', '#FCFDFE'), { _fromBelly: true, alpha: 0.86 }),
        makeEllipseRegion('head', '左眼雪白眼圈', -17.2, -2.0, 13.8, 12.4, '#FFFFFF', 0.68),
        makeEllipseRegion('head', '右眼雪白眼圈', 17.2, -2.0, 13.8, 12.4, '#FFFFFF', 0.68),
        Object.assign(makePresetRegion('muzzleWhite', '#FFFFFF'), { alpha: 0.82 }),
        makeEllipseRegion('head', '左颊樱粉腮红', -27, 11.5, 7.6, 4.2, '#F2A9B8', 0.26),
        makeEllipseRegion('head', '右颊樱粉腮红', 27, 11.5, 7.6, 4.2, '#F2A9B8', 0.26)
      ],
      marks: [
        // NS11 signature smooth charcoal-black cat-eye eyeliner framing both emerald eyes
        { space: 'head', kind: 'stroke', color: liner, alpha: 0.82, width: 2.1, points: [[-8.2, -9.8], [-17.2, -13.0], [-26.2, -9.4], [-29.8, -3.4], [-33.8, -5.2]] },
        { space: 'head', kind: 'stroke', color: liner, alpha: 0.82, width: 2.1, points: [[8.2, -9.8], [17.2, -13.0], [26.2, -9.4], [29.8, -3.4], [33.8, -5.2]] },
        // Delicate silver-tipped forehead whisper
        { space: 'head', kind: 'stroke', color: silver, alpha: 0.30, width: 2.1, points: [[-10, -32], [-8.5, -24], [-6.5, -17]] },
        { space: 'head', kind: 'stroke', color: silver, alpha: 0.32, width: 2.3, points: [[0, -33], [0, -24], [0, -16]] },
        { space: 'head', kind: 'stroke', color: silver, alpha: 0.30, width: 2.1, points: [[10, -32], [8.5, -24], [6.5, -17]] },
        { space: 'head', kind: 'stroke', color: silver, alpha: 0.24, width: 1.8, points: [[-40, 4], [-34, 6.5]] },
        { space: 'head', kind: 'stroke', color: silver, alpha: 0.24, width: 1.8, points: [[40, 4], [34, 6.5]] },
        { space: 'tail', kind: 'stroke', color: '#58606B', alpha: 0.30, width: 3.4, points: [[56, -9], [56, 9]] },
        { space: 'tail', kind: 'stroke', color: '#474E58', alpha: 0.38, width: 3.6, points: [[72, -9], [72, 9]] }
      ]
    };
  }

  function makeBengalSpec() {
    const spotFill = '#B35920';
    const ringDark = '#2B1B10';
    const rosettes = [];
    const rosetteMarks = [];
    const addRosette = (space, label, cx, cy, rx, ry, dir) => {
      rosettes.push(makeEllipseRegion(space, label, cx, cy, rx, ry, spotFill, 0.85));
      const s = dir || 1;
      rosetteMarks.push({
        space, kind: 'stroke', color: ringDark, alpha: 0.88, width: 2.6,
        points: [
          [round2(cx - s * rx * 0.45), round2(cy - ry * 0.95)],
          [round2(cx + s * rx * 0.95), round2(cy - ry * 0.35)],
          [round2(cx + s * rx * 0.85), round2(cy + ry * 0.60)],
          [round2(cx - s * rx * 0.30), round2(cy + ry * 0.95)]
        ]
      });
    };
    addRosette('body', '左肩玫瑰豹纹', -36, -68, 7.5, 5.8, -1);
    addRosette('body', '左肋玫瑰豹纹', -44, -44, 8.8, 6.5, -1);
    addRosette('body', '左腰玫瑰豹纹', -38, -20, 8.2, 6.0, -1);
    addRosette('body', '左下腹豹斑', -45, -2, 6.5, 5.0, -1);
    addRosette('body', '右肩玫瑰豹纹', 36, -68, 7.5, 5.8, 1);
    addRosette('body', '右肋玫瑰豹纹', 44, -44, 8.8, 6.5, 1);
    addRosette('body', '右腰玫瑰豹纹', 38, -20, 8.2, 6.0, 1);
    addRosette('body', '右下腹豹斑', 45, -2, 6.5, 5.0, 1);

    return {
      formatVersion: 1,
      name: '孟加拉豹猫',
      author: DEFAULT_AUTHOR,
      palette: {
        body: '#E39E49', bodyShade: '#CC822E', belly: '#FAF0DC',
        legs: '#DF9843', paws: '#D48A37', pawPads: '#2E1E14',
        earOuter: '#4A2B18', earInner: '#DDA693',
        nose: '#CC6A56', mouth: '#452A1A', iris: '#7EC244',
        tail: '#DA923D', tailTip: '#24160D', stripes: ringDark,
        outline: '#693E1E55', whiskers: '#FAF3E6CC', crease: '#6E422082'
      },
      shape: { build: 'sleek', bodyWidth: 1.05, cheekFullness: 1.02, earSize: 1.05, tailLength: 1.08, pawStagger: 0 },
      headSurface: 'dome',
      regions: [
        {
          _label: '象牙白猎豹胸腹', space: 'body', fill: '#FAF0DC', _fromBelly: true,
          anchors: [
            { x: -24, y: -106, inX: -26, inY: -100, outX: -8, outY: -106 },
            { x: 24, y: -106, inX: 8, inY: -106, outX: 26, outY: -100 },
            { x: 27, y: -42, inX: 28, inY: -72, outX: 25, outY: -14 },
            { x: 0, y: 2, inX: 16, inY: 2, outX: -16, outY: 2 },
            { x: -27, y: -42, inX: -25, inY: -14, outX: -28, outY: -72 }
          ]
        },
        makeEllipseRegion('head', '左眼象牙眼圈', -17.2, -2.0, 14.0, 12.6, '#FAF0DC', 0.72),
        makeEllipseRegion('head', '右眼象牙眼圈', 17.2, -2.0, 14.0, 12.6, '#FAF0DC', 0.72),
        makePresetRegion('muzzleWhite', '#FBF3E3'),
        ...rosettes
      ],
      marks: [
        { space: 'head', kind: 'stroke', color: ringDark, alpha: 0.88, width: 2.6, points: [[-17, -16], [-14, -29], [-7, -20], [0, -32], [7, -20], [14, -29], [17, -16]] },
        { space: 'head', kind: 'stroke', color: spotFill, alpha: 0.85, width: 3.4, points: [[-24, -26], [-20, -36]] },
        { space: 'head', kind: 'stroke', color: spotFill, alpha: 0.85, width: 3.4, points: [[24, -26], [20, -36]] },
        { space: 'head', kind: 'stroke', color: ringDark, alpha: 0.88, width: 2.3, points: [[-29, -2], [-37, -5], [-43, -2]] },
        { space: 'head', kind: 'stroke', color: ringDark, alpha: 0.88, width: 2.3, points: [[29, -2], [37, -5], [43, -2]] },
        { space: 'head', kind: 'stroke', color: ringDark, alpha: 0.82, width: 2.2, points: [[-28, 7], [-37, 11], [-44, 9]] },
        { space: 'head', kind: 'stroke', color: ringDark, alpha: 0.82, width: 2.2, points: [[28, 7], [37, 11], [44, 9]] },
        // Chest spots
        { space: 'body', kind: 'stroke', color: ringDark, alpha: 0.75, width: 3.6, points: [[-12, -58], [-10, -57]] },
        { space: 'body', kind: 'stroke', color: ringDark, alpha: 0.75, width: 3.6, points: [[0, -54], [2, -53]] },
        { space: 'body', kind: 'stroke', color: ringDark, alpha: 0.75, width: 3.6, points: [[12, -58], [10, -57]] },
        { space: 'body', kind: 'stroke', color: ringDark, alpha: 0.72, width: 3.4, points: [[-8, -38], [-6, -37]] },
        { space: 'body', kind: 'stroke', color: ringDark, alpha: 0.72, width: 3.4, points: [[8, -38], [6, -37]] },
        ...rosetteMarks,
        ...makeArmRingMarks(ringDark, 0.82, 3, 2.8),
        { space: 'hindLeg', kind: 'stroke', color: ringDark, alpha: 0.82, width: 3.2, points: [[32, -9], [36, 0], [32, 9]] },
        { space: 'hindLeg', kind: 'stroke', color: ringDark, alpha: 0.82, width: 3.2, points: [[58, -9], [62, 0], [58, 9]] },
        { space: 'tail', kind: 'stroke', color: spotFill, alpha: 0.88, width: 5.2, points: [[24, -4], [28, 4]] },
        { space: 'tail', kind: 'stroke', color: ringDark, alpha: 0.88, width: 3.6, points: [[29, -8], [29, 8]] },
        { space: 'tail', kind: 'stroke', color: spotFill, alpha: 0.88, width: 5.2, points: [[48, 4], [52, -4]] },
        { space: 'tail', kind: 'stroke', color: ringDark, alpha: 0.88, width: 3.8, points: [[54, -8], [54, 8]] },
        { space: 'tail', kind: 'stroke', color: ringDark, alpha: 0.92, width: 4.2, points: [[74, -9], [74, 9]] }
      ]
    };
  }

  function makeBlueBicolorSpec() {
    const bshBlue = '#7B8796';
    const bshDeep = '#677382';
    const milk = '#FAF8F4';
    return {
      formatVersion: 1,
      name: '正八字蓝白英短',
      author: DEFAULT_AUTHOR,
      palette: {
        body: milk, bodyShade: '#F1EFE9', belly: milk,
        legs: milk, paws: '#FFFFFF', pawPads: '#F0A4AE',
        earOuter: '#6E7A8A', earInner: '#EBBDC5',
        nose: '#EE97A3', mouth: '#857379', iris: '#E4AC46',
        tail: '#737F8F', tailTip: '#616C7B',
        outline: '#8D96A352', whiskers: '#9EA6B29E', crease: '#A6ADB878'
      },
      shape: { build: 'standard', bodyWidth: 1.10, cheekFullness: 1.13, earSize: 0.96, earPointiness: 0.84, tailThickness: 1.16, pawStagger: 0 },
      headSurface: 'dome',
      regions: [
        // Unified solid blue-grey crown opening cleanly into a wide symmetrical "正八字" inverted-V white face
        {
          _label: '正八字蓝灰头冠', space: 'head', fill: bshBlue,
          anchors: [
            { x: -64, y: -56 }, { x: 64, y: -56 },
            { x: 64, y: 6, inX: 64, inY: -20, outX: 61, outY: 12 },
            { x: 46, y: 17, inX: 58, inY: 14, outX: 36, outY: 17 },
            { x: 18, y: 5, inX: 27, inY: 13, outX: 11, outY: -5 },
            { x: 0, y: -20, inX: 6, inY: -12, outX: -6, outY: -12 },
            { x: -18, y: 5, inX: -11, inY: -5, outX: -27, outY: 13 },
            { x: -46, y: 17, inX: -36, inY: 17, outX: -58, outY: 14 },
            { x: -64, y: 6, inX: -61, inY: 12, outX: -64, outY: -20 }
          ]
        },
        // Soft plush blue-grey shoulder & flank mantle ("满背蓝白披风")
        {
          _label: '左侧蓝灰背毛披风', space: 'body', fill: bshBlue,
          anchors: [
            { x: -66, y: -102 }, { x: -30, y: -96, inX: -48, inY: -102, outX: -28, outY: -72 },
            { x: -32, y: -36, inX: -28, inY: -54, outX: -34, outY: -14 },
            { x: -24, y: 14, inX: -30, inY: 4, outX: -44, outY: 18 },
            { x: -66, y: 16 }
          ]
        },
        {
          _label: '右侧蓝灰背毛披风', space: 'body', fill: bshBlue,
          anchors: [
            { x: 30, y: -96, inX: 28, inY: -72, outX: 48, outY: -102 }, { x: 66, y: -102 },
            { x: 66, y: 16 }, { x: 24, y: 14, inX: 44, inY: 18, outX: 30, outY: 4 },
            { x: 32, y: -36, inX: 34, inY: -14, outX: 28, outY: -54 }
          ]
        },
        // Subtle darker velvet depth along outer flanks
        {
          _label: '蓝灰背脊柔影左', space: 'body', fill: bshDeep, alpha: 0.35,
          anchors: [{ x: -66, y: -74 }, { x: -42, y: -64 }, { x: -42, y: 12 }, { x: -66, y: 12 }]
        },
        {
          _label: '蓝灰背脊柔影右', space: 'body', fill: bshDeep, alpha: 0.35,
          anchors: [{ x: 42, y: -64 }, { x: 66, y: -74 }, { x: 66, y: 12 }, { x: 42, y: 12 }]
        },
        makeEllipseRegion('head', '左颊蜜桃腮红', -27, 13.5, 7.0, 3.8, '#F4B4BF', 0.32),
        makeEllipseRegion('head', '右颊蜜桃腮红', 27, 13.5, 7.0, 3.8, '#F4B4BF', 0.32)
      ],
      marks: []
    };
  }

  function makeCxmtStarCatSpec() {
    const cxBlue = '#2A5EC0';
    const cxSoft = '#4F81D9';
    const cxDeep = '#1A408C';
    const porcelain = '#F7F9FD';
    return {
      formatVersion: 1,
      name: '长鑫星耀蓝猫',
      author: DEFAULT_AUTHOR,
      palette: {
        body: porcelain, bodyShade: '#EAF1FC', belly: '#FFFFFF',
        legs: porcelain, paws: '#FFFFFF', pawPads: '#8BB5F8',
        earOuter: cxBlue, earInner: '#C4DAFD',
        nose: '#5F87CC', mouth: '#415E96', iris: '#66AEF2',
        tail: cxBlue, tailTip: porcelain, stripes: cxDeep,
        outline: '#5B80C248', whiskers: '#7A96C49E', crease: '#8DA9D672'
      },
      partGradients: {
        tail: { from: cxDeep, to: '#5A90E6', stop: 0.65 }
      },
      shape: { build: 'standard', bodyWidth: 1.06, cheekFullness: 1.10, earSize: 1.00, earPointiness: 0.94, tailThickness: 1.14, pawStagger: 0 },
      headSurface: 'dome',
      regions: [
        ...makePresetRegion('earTips', cxDeep).map((r) => Object.assign(r, { alpha: 0.45 })),
        // Unified porcelain-sapphire "正八字" cap with soft ice-blue feather border (solid crown, crisp inverted-V)
        {
          _label: '长鑫冰蓝柔边头冠', space: 'head', fill: cxSoft, alpha: 0.35,
          anchors: [
            { x: -64, y: -56 }, { x: 64, y: -56 }, { x: 64, y: 9 },
            { x: 49, y: 20, inX: 60, inY: 17, outX: 39, outY: 20 },
            { x: 20, y: 8, inX: 30, inY: 16, outX: 13, outY: -1 },
            { x: 0, y: -17, inX: 7, inY: -9, outX: -7, outY: -9 },
            { x: -20, y: 8, inX: -13, inY: -1, outX: -30, outY: 16 },
            { x: -49, y: 20, inX: -39, inY: 20, outX: -60, outY: 17 },
            { x: -64, y: 9 }
          ]
        },
        {
          _label: '长鑫蓝正八字头冠', space: 'head', fill: cxBlue,
          anchors: [
            { x: -64, y: -56 }, { x: 64, y: -56 },
            { x: 64, y: 5, inX: 64, inY: -20, outX: 61, outY: 11 },
            { x: 46, y: 16, inX: 58, inY: 13, outX: 36, outY: 16 },
            { x: 19, y: 4, inX: 28, inY: 12, outX: 12, outY: -5 },
            { x: 0, y: -21, inX: 6.5, inY: -13, outX: -6.5, outY: -13 },
            { x: -19, y: 4, inX: -12, inY: -5, outX: -28, outY: 12 },
            { x: -46, y: 16, inX: -36, inY: 16, outX: -58, outY: 13 },
            { x: -64, y: 5, inX: -61, inY: 11, outX: -64, outY: -20 }
          ]
        },
        // Graceful sapphire-blue side-flank saddle cape (leaving snowy-white chest crisp & clean)
        {
          _label: '左侧长鑫蓝披风', space: 'body', fill: cxBlue, alpha: 0.88,
          anchors: [
            { x: -66, y: -96 }, { x: -33, y: -90, inX: -48, inY: -96, outX: -31, outY: -66 },
            { x: -34, y: -32, inX: -31, inY: -50, outX: -36, outY: -12 },
            { x: -28, y: 14, inX: -33, inY: 4, outX: -46, outY: 18 },
            { x: -66, y: 16 }
          ]
        },
        {
          _label: '右侧长鑫蓝披风', space: 'body', fill: cxBlue, alpha: 0.88,
          anchors: [
            { x: 33, y: -90, inX: 31, inY: -66, outX: 48, outY: -96 }, { x: 66, y: -96 },
            { x: 66, y: 16 }, { x: 28, y: 14, inX: 46, inY: 18, outX: 33, outY: 4 },
            { x: 34, y: -32, inX: 36, inY: -12, outX: 31, outY: -50 }
          ]
        },
        // Soft ice-mist halo along inner shoulder seam + cute sky-blue blush & tiny snow-dot brows
        {
          _label: '冰雾肩影左', space: 'body', fill: '#BBD4FA', alpha: 0.42,
          anchors: [{ x: -34, y: -88 }, { x: -24, y: -78 }, { x: -24, y: 8 }, { x: -34, y: 8 }]
        },
        {
          _label: '冰雾肩影右', space: 'body', fill: '#BBD4FA', alpha: 0.42,
          anchors: [{ x: 24, y: -78 }, { x: 34, y: -88 }, { x: 34, y: 8 }, { x: 24, y: 8 }]
        },
        makeEllipseRegion('head', '左眉星光豆点', -15.5, -20.5, 3.1, 2.0, '#E2EEFF', 0.82),
        makeEllipseRegion('head', '右眉星光豆点', 15.5, -20.5, 3.1, 2.0, '#E2EEFF', 0.82),
        makeEllipseRegion('head', '左颊淡蓝微腮', -27, 13.5, 7.0, 3.8, '#BFD8FF', 0.38),
        makeEllipseRegion('head', '右颊淡蓝微腮', 27, 13.5, 7.0, 3.8, '#BFD8FF', 0.38)
      ],
      marks: [
        // Fine navy kitten-wing eyeliner
        { space: 'head', kind: 'stroke', color: cxDeep, alpha: 0.68, width: 1.9, points: [[-33.5, -3.8], [-29.4, -2.2], [-25.5, -9.5]] },
        { space: 'head', kind: 'stroke', color: cxDeep, alpha: 0.68, width: 1.9, points: [[33.5, -3.8], [29.4, -2.2], [25.5, -9.5]] }
      ]
    };
  }

  function makeTabbyForeheadMarks(color, alpha) {
    const c = color || '#8C5222';
    const a = alpha === undefined ? 0.62 : alpha;
    return [
      { space: 'head', kind: 'stroke', color: c, alpha: a, width: 2.8, points: [[-11, -33], [-9, -23], [-7, -15]] },
      { space: 'head', kind: 'stroke', color: c, alpha: a, width: 3.1, points: [[0, -34], [0, -23], [0, -14]] },
      { space: 'head', kind: 'stroke', color: c, alpha: a, width: 2.8, points: [[11, -33], [9, -23], [7, -15]] },
      { space: 'head', kind: 'stroke', color: c, alpha: a * 0.85, width: 2.2, points: [[-42, 2], [-35, 5], [-29, 6]] },
      { space: 'head', kind: 'stroke', color: c, alpha: a * 0.85, width: 2.0, points: [[-42, 11], [-35, 13], [-30, 13]] },
      { space: 'head', kind: 'stroke', color: c, alpha: a * 0.85, width: 2.2, points: [[42, 2], [35, 5], [29, 6]] },
      { space: 'head', kind: 'stroke', color: c, alpha: a * 0.85, width: 2.0, points: [[42, 11], [35, 13], [30, 13]] }
    ];
  }

  function makeTailRingMarks(color, alpha) {
    const c = color || '#8C5222';
    const a = alpha === undefined ? 0.65 : alpha;
    return [
      { space: 'tail', kind: 'stroke', color: c, alpha: a, width: 3.6, points: [[28, -9], [28, 9]] },
      { space: 'tail', kind: 'stroke', color: c, alpha: a, width: 3.8, points: [[52, -9], [52, 9]] },
      { space: 'tail', kind: 'stroke', color: c, alpha: a, width: 4.0, points: [[76, -9], [76, 9]] }
    ];
  }

  function makeArmRingMarks(color, alpha, count, width, sides) {
    const c = color || '#6E4C32';
    const a = alpha === undefined ? 0.78 : clamp(alpha, 0.1, 1);
    const n = clamp(Math.round(count === undefined ? 3 : count), 1, 6);
    const w = clamp(width === undefined ? 2.8 : width, 1.0, 6.0);
    const targets = sides === 'leftArm' ? ['leftArm'] : sides === 'rightArm' ? ['rightArm'] : ['leftArm', 'rightArm'];
    const out = [];
    for (const sp of targets) {
      for (let i = 0; i < n; i++) {
        const x = n === 1 ? 44 : round2(22 + (42 * i) / (n - 1));
        out.push({
          space: sp,
          kind: 'stroke',
          color: c,
          alpha: round2(a),
          width: round2(w),
          points: [[x, -11], [round2(x + 2.5), 0], [x, 11]]
        });
      }
    }
    return out;
  }

  // Built-in & Popular Breed Templates
  const OFFICIAL_TEMPLATES = [
    {
      id: 'black',
      file: './skins/black.kurocat',
      tag: '原版经典',
      fallback: {
        formatVersion: 1, name: '经典小黑猫', author: 'KuroCat',
        palette: { body: '#161618', legs: '#161618', paws: '#161618', earOuter: '#161618', tail: '#161618', whiskers: '#E0E6EBAD', crease: '#D1EBE3C2' },
        shape: { build: 'standard' }, headSurface: 'dome', idleLegs: 'chest', marks: []
      }
    },
    {
      id: 'siamese',
      file: './skins/siamese.kurocat',
      tag: '小豆泥风格',
      fallback: {
        formatVersion: 1, name: '挖煤暹罗猫', author: 'KuroCat',
        palette: {
          body: '#F6EFE4', bodyShade: '#EADBC8', points: '#35261F', pointsMid: '#6A5041',
          legs: '#35261F', paws: '#35261F', earOuter: '#35261F', tail: '#35261F',
          earInner: '#5D463A', outline: '#AD96806B', crease: '#8D78678A',
          whiskers: '#7A63539E', nose: '#241714F2', mouth: '#C7A88F8C'
        },
        shape: { build: 'sleek' }, headSurface: 'dome', idleLegs: 'chest', marks: []
      }
    },
    {
      id: 'shorthair',
      file: './skins/shorthair.kurocat',
      tag: '银虎斑加白',
      fallback: {
        formatVersion: 1, name: '美短（银虎斑加白）', author: 'KuroCat',
        palette: { body: '#C2C5C1', legs: '#F2EEE4', earOuter: '#C2C5C1', tail: '#C2C5C1', belly: '#F2EEE4', paws: '#F2EEE4', stripes: '#55595A', whiskers: '#8D8170AD', crease: '#8B817199' },
        shape: { build: 'standard', pawStagger: 0 }, headSurface: 'plane', idleLegs: 'chest',
        regions: [makePresetRegion('whiteBelly', '#F2EEE4'), makePresetRegion('blazeFace', '#F2EEE4')],
        marks: [...makeTabbyForeheadMarks('#363536', 0.8), ...makeTailRingMarks('#55595A', 0.55)]
      }
    },
    {
      id: 'orangeWhite',
      file: './skins/orangeWhite.kurocat',
      tag: '暖橘加白',
      fallback: {
        formatVersion: 1, name: '橘白猫', author: 'KuroCat',
        palette: { body: '#D8AA73', legs: '#F2EEE4', earOuter: '#D8AA73', tail: '#D8AA73', belly: '#F2EEE4', paws: '#F2EEE4', stripes: '#A57543', whiskers: '#8D8170AD', crease: '#8B817199' },
        shape: { build: 'standard', pawStagger: 0 }, headSurface: 'dome', idleLegs: 'chest',
        regions: [makePresetRegion('whiteBelly', '#F2EEE4'), makePresetRegion('blazeFace', '#F2EEE4')],
        marks: [...makeTabbyForeheadMarks('#A57543', 0.52), ...makeTailRingMarks('#A57543', 0.52)]
      }
    }
  ];

  // Thin mackerel rib strokes on both flanks (left + right mirrored); `ys` are the starting heights.
  function makeFlankRibs(color, alpha, width, ys, reach) {
    const r = typeof reach === 'number' ? reach : 1;
    const out = [];
    for (const y of ys) {
      out.push({ space: 'body', kind: 'stroke', color, alpha, width, points: [[-55, y], [round2(-55 + 11 * r), round2(y + 2)], [round2(-55 + 21 * r), round2(y + 7)]] });
      out.push({ space: 'body', kind: 'stroke', color, alpha, width, points: [[55, y], [round2(55 - 11 * r), round2(y + 2)], [round2(55 - 21 * r), round2(y + 7)]] });
    }
    return out;
  }

  function makeTailRingMarksAt(color, alpha, width, xs) {
    return xs.map((x) => ({ space: 'tail', kind: 'stroke', color, alpha, width, points: [[x, -9], [x, 9]] }));
  }

  // 瘦高街头狸花：冷橄榄棕底毛、细密黑纹、白下巴 + 白手套"踏雪"、琥珀金瞳（与"中华狸花猫"的暖棕/米白眼圈/翠绿瞳完全不同）
  function makeSlimLiTabbySpec() {
    const ink = '#17120E';
    return {
      formatVersion: 1,
      name: '瘦高狸花猫',
      author: DEFAULT_AUTHOR,
      palette: {
        body: '#6F6554', bodyShade: '#5A5042', belly: '#E9E2D4',
        legs: '#6A604F', paws: '#FAF7F0', pawPads: '#E49AA3',
        earOuter: '#2B2520', earInner: '#D9A9A0',
        nose: '#D98A83', mouth: '#3A2D26', iris: '#E3B13A',
        tail: '#625847', tailTip: '#1C1814', stripes: ink,
        outline: '#3A31285A', whiskers: '#FAF7F0D0', crease: '#3E352B88'
      },
      shape: {
        build: 'sleek', bodyWidth: 0.93, cheekFullness: 0.91, neckWidth: 0.88, headScale: 0.97,
        earSize: 1.08, earPointiness: 1.16, earSpacing: 0.96, tailLength: 1.14, tailThickness: 0.82,
        armLength: 1.10, pawStagger: 0
      },
      headSurface: 'dome',
      regions: [
        {
          _label: '深色背脊鞍', space: 'body', fill: '#2E271F', alpha: 0.42,
          anchors: [
            { x: -66, y: -118 }, { x: 66, y: -118 }, { x: 66, y: -40 },
            { x: 30, y: -34, inX: 48, inY: -34, outX: 20, outY: -34 },
            { x: 0, y: -62, inX: 14, inY: -62, outX: -14, outY: -62 },
            { x: -30, y: -34, inX: -20, inY: -34, outX: -48, outY: -34 },
            { x: -66, y: -40 }
          ]
        },
        {
          _label: '窄白胸襟', space: 'body', fill: '#F3EEE3', _fromBelly: true,
          anchors: [
            { x: -17, y: -106, inX: -19, inY: -100, outX: -6, outY: -106 },
            { x: 17, y: -106, inX: 6, inY: -106, outX: 19, outY: -100 },
            { x: 21, y: -44, inX: 22, inY: -72, outX: 19, outY: -16 },
            { x: 0, y: 2, inX: 13, inY: 2, outX: -13, outY: 2 },
            { x: -21, y: -44, inX: -19, inY: -16, outX: -22, outY: -72 }
          ]
        },
        {
          _label: '白下巴嘴套', space: 'head', fill: '#F6F1E7',
          anchors: [
            { x: 0, y: 8, inX: -10, inY: 8, outX: 10, outY: 8 },
            { x: 17, y: 20, inX: 17, inY: 12, outX: 18, outY: 30 },
            { x: 0, y: 40, inX: 12, inY: 40, outX: -12, outY: 40 },
            { x: -17, y: 20, inX: -18, inY: 30, outX: -17, outY: 12 }
          ]
        },
        makeEllipseRegion('head', '鼻梁深褐', 0, -6, 4.2, 12, '#3F352A', 0.55)
      ],
      marks: [
        { space: 'head', kind: 'stroke', color: ink, alpha: 0.9, width: 2.2, points: [[-16, -17], [-14, -31], [-7, -22], [0, -34], [7, -22], [14, -31], [16, -17]] },
        { space: 'head', kind: 'stroke', color: ink, alpha: 0.75, width: 1.9, points: [[-8, -38], [-6, -29]] },
        { space: 'head', kind: 'stroke', color: ink, alpha: 0.75, width: 1.9, points: [[8, -38], [6, -29]] },
        { space: 'head', kind: 'stroke', color: ink, alpha: 0.85, width: 1.9, points: [[-29, -1], [-37, -4], [-44, -2]] },
        { space: 'head', kind: 'stroke', color: ink, alpha: 0.85, width: 1.9, points: [[29, -1], [37, -4], [44, -2]] },
        { space: 'head', kind: 'stroke', color: ink, alpha: 0.7, width: 1.7, points: [[-30, 8], [-38, 11], [-45, 9]] },
        { space: 'head', kind: 'stroke', color: ink, alpha: 0.7, width: 1.7, points: [[30, 8], [38, 11], [45, 9]] },
        { space: 'head', kind: 'stroke', color: ink, alpha: 0.6, width: 1.6, points: [[-28, 15], [-36, 18], [-43, 17]] },
        { space: 'head', kind: 'stroke', color: ink, alpha: 0.6, width: 1.6, points: [[28, 15], [36, 18], [43, 17]] },
        ...makeFlankRibs(ink, 0.84, 2.3, [-84, -72, -60, -48, -36, -24, -12], 1.0),
        { space: 'body', kind: 'stroke', color: ink, alpha: 0.6, width: 2.1, points: [[-17, -66], [-8, -61], [0, -60], [8, -61], [17, -66]] },
        ...makeArmRingMarks(ink, 0.84, 4, 2.2),
        { space: 'hindLeg', kind: 'stroke', color: ink, alpha: 0.82, width: 2.4, points: [[30, -10], [32, 0], [30, 10]] },
        { space: 'hindLeg', kind: 'stroke', color: ink, alpha: 0.82, width: 2.4, points: [[48, -10], [50, 0], [48, 10]] },
        { space: 'hindLeg', kind: 'stroke', color: ink, alpha: 0.82, width: 2.4, points: [[66, -10], [68, 0], [66, 10]] },
        ...makeTailRingMarksAt(ink, 0.84, 3.0, [12, 26, 40, 54, 68, 82])
      ]
    };
  }

  // 瘦身深金渐层：饱和铜金底色 + 深褐背鞍 + 黑色眼线 + 砖红鼻头 + 琥珀铜瞳（与圆脸杏金奶油色 / 翠绿瞳的"招财金渐层"区分）
  function makeSlimGoldenShadedSpec() {
    const brown = '#7A4A22';
    return {
      formatVersion: 1,
      name: '瘦身深金渐层',
      author: DEFAULT_AUTHOR,
      palette: {
        body: '#CF8E42', bodyShade: '#F3D9A8', belly: '#F7E5C4',
        legs: '#E3B46C', paws: '#F1D6A0', pawPads: '#8A5A44',
        earOuter: '#8A5126', earInner: '#E8B9A5',
        nose: '#B5655A', mouth: '#6F4A35', iris: '#E8A33A',
        tail: '#C47E36', tailTip: '#5A3519', stripes: brown,
        outline: '#8F5E2E52', whiskers: '#FFF7E6CC', crease: '#9B6A3A78'
      },
      partGradients: {
        head: { from: '#B8742F', to: '#F6E0B2', stop: 0.62 },
        body: { from: '#B7712E', to: '#F8E7C6', stop: 0.52 },
        leftArm: { from: '#DDA95C', to: '#F7E3BB', stop: 0.60 },
        rightArm: { from: '#DDA95C', to: '#F7E3BB', stop: 0.60 },
        tail: { from: '#BE7931', to: '#4E2F18', stop: 0.70 }
      },
      shape: {
        build: 'sleek', bodyWidth: 0.95, cheekFullness: 0.93, neckWidth: 0.9, headScale: 0.98,
        earSize: 1.05, earPointiness: 1.05, tailLength: 1.08, tailThickness: 0.9, armLength: 1.06, pawStagger: 0
      },
      headSurface: 'dome',
      regions: [
        {
          _label: '深金背鞍', space: 'body', fill: '#8A5426', alpha: 0.30,
          anchors: [
            { x: -66, y: -118 }, { x: 66, y: -118 }, { x: 66, y: -46 },
            { x: 28, y: -38, inX: 46, inY: -38, outX: 18, outY: -38 },
            { x: 0, y: -70, inX: 14, inY: -70, outX: -14, outY: -70 },
            { x: -28, y: -38, inX: -18, inY: -38, outX: -46, outY: -38 },
            { x: -66, y: -46 }
          ]
        },
        {
          _label: '奶金胸腹', space: 'body', fill: '#F7E5C4', _fromBelly: true, alpha: 0.9,
          anchors: [
            { x: -22, y: -104, inX: -24, inY: -98, outX: -8, outY: -104 },
            { x: 22, y: -104, inX: 8, inY: -104, outX: 24, outY: -98 },
            { x: 25, y: -44, inX: 26, inY: -72, outX: 23, outY: -16 },
            { x: 0, y: 2, inX: 15, inY: 2, outX: -15, outY: 2 },
            { x: -25, y: -44, inX: -23, inY: -16, outX: -26, outY: -72 }
          ]
        },
        {
          _label: '奶金嘴套', space: 'head', fill: '#FAECD0',
          anchors: [
            { x: 0, y: 6, inX: -11, inY: 5, outX: 11, outY: 5 },
            { x: 19, y: 17, inX: 19, inY: 10, outX: 20, outY: 27 },
            { x: 0, y: 38, inX: 13, inY: 38, outX: -13, outY: 38 },
            { x: -19, y: 17, inX: -20, inY: 27, outX: -19, outY: 10 }
          ]
        },
        makeEllipseRegion('head', '额头深金', 0, -26, 20, 11, '#9A5F26', 0.34)
      ],
      marks: [
        { space: 'head', kind: 'stroke', color: '#3B2412', alpha: 0.85, width: 2.0, points: [[-29, -2], [-36, -4.5], [-42, -3]] },
        { space: 'head', kind: 'stroke', color: '#3B2412', alpha: 0.85, width: 2.0, points: [[29, -2], [36, -4.5], [42, -3]] },
        { space: 'head', kind: 'stroke', color: '#3B2412', alpha: 0.55, width: 1.7, points: [[-27, 5.5], [-17, 9]] },
        { space: 'head', kind: 'stroke', color: '#3B2412', alpha: 0.55, width: 1.7, points: [[27, 5.5], [17, 9]] },
        ...makeTabbyForeheadMarks(brown, 0.36),
        { space: 'tail', kind: 'stroke', color: brown, alpha: 0.38, width: 3.2, points: [[52, -9], [52, 9]] },
        { space: 'tail', kind: 'stroke', color: brown, alpha: 0.42, width: 3.4, points: [[68, -9], [68, 9]] }
      ]
    };
  }

  // 瘦身烟灰银渐层：冷钢灰深背 + 柠檬金瞳 + 粗黑眼线 + 深色耳缘（与近白色圆脸翡翠瞳的"仙气银渐层"区分）
  function makeSlimSilverShadedSpec() {
    return {
      formatVersion: 1,
      name: '瘦身烟灰银渐层',
      author: DEFAULT_AUTHOR,
      palette: {
        body: '#7F8896', bodyShade: '#DDE1E8', belly: '#EEF0F4',
        legs: '#B9C0CB', paws: '#E7EAF0', pawPads: '#6C6470',
        earOuter: '#4B515C', earInner: '#C9A9B0',
        nose: '#B8776F', mouth: '#4A4F59', iris: '#D9C246',
        tail: '#6B7380', tailTip: '#2F343C', stripes: '#444A55',
        outline: '#5B63705A', whiskers: '#F2F4F7CC', crease: '#7A839078'
      },
      partGradients: {
        head: { from: '#6F7886', to: '#E9ECF1', stop: 0.52 },
        body: { from: '#737D8C', to: '#EAEDF2', stop: 0.44 },
        leftArm: { from: '#AEB6C2', to: '#EEF0F4', stop: 0.58 },
        rightArm: { from: '#AEB6C2', to: '#EEF0F4', stop: 0.58 },
        tail: { from: '#7B8391', to: '#2F343C', stop: 0.66 }
      },
      shape: {
        build: 'sleek', bodyWidth: 0.94, cheekFullness: 0.92, neckWidth: 0.88, headScale: 0.98,
        earSize: 1.06, earPointiness: 1.08, tailLength: 1.1, tailThickness: 0.88, armLength: 1.08, pawStagger: 0
      },
      headSurface: 'dome',
      regions: [
        {
          _label: '钢灰背鞍', space: 'body', fill: '#4E5662', alpha: 0.32,
          anchors: [
            { x: -66, y: -118 }, { x: 66, y: -118 }, { x: 66, y: -50 },
            { x: 28, y: -42, inX: 46, inY: -42, outX: 18, outY: -42 },
            { x: 0, y: -74, inX: 14, inY: -74, outX: -14, outY: -74 },
            { x: -28, y: -42, inX: -18, inY: -42, outX: -46, outY: -42 },
            { x: -66, y: -50 }
          ]
        },
        {
          _label: '银白胸襟', space: 'body', fill: '#F1F3F7', _fromBelly: true, alpha: 0.92,
          anchors: [
            { x: -21, y: -104, inX: -23, inY: -98, outX: -8, outY: -104 },
            { x: 21, y: -104, inX: 8, inY: -104, outX: 23, outY: -98 },
            { x: 24, y: -44, inX: 25, inY: -72, outX: 22, outY: -16 },
            { x: 0, y: 2, inX: 14, inY: 2, outX: -14, outY: 2 },
            { x: -24, y: -44, inX: -22, inY: -16, outX: -25, outY: -72 }
          ]
        },
        ...makePresetRegion('earTips', '#2F343C').map((r) => Object.assign(r, { alpha: 0.62 })),
        {
          _label: '银白嘴套', space: 'head', fill: '#F4F6F9',
          anchors: [
            { x: 0, y: 6, inX: -11, inY: 5, outX: 11, outY: 5 },
            { x: 19, y: 17, inX: 19, inY: 10, outX: 20, outY: 27 },
            { x: 0, y: 38, inX: 13, inY: 38, outX: -13, outY: 38 },
            { x: -19, y: 17, inX: -20, inY: 27, outX: -19, outY: 10 }
          ]
        }
      ],
      marks: [
        { space: 'head', kind: 'stroke', color: '#1E2127', alpha: 0.92, width: 2.7, points: [[-29.5, -2.2], [-36, -4.8], [-43, -3.2]] },
        { space: 'head', kind: 'stroke', color: '#1E2127', alpha: 0.92, width: 2.7, points: [[29.5, -2.2], [36, -4.8], [43, -3.2]] },
        { space: 'head', kind: 'stroke', color: '#1E2127', alpha: 0.55, width: 1.9, points: [[-27, -13], [-17, -14.5]] },
        { space: 'head', kind: 'stroke', color: '#1E2127', alpha: 0.55, width: 1.9, points: [[27, -13], [17, -14.5]] },
        ...makeTabbyForeheadMarks('#3F4550', 0.34),
        { space: 'tail', kind: 'stroke', color: '#3B414B', alpha: 0.40, width: 3.2, points: [[54, -9], [54, 9]] },
        { space: 'tail', kind: 'stroke', color: '#3B414B', alpha: 0.46, width: 3.4, points: [[70, -9], [70, 9]] }
      ]
    };
  }

  // 瘦高纯橘猫：全身暖橘 + 奶油白下巴/胸襟 + 深橘鱼骨纹 + 黄绿瞳 + 粉鼻（无白手套，区别于"橘白猫"）
  function makeSlimOrangeSpec() {
    const deep = '#B65A1A';
    return {
      formatVersion: 1,
      name: '瘦高大橘猫',
      author: DEFAULT_AUTHOR,
      palette: {
        body: '#E9923A', bodyShade: '#F2B160', belly: '#FBE0B6',
        legs: '#E48A33', paws: '#F8D8A8', pawPads: '#F1A09A',
        earOuter: '#D9782B', earInner: '#F4B8AA',
        nose: '#EE8F86', mouth: '#A8644C', iris: '#C6D63F',
        tail: '#E58A32', tailTip: '#C26418', stripes: deep,
        outline: '#B6641F50', whiskers: '#FFF6E8CC', crease: '#B2681F78'
      },
      shape: {
        build: 'sleek', bodyWidth: 0.95, cheekFullness: 0.93, neckWidth: 0.9, headScale: 0.98,
        earSize: 1.06, earPointiness: 1.06, tailLength: 1.1, tailThickness: 0.9, armLength: 1.08, pawStagger: 0
      },
      headSurface: 'dome',
      regions: [
        {
          _label: '深橘背鞍', space: 'body', fill: '#CF6F1E', alpha: 0.34,
          anchors: [
            { x: -66, y: -118 }, { x: 66, y: -118 }, { x: 66, y: -48 },
            { x: 30, y: -40, inX: 48, inY: -40, outX: 20, outY: -40 },
            { x: 0, y: -72, inX: 14, inY: -72, outX: -14, outY: -72 },
            { x: -30, y: -40, inX: -20, inY: -40, outX: -48, outY: -40 },
            { x: -66, y: -48 }
          ]
        },
        {
          _label: '奶油白胸襟', space: 'body', fill: '#FCEBCB', _fromBelly: true,
          anchors: [
            { x: -20, y: -104, inX: -22, inY: -98, outX: -8, outY: -104 },
            { x: 20, y: -104, inX: 8, inY: -104, outX: 22, outY: -98 },
            { x: 23, y: -44, inX: 24, inY: -72, outX: 21, outY: -16 },
            { x: 0, y: 2, inX: 14, inY: 2, outX: -14, outY: 2 },
            { x: -23, y: -44, inX: -21, inY: -16, outX: -24, outY: -72 }
          ]
        },
        {
          _label: '奶油嘴套', space: 'head', fill: '#FCEBCB',
          anchors: [
            { x: 0, y: 6, inX: -11, inY: 5, outX: 11, outY: 5 },
            { x: 19, y: 17, inX: 19, inY: 10, outX: 20, outY: 27 },
            { x: 0, y: 38, inX: 13, inY: 38, outX: -13, outY: 38 },
            { x: -19, y: 17, inX: -20, inY: 27, outX: -19, outY: 10 }
          ]
        },
        makeEllipseRegion('head', '额头深橘', 0, -27, 21, 10, '#D2701F', 0.30)
      ],
      marks: [
        { space: 'head', kind: 'stroke', color: deep, alpha: 0.86, width: 2.5, points: [[-14, -19], [-12, -31], [-6, -23], [0, -34], [6, -23], [12, -31], [14, -19]] },
        { space: 'head', kind: 'stroke', color: deep, alpha: 0.7, width: 2.0, points: [[-24, -24], [-21, -33]] },
        { space: 'head', kind: 'stroke', color: deep, alpha: 0.7, width: 2.0, points: [[24, -24], [21, -33]] },
        { space: 'head', kind: 'stroke', color: deep, alpha: 0.6, width: 1.8, points: [[-31, 4], [-38, 7], [-44, 6]] },
        { space: 'head', kind: 'stroke', color: deep, alpha: 0.6, width: 1.8, points: [[31, 4], [38, 7], [44, 6]] },
        { space: 'head', kind: 'stroke', color: deep, alpha: 0.5, width: 1.7, points: [[-30, 12], [-37, 15], [-43, 14]] },
        { space: 'head', kind: 'stroke', color: deep, alpha: 0.5, width: 1.7, points: [[30, 12], [37, 15], [43, 14]] },
        ...makeFlankRibs(deep, 0.62, 3.0, [-86, -70, -54, -38, -22], 0.95),
        ...makeArmRingMarks(deep, 0.55, 3, 2.6),
        { space: 'hindLeg', kind: 'stroke', color: deep, alpha: 0.6, width: 2.8, points: [[38, -10], [40, 0], [38, 10]] },
        { space: 'hindLeg', kind: 'stroke', color: deep, alpha: 0.6, width: 2.8, points: [[60, -10], [62, 0], [60, 10]] },
        ...makeTailRingMarksAt(deep, 0.66, 3.4, [20, 36, 52, 68])
      ]
    };
  }

  function coatPatch(space, label, fill, points, alpha = 1) {
    return {
      space, _label: label, fill, alpha,
      anchors: points.map(([x, y, inX, inY, outX, outY]) =>
        inX === undefined ? { x, y } : { x, y, inX, inY, outX, outY })
    };
  }

  const FEATURED_PRESETS = [
    {
      id: 'spruceSilver',
      tag: '灰银虎斑 · 青绿瞳',
      swatches: ['#9EA7AB', '#535E63'],
      spec: {
        name: '云杉 · 银虎斑',
        palette: {
          body: '#A2AAAD', bodyShade: '#81898E', belly: '#D7D7D1',
          legs: '#9DA6A9', paws: '#D1D3D0', pawPads: '#B99199',
          earOuter: '#7D878C', earInner: '#CFADB0', nose: '#A86E77',
          mouth: '#69575F', iris: '#A8C2A1', pupil: '#232C2D',
          tail: '#8E999D', tailTip: '#515B62', outline: '#46545C83',
          whiskers: '#525C63C9', crease: '#4C565C82'
        },
        shape: { build: 'sleek', headScale: 1.02, cheekFullness: 0.98,
          earSize: 1.08, earBaseWidth: 1.09, tailThickness: 1.13, tailLength: 1.09 },
        regions: [
          coatPatch('head', '银白下颌', '#D7DAD6', [
            [0, 10, -10, 8, 10, 8], [26, 20, 18, 16, 30, 30],
            [28, 46], [-28, 46], [-26, 20, -30, 30, -18, 16]
          ], 0.85),
          coatPatch('head', '额心虎斑', '#586469', [
            [-8, -76], [7, -76], [5, -32, 6, -46, 4, -26],
            [0, -19], [-4, -29, -3, -24, -6, -46]
          ], 0.79),
          ...[-1, 1].flatMap((side) => [
            coatPatch('head', '额侧深纹', '#59666A', [
              [side * 12, -76], [side * 26, -76],
              [side * 20, -29, side * 23, -46, side * 17, -22],
              [side * 12, -20], [side * 14, -40]
            ], 0.66),
            coatPatch('head', '斜颊虎斑', '#5F6B70', [
              [side * 94, -4], [side * 94, 4],
              [side * 50, 7, side * 68, 6, side * 40, 10],
              [side * 30, 10], [side * 48, 2, side * 38, 6, side * 66, -2]
            ], 0.74)
          ]),
          makePresetRegion('whiteBelly', '#CED1CE')
        ],
        marks: [...makeTailRingMarks('#525F65', 0.68), ...makeArmRingMarks('#68767B', 0.70, 2, 4.6)]
      }
    },
    {
      id: 'porcelainSnow',
      tag: '丁香白短毛 · 鸳鸯瞳',
      swatches: ['#F2EEF3', '#A19ABC'],
      spec: {
        name: '白瓷 · 鸳鸯眼白猫',
        palette: {
          body: '#EEEBF1', bodyShade: '#D6D2E0', belly: '#F9F6F8',
          legs: '#EAE5EC', paws: '#F9F5F7', pawPads: '#DFADB8',
          earOuter: '#E4DEE8', earInner: '#D7ABB9', nose: '#B6788B',
          mouth: '#816673', iris: '#91B6DA', irisLeft: '#85B1E0', irisRight: '#D2B86B',
          pupil: '#292635', tail: '#E0DCE8', tailTip: '#C0BAD1',
          outline: '#948AA273', whiskers: '#907F96BB', crease: '#92839A71'
        },
        partGradients: {
          tail: { from: '#EBE6EE', to: '#C5BDD2', stop: 0.59 }
        },
        shape: { build: 'sleek', headScale: 1.07, cheekFullness: 1.08, earSize: 1.04,
          earBaseWidth: 0.99, earPointiness: 0.94, tailLength: 1.13, tailThickness: 1.15 },
        regions: [
          coatPatch('head', '清白脸颊', '#F8F4F7', [
            [-96, 4], [-44, -6, -66, -1, -32, -10], [-19, -11, -28, -12, -11, -13],
            [0, -20, -9, -17, 9, -17], [19, -11, 11, -13, 28, -12],
            [44, -6, 32, -10, 66, -1], [96, 4], [96, 58], [-96, 58]
          ], 0.72),
          makePresetRegion('whiteBelly', '#F9F5F8')
        ],
        marks: []
      }
    }
  ].map((preset) => ({
    ...preset,
    spec: { formatVersion: 1, author: DEFAULT_AUTHOR, headSurface: 'dome', ...preset.spec }
  }));

  const EXTRA_PRESETS = [
    ...FEATURED_PRESETS,
    {
      id: 'slimLiTabby',
      tag: '街头冷棕细纹踏雪',
      spec: makeSlimLiTabbySpec()
    },
    {
      id: 'slimGoldenShaded',
      tag: '深金铜瞳·修长款',
      spec: makeSlimGoldenShadedSpec()
    },
    {
      id: 'slimSilverShaded',
      tag: '烟灰银·柠檬金瞳',
      spec: makeSlimSilverShadedSpec()
    },
    {
      id: 'slimOrange',
      tag: '纯橘鱼骨·修长款',
      spec: makeSlimOrangeSpec()
    },
    {
      id: 'dragonLi',
      tag: '经典鱼骨虎斑',
      spec: makeDragonLiSpec()
    },
    {
      id: 'tortoiseshell',
      tag: '黑金阴阳脸玳瑁',
      spec: makeTortoiseshellSpec()
    },
    {
      id: 'goldenShaded',
      tag: '英短金渐层 NY12',
      spec: makeGoldenShadedSpec()
    },
    {
      id: 'silverShaded',
      tag: '英短银渐层 NS11',
      spec: makeSilverShadedSpec()
    },
    {
      id: 'bengal',
      tag: '双色玫瑰豹纹',
      spec: makeBengalSpec()
    },
    {
      id: 'blueBicolor',
      tag: '甜美正八字蓝白',
      spec: makeBlueBicolorSpec()
    },
    {
      id: 'cxmtStarCat',
      tag: '长鑫蓝渐变限定',
      spec: makeCxmtStarCatSpec()
    },
    {
      id: 'tuxedo',
      tag: '黑白礼服',
      spec: {
        formatVersion: 1, name: '燕尾服奶牛猫', author: DEFAULT_AUTHOR,
        palette: {
          body: '#1F2024', bodyShade: '#15161A', belly: '#FAF7F1', legs: '#1F2024', paws: '#FAF7F1',
          pawPads: '#E99CA6', earOuter: '#1F2024', earInner: '#4A3F42',
          nose: '#E58D99', mouth: '#8D7D76', iris: '#D6B74E', tail: '#1F2024', tailTip: '#FAF7F1',
          whiskers: '#E8ECF0B8', crease: '#B5AEA68F'
        },
        shape: { build: 'standard', bodyWidth: 1.06, cheekFullness: 1.08, pawStagger: 0 },
        headSurface: 'dome',
        regions: [makePresetRegion('whiteBelly', '#FAF7F1'), makePresetRegion('blazeFace', '#FAF7F1')],
        marks: []
      }
    },
    {
      id: 'calico',
      tag: '暖橘黑三花',
      spec: {
        formatVersion: 1, name: '软萌三花猫', author: DEFAULT_AUTHOR,
        palette: {
          body: '#FAF5EC', bodyShade: '#F1E8DA', belly: '#FAF5EC', legs: '#FAF5EC', paws: '#FAF5EC',
          pawPads: '#EAA1A7', earOuter: '#E08C45', earInner: '#F4BEB8',
          nose: '#E69196', mouth: '#A38375', iris: '#B5C954', tail: '#2E2724', tailTip: '#E08C45',
          outline: '#B8A6925C', whiskers: '#8D8170A8', crease: '#9C8D7E80'
        },
        shape: { build: 'standard', bodyWidth: 1.12, cheekFullness: 1.12, pawStagger: 0 },
        headSurface: 'dome',
        regions: [
          makePresetRegion('leftPatch', '#E08C45'),
          makePresetRegion('rightPatch', '#2E2724'),
          {
            _label: '右背黑斑', space: 'body', fill: '#2E2724',
            anchors: [
              { x: 24, y: -90, inX: 16, inY: -70, outX: 40, outY: -94 },
              { x: 66, y: -88, inX: 54, inY: -92, outX: 66, outY: -50 },
              { x: 62, y: -12, inX: 66, inY: -30, outX: 46, outY: -4 },
              { x: 26, y: -26, inX: 38, inY: -10, outX: 18, outY: -52 }
            ]
          },
          {
            _label: '左腰橘斑', space: 'body', fill: '#E08C45',
            anchors: [
              { x: -64, y: -64, inX: -64, inY: -40, outX: -46, outY: -72 },
              { x: -24, y: -52, inX: -34, inY: -66, outX: -20, outY: -30 },
              { x: -30, y: 2, inX: -22, inY: -12, outX: -46, outY: 6 },
              { x: -64, y: -6, inX: -56, inY: 4, outX: -64, outY: -34 }
            ]
          },
          {
            _label: '右耳黑色', space: 'rightEar', fill: '#2E2724',
            anchors: [
              { x: -60, y: 10 }, { x: 60, y: 10 }, { x: 60, y: -120 }, { x: -60, y: -120 }
            ]
          }
        ],
        marks: []
      }
    },
    {
      id: 'britishBlue',
      tag: '圆脸英短蓝',
      spec: {
        formatVersion: 1, name: '英短蓝猫', author: DEFAULT_AUTHOR,
        palette: {
          body: '#747D88', bodyShade: '#5E6670', belly: '#87909B', legs: '#747D88', paws: '#6C7580',
          pawPads: '#5C5458', earOuter: '#666E78', earInner: '#A3989D',
          nose: '#4D5259', mouth: '#4B5056', iris: '#E5A63B', tail: '#6A737D',
          whiskers: '#DCE2E8A8', crease: '#4C545E85'
        },
        shape: { build: 'standard', bodyWidth: 1.20, cheekFullness: 1.22, earSize: 0.90, earPointiness: 0.72, tailThickness: 1.22, pawStagger: 0 },
        headSurface: 'dome',
        regions: [],
        marks: []
      }
    },
    {
      id: 'ragdoll',
      tag: '海双布偶猫',
      spec: {
        formatVersion: 1, name: '海双布偶猫', author: DEFAULT_AUTHOR,
        palette: {
          body: '#F7F1E7', bodyShade: '#E9DFD0', belly: '#FCF9F3', legs: '#F7F1E7', paws: '#FCF9F3',
          pawPads: '#E9A7AE', earOuter: '#5D483C', earInner: '#D6B7AE',
          nose: '#E89DA3', mouth: '#A98A7E', iris: '#89C8F0', tail: '#695346', tailTip: '#4E3B30',
          outline: '#BFA99466', whiskers: '#8B796AA6', crease: '#9C8A7A75'
        },
        shape: { build: 'standard', bodyWidth: 1.14, cheekFullness: 1.10, earSize: 1.04, tailThickness: 1.32, pawStagger: 0 },
        headSurface: 'dome',
        regions: [
          {
            _label: '左眼海豹色面罩', space: 'head', fill: '#654F42',
            anchors: [
              { x: -64, y: -52, inX: -64, inY: -24, outX: -32, outY: -54 },
              { x: -5, y: -48, inX: -18, inY: -54, outX: -3, outY: -26 },
              { x: -12, y: 2, inX: -5, inY: -10, outX: -24, outY: 10 },
              { x: -46, y: 18, inX: -34, inY: 16, outX: -58, outY: 16 },
              { x: -64, y: 8, inX: -60, inY: 14, outX: -64, outY: -18 }
            ]
          },
          {
            _label: '右眼海豹色面罩', space: 'head', fill: '#654F42',
            anchors: [
              { x: 5, y: -48, inX: 3, inY: -26, outX: 18, outY: -54 },
              { x: 64, y: -52, inX: 32, inY: -54, outX: 64, outY: -24 },
              { x: 64, y: 8, inX: 64, inY: -18, outX: 60, outY: 14 },
              { x: 46, y: 18, inX: 58, inY: 16, outX: 34, outY: 16 },
              { x: 12, y: 2, inX: 24, inY: 10, outX: 5, outY: -10 }
            ]
          },
          {
            _label: '柔和奶咖马鞍背', space: 'body', fill: '#E3D3BE', alpha: 0.72,
            anchors: [
              { x: -66, y: -64 }, { x: -34, y: -54 }, { x: -30, y: 4 }, { x: -66, y: 4 }
            ]
          },
          {
            _label: '右侧奶咖背毛', space: 'body', fill: '#E3D3BE', alpha: 0.72,
            anchors: [
              { x: 34, y: -54 }, { x: 66, y: -64 }, { x: 66, y: 4 }, { x: 30, y: 4 }
            ]
          }
        ],
        marks: []
      }
    }
  ];

  const BLANK_WHITE_SKIN = {
    formatVersion: 1,
    name: '纯白素胚小猫',
    author: DEFAULT_AUTHOR,
    palette: {
      body: '#FAF7F1',
      belly: '#FFFFFF',
      legs: '#FAF7F1',
      paws: '#FFFFFF',
      pawPads: '#F3A6B2',
      earOuter: '#F4EFE6',
      earInner: '#F6C6CE',
      nose: '#EB9CA8',
      mouth: '#7B675E',
      iris: '#E8B84B',
      tail: '#F4EFE6',
      stripes: '#5A4A42',
      whiskers: '#9A8C80',
      crease: '#B7AA9D'
    },
    shape: { build: 'standard' },
    headSurface: 'dome',
    regions: [],
    marks: [],
    decorations: []
  };

  // --- Format version, minimum app version, limits ---
  // Every field below first worked in the desktop release named next to it (from the git history of
  // KuroCat/shared/SkinSpec.hpp). Export writes the highest one a skin uses as `minAppVersion`; apps from 1.5.3 on
  // refuse a skin that needs a newer app with an "upgrade" message instead of dropping fields silently.
  // formatVersion stays 1 while the skin works on 1.5.2 (the last release that only accepts 1) and becomes 2 above
  // that, so 1.5.2 and older also say "请先升级" rather than rejecting a field. Keep NEXT_APP_VERSION equal to the
  // version of the desktop release that ships formatVersion 2 + the 1024-mark limit.
  const FORMAT_VERSION_MAX = 2;
  const BASE_APP_VERSION = '1.4.0';       // first release with .kurocat skins
  const LAST_FORMAT1_APP_VERSION = '1.5.2';
  const NEXT_APP_VERSION = '1.6.0';
  const MARKS_LIMIT_V1 = 256;             // what 1.5.2 and older accept
  const MAX_MARKS = 1024;
  const WEB_ONLY_RENDER_STYLES = { damiao: '大喵', naimi: '奶咪' }; // drawn by the web renderer only

  function compareVersions(a, b) {
    const x = String(a).split('.').map((n) => parseInt(n, 10) || 0);
    const y = String(b).split('.').map((n) => parseInt(n, 10) || 0);
    for (let i = 0; i < Math.max(x.length, y.length); i++) {
      const l = x[i] || 0, r = y[i] || 0;
      if (l !== r) return l < r ? -1 : 1;
    }
    return 0;
  }

  const isVersionString = (v) => typeof v === 'string' && v.length <= 16 && /^[0-9]+(\.[0-9]+)*$/.test(v);

  // -> { version, reasons: [{ version, what }], webOnly: [label] } for a raw or exported skin object.
  function requiredAppVersion(raw) {
    const reasons = [];
    const need = (version, what) => reasons.push({ version, what });
    const shape = (raw && raw.shape) || {};
    const pal = (raw && raw.palette) || {};
    const items = [].concat((raw && raw.regions) || [], (raw && raw.marks) || []);
    const differs = (k) => typeof shape[k] === 'number' && SHAPE_RANGES[k] && Math.abs(shape[k] - SHAPE_RANGES[k][2]) > 1e-6;
    const palSet = (k, fallback) => isValidHex(pal[k]) && !(isValidHex(pal[fallback]) && sameColor(parseHexColor(pal[k]), parseHexColor(pal[fallback])));

    if (raw && raw.renderStyle === 'douni') need('1.4.1', '小豆泥造型');
    if (raw && raw.typingStyle) need('1.4.1', '打字动作 typingStyle');
    if (raw && raw.renderStyle === 'dazed') need('1.4.4', '呆猫造型');
    if (raw && raw.renderStyle === 'beagle') need('1.5.0', '比格造型');
    for (const k of ['earBaseWidth', 'neckWidth']) if (differs(k)) need('1.4.4', `体型 ${k}`);
    for (const k of ['armLength', 'armRootY', 'armSpacing', 'earSpacing', 'tailRootY']) if (differs(k)) need('1.4.5', `体型 ${k}`);
    for (const k of ['hindLegReach', 'hindLegRootX', 'hindLegRootY', 'hindLegWidth']) if (differs(k)) need('1.4.6', `体型 ${k}`);
    if (items.some((it) => it && (it.space === 'leftArm' || it.space === 'rightArm'))) need('1.4.4', '胳膊上的花纹');
    if (items.some((it) => it && it.space === 'hindLeg')) need('1.4.5', '后腿上的花纹');
    for (const [k, fb] of [['headBody', 'body'], ['hindLeg', 'legs'], ['hindPaw', 'paws'], ['irisLeft', 'iris'], ['irisRight', 'iris'],
      ['pupil', null], ['pupilLeft', 'pupil'], ['pupilRight', 'pupil']]) {
      if (palSet(k, fb)) need('1.4.5', `颜色 ${k}`);
    }
    const pg = raw && raw.partGradients;
    if (pg && typeof pg === 'object' && Object.keys(pg).length) {
      need('1.4.5', '部位渐变 partGradients');
      if (Object.values(pg).some((g) => g && typeof g.stop === 'number' && Math.abs(g.stop - 0.5) > 1e-6)) need('1.4.6', '渐变位置 stop');
    }
    if (((raw && raw.marks) || []).some((m) => m && m.brush && m.brush !== 'round')) need('1.4.8', '柔边 / 喷枪 / 涂抹笔刷');
    if (((raw && raw.marks) || []).length > MARKS_LIMIT_V1) need('1.5.3', `超过 ${MARKS_LIMIT_V1} 条花纹`);
    const pt = raw && raw.partTextures;
    if (pt && typeof pt === 'object' && PART_TEXTURE_KEYS.some((k) => Boolean(pt[k]))) {
      need(NEXT_APP_VERSION, '透明纸部位贴图 partTextures');
    }
    const pto = raw && raw.partTextureOptions;
    if (pto && typeof pto === 'object' && (pto.hideDefaultPupil || pto.hideDefaultNose || pto.hideDefaultMouth ||
        (typeof pto.irisOpacity === 'number' && pto.irisOpacity < 0.999) ||
        (typeof pto.pupilOpacity === 'number' && pto.pupilOpacity < 0.999))) {
      need(NEXT_APP_VERSION, '五官透明贴图选项 partTextureOptions');
    }

    let version = BASE_APP_VERSION;
    for (const r of reasons) if (compareVersions(r.version, version) > 0) version = r.version;
    const webOnly = raw && WEB_ONLY_RENDER_STYLES[raw.renderStyle] ? [WEB_ONLY_RENDER_STYLES[raw.renderStyle]] : [];
    return { version, reasons, webOnly };
  }

  // --- Legacy `skull` space → `head` ---
  // `skull` only follows head tilt and head movement, never the 3D turn, so a cap or forehead pattern drawn
  // there stays put while the eyes slide sideways (up to ~13 units at full yaw). At the neutral pose
  // (yaw = pitch = 0) both spaces map a point to the same place, so relabelling is invisible at rest.
  // Region anchors outside the dome rim (x/46, y/40 beyond the ellipse) sit outside the head silhouette at
  // rest; on a turn they shrink toward the centre by cos(yaw), so they are pushed out by 1/cos(max yaw) to keep
  // the far edge from pulling inside the silhouette. Marks are clipped to the whole cat (head + body), where a
  // point outside the rim can still be visible, so their points are only relabelled.
  const SKULL_RIM_PUSH = 1 / Math.cos(0.5); // renderer: yaw = headYaw * 0.50, headYaw ∈ [-1, 1]

  function isSkullItem(item) {
    return !!item && item.space === 'skull';
  }

  function countSkullItems(raw) {
    if (!raw) return 0;
    return (raw.regions || []).filter(isSkullItem).length + (raw.marks || []).filter(isSkullItem).length;
  }

  function migrateSkullRegion(r) {
    if (!isSkullItem(r)) return false;
    r.space = 'head';
    for (const a of (r.anchors || [])) {
      if (!a || Math.hypot(a.x / 46, a.y / 40) < 1) continue;
      for (const [kx, ky] of [['x', 'y'], ['inX', 'inY'], ['outX', 'outY']]) {
        if (typeof a[kx] === 'number') a[kx] = round2(a[kx] * SKULL_RIM_PUSH);
        if (typeof a[ky] === 'number') a[ky] = round2(a[ky] * SKULL_RIM_PUSH);
      }
    }
    return true;
  }

  function migrateSkullMark(m) {
    if (!isSkullItem(m)) return false;
    m.space = 'head';
    return true;
  }

  // Mutates `raw`; returns how many regions + marks were converted.
  function migrateSkullToHead(raw) {
    if (!raw) return 0;
    let n = 0;
    for (const r of (raw.regions || [])) if (migrateSkullRegion(r)) n++;
    for (const m of (raw.marks || [])) if (migrateSkullMark(m)) n++;
    return n;
  }

  global.KuroSpec = {
    DEFAULT_AUTHOR, skinAuthor,
    photoLayer, isPhotoFacePart,
    VALID_SPACES,
    PART_TEXTURE_KEYS,
    PART_TEXTURE_SPECS,
    PART_TEXTURE_MAX_DIM,
    PART_TEXTURE_MAX_BYTES,
    MAX_SKIN_BYTES,
    FORMAT_VERSION_MAX,
    MAX_MARKS,
    MARKS_LIMIT_V1,
    NEXT_APP_VERSION,
    compareVersions,
    requiredAppVersion,
    countSkullItems,
    migrateSkullRegion,
    migrateSkullMark,
    migrateSkullToHead,
    VALID_BRUSHES,
    PALETTE_KEYS,
    SHAPE_RANGES,
    SHAPE_LIMITS,
    BLANK_WHITE_SKIN,
    clamp,
    round2,
    isValidHex,
    parseHexColor,
    rgbaToCss,
    rgbToHex,
    luminance,
    sameColor,
    flattenRegion,
    flattenOpen,
    pointInPolygon,
    DECO_ANCHORS, decorationBounds,
    stripDataUrl,
    pngInfo,
    canMirror,
    mirrorAnchors,
    mirrorRegion,
    mirrorMark,
    splitSides,
    pickSplitSide,
    jawSide,
    validateRawSkin,
    resolveSkin,
    sanitizeForExport,
    makePresetRegion,
    makeTabbyForeheadMarks,
    makeTailRingMarks,
    makeArmRingMarks,
    OFFICIAL_TEMPLATES,
    FEATURED_PRESETS,
    EXTRA_PRESETS
  };
})(window);
