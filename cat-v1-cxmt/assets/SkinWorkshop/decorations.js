/* KuroCat Built-in Accessories & Custom Sticker Upload Processor (.kurocat v1 decorations) */
(function (global) {
  'use strict';

  const ANCHOR_META = {
    headTop: { label: '头顶', short: '头顶' },
    face: { label: '脸部', short: '脸部' },
    neck: { label: '颈部', short: '颈部' },
    tailTip: { label: '尾尖', short: '尾尖' },
    desk: { label: '摆件（桌面固定）', short: '摆件' }
  };

  // Helper: draw procedural 2x sticker onto offscreen canvas and return bare base64 PNG
  function renderVectorSticker(w, h, drawFn) {
    const c = document.createElement('canvas');
    c.width = w;
    c.height = h;
    const ctx = c.getContext('2d');
    ctx.lineJoin = 'round';
    ctx.lineCap = 'round';
    drawFn(ctx, w, h);
    const dataUrl = c.toDataURL('image/png');
    return {
      png: dataUrl.replace(/^data:image\/png;base64,/, ''),
      dataUrl,
      width: w,
      height: h
    };
  }

  // 18 handcrafted KuroCat-style 2x accessories across all 4 native anchor points
  // China civil dates. Each digit is the number of days before the 5th returned by
  // SangouGreetings::detail::adjustedPayday, January through December. Refresh these
  // with the two native menus when their workday schedules change.
  const advances = {
    2025: '200200100500',
    2026: '000250201501',
    2027: '010351002502',
    2028: '012000010020',
    2029: '000010020000',
    2030: '140121000100',
    2031: '200100100500',
    2032: '000001002002',
    2033: '011002000010',
    2034: '022100010020',
    2035: '000110020000',
    2036: '100200100500',
    2037: '000200201001',
    2038: '030001002002',
  };
  const DAY_MS = 86400000, CHINA_OFFSET = 28800000;
  function chinaDay() { return Math.floor((Date.now() + CHINA_OFFSET) / DAY_MS); }
  function countdownDays(kind, day = chinaDay()) {
    const today = new Date(day * DAY_MS);
    let year = today.getUTCFullYear(), month = kind === 'bonus' ? 2 : today.getUTCMonth();
    for (;;) {
      const fifth = Date.UTC(year, month, 5) / DAY_MS;
      const weekday = new Date(fifth * DAY_MS).getUTCDay();
      const advance = advances[year] ? Number(advances[year][month]) : (weekday === 0 ? 2 : weekday === 6 ? 1 : 0);
      if (fifth - advance >= day) return fifth - advance - day;
      if (kind === 'bonus') year++;
      else if (++month === 12) { month = 0; year++; }
    }
  }

  // The exported PNG is also a complete fallback for older clients.
  function offworkTime(value) {
    return typeof value === 'string' && /^(?:[01]\d|2[0-3]):[0-5]\d$/.test(value) ? value : '17:30';
  }
  function timeLeft(value, date = new Date()) {
    const [h,m] = offworkTime(value).split(':').map(Number);
    return Math.max(0, (h - date.getHours()) * 60 + m - date.getMinutes());
  }
  function clockCard(kind, time) {
    const work = kind === 'offwork';
    const ink = work ? '#563568' : '#145749';
    const band = work ? '#774982' : '#187363';
    return {
      id: work ? 'deskOffwork' : 'deskHoliday',
      name: work ? '下班倒计时' : '节假日倒计时',
      countdown: kind, category: 'desk', cxmt: true, anchor: 'desk',
      offsetX: work ? -122 : 114, offsetY: -95, scale: 0.88, rotation: 0,
      w: 160, h: 136,
      draw(ctx) {
        const info = work ? null : global.DeskHoliday.next(new Date());
        ctx.save();
        ctx.strokeStyle = ink; ctx.lineWidth = 4;
        drawRoundedRectPath(ctx, 7, 17, 146, 116, 16);
        ctx.fillStyle = work ? '#DBAEDB' : '#93CBB4'; ctx.fill(); ctx.stroke();
        drawRoundedRectPath(ctx, 6, 13, 148, 113, 14);
        ctx.fillStyle = '#fff'; ctx.fill();
        ctx.save(); ctx.clip(); ctx.fillStyle = band; ctx.fillRect(5,12,150,44); ctx.restore();
        ctx.stroke();
        for (const x of [32,128]) {
          drawRoundedRectPath(ctx, x - 5, 2, 10, 21, 5);
          ctx.fillStyle = work ? '#FFD293' : '#D6F0CE'; ctx.fill();
          ctx.strokeStyle = ink; ctx.lineWidth = 3; ctx.stroke();
        }
        ctx.fillStyle = '#FFDC86'; ctx.beginPath();
        if (work) {
          ctx.arc(46,39,11,0,Math.PI*2); ctx.fill();
          ctx.strokeStyle='#FFF'; ctx.lineWidth=2.5; ctx.stroke();
          ctx.beginPath();ctx.moveTo(46,32);ctx.lineTo(46,39);ctx.lineTo(51,42);
          ctx.strokeStyle=ink;ctx.stroke();
        } else {
          ctx.arc(36,33,6,0,Math.PI*2); ctx.fill();
          ctx.fillStyle='#B3E1AB';ctx.beginPath();
          ctx.moveTo(16,48);ctx.lineTo(29,32);ctx.lineTo(42,48);ctx.fill();
          ctx.fillStyle='#FFF';ctx.beginPath();
          ctx.moveTo(26,48);ctx.lineTo(37,38);ctx.lineTo(46,48);ctx.fill();
        }
        ctx.textAlign='center'; ctx.textBaseline='alphabetic';
        function centered(text, x, y, size, width) {
          ctx.font='800 '+size+'px system-ui,"PingFang SC","Microsoft YaHei",sans-serif';
          const m=ctx.measureText(text);
          ctx.fillText(text,x,y+(m.actualBoundingBoxAscent-m.actualBoundingBoxDescent)/2,width);
        }
        ctx.fillStyle='#FFF';
        const title=work?'下班':(info.estimated?'预计':'')+info.name;
        centered(title, work ? 101 : 97, 39, title.length>2 ? 22 : 26, 94);
        ctx.fillStyle=ink;
        if (work) {
          const minutes=timeLeft(time);
          if(minutes>=60) {
            const h=Math.floor(minutes/60);
            centered(String(h),h<10?30:33,88,h<10?43:36,41);
            centered('时',h<10?55:62,93,22,22);
            centered(String(minutes%60).padStart(2,'0'),h<10?93:98,88,38,46);
            centered('分',132,93,22,22);
          } else centered(minutes ? minutes+'分':'到点啦',80,88,43,128);
        } else {
          centered(info.days ? info.days+'天':'放假中',80,88,info.days>=100 ? 42 : 46,128);
        }
        ctx.restore();
      }
    };
  }

  function countdownCard(kind) {
    const bonus = kind === 'bonus';
    return {
      id: bonus ? 'deskYearBonus' : 'deskMiniCalendar',
      name: bonus ? '年终奖倒计时' : '发薪倒计时',
      countdown: kind, category: 'desk', cxmt: true, anchor: 'desk',
      offsetX: bonus ? 114 : -122, offsetY: -170, scale: 0.88, rotation: 0,
      w: 160, h: 136,
      draw(ctx) {
        const ink = bonus ? '#B03B14' : '#144087';
        const days = countdownDays(kind);
        ctx.save();
        drawRoundedRectPath(ctx, 7, 17, 146, 116, 16);
        ctx.fillStyle = bonus ? '#EDB865' : '#91B9F4'; ctx.fill();
        ctx.strokeStyle = ink; ctx.lineWidth = 4; ctx.stroke();
        drawRoundedRectPath(ctx, 6, 13, 148, 113, 14);
        ctx.fillStyle = '#fff'; ctx.fill(); ctx.stroke();
        ctx.save(); ctx.clip();
        const band = ctx.createLinearGradient(6, 0, 154, 0);
        band.addColorStop(0, bonus ? '#AA3520' : '#1E4D9C');
        band.addColorStop(1, bonus ? '#D55822' : '#2B72CD');
        ctx.fillStyle = band; ctx.fillRect(5, 12, 150, 44);
        ctx.restore();
        for (const x of [32, 128]) {
          drawRoundedRectPath(ctx, x-5, 2, 10, 21, 5);
          ctx.fillStyle = bonus ? '#FFDB7A' : '#DEEEFF'; ctx.fill();
          ctx.strokeStyle = ink; ctx.lineWidth = 3; ctx.stroke();
        }
        ctx.fillStyle = '#FFF'; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
        ctx.font = '800 26px "PingFang SC","Microsoft YaHei",sans-serif';
        if (bonus) {
          ctx.fillText('年终奖', 99, 39);
          ctx.fillStyle = '#FFE982'; ctx.beginPath(); ctx.arc(37, 36, 9, 0, 2*Math.PI); ctx.fill();
          ctx.fillStyle = '#FFBB35'; ctx.beginPath(); ctx.moveTo(18,32);
          ctx.quadraticCurveTo(37,43,56,32); ctx.lineTo(49,47);
          ctx.quadraticCurveTo(37,52,25,47); ctx.closePath(); ctx.fill();
          ctx.strokeStyle = '#FFF4A7'; ctx.lineWidth = 2.3; ctx.stroke();
        } else {
          ctx.fillText('发薪', 103, 39);
          drawRoundedRectPath(ctx, 29, 27, 37, 23, 4);
          ctx.fillStyle = '#A8F2D0'; ctx.fill();
          ctx.fillStyle = '#19725D'; ctx.beginPath(); ctx.arc(47.5,38.5,9.5,0,Math.PI*2); ctx.fill();
          ctx.fillStyle = '#FFF'; ctx.font = 'bold 17px sans-serif'; ctx.fillText('¥',47.5,39.5);
        }
        // 136 × 60 white panel at (12,58). Native clients replace it on each new day.
        ctx.fillStyle = ink;
        ctx.font = '800 ' + (days >= 100 ? 42 : 46) + 'px system-ui,"PingFang SC","Microsoft YaHei",sans-serif';
        const text = days ? days+'天' : '今天';
        ctx.textBaseline = 'alphabetic';
        const m = ctx.measureText(text);
        ctx.fillText(text, 80, 88 + (m.actualBoundingBoxAscent - m.actualBoundingBoxDescent)/2, 128);
        ctx.restore();
      }
    };
  }

  // Older .kurocat files only embedded the picture. Only upgrade an exact match.
  let legacyCalendarPng;
  function restoreCountdown(d) {
    if (!d.countdown && d.anchor === 'desk' && typeof d.png === 'string') {
      const png = d.png.replace(/^data:image\/png;base64,/, '');
      if (d._builtinId === 'deskMiniCalendar' || (png.startsWith('iVBORw0KGgoAAAANSUhEUgAAAGQAAABi') &&
          png === (legacyCalendarPng ||= renderVectorSticker(100,98,drawLegacyCalendar).png))) {
        d.countdown = 'payday';
      }
    }
    const card = currentCard(d.countdown, d.offworkTime);
    if (card) {
      // Keep time passing out of edit history. Resolve and export always use the live PNG.
      if (d._builtinId !== card.id || !d.png) d.png = card.png;
      if (d.countdown === 'offwork') d.offworkTime = offworkTime(d.offworkTime);
      d._label = card.name; d._builtinId = card.id;
    }
  }
  const customClocks = new Map();
  function currentCard(kind, time) {
    if (!['payday','bonus','offwork','holiday'].includes(kind)) return null;
    const preset = getBuiltins().find(b => b.countdown === kind);
    if (kind !== 'offwork' || offworkTime(time) === '17:30') return preset;
    time = offworkTime(time);
    if (!customClocks.has(time)) {
      if (customClocks.size >= 8) customClocks.delete(customClocks.keys().next().value);
      const def = clockCard(kind, time);
      customClocks.set(time, {...preset, ...renderVectorSticker(def.w, def.h, def.draw)});
    }
    return customClocks.get(time);
  }

  function drawLegacyCalendar(ctx) {
    ctx.save();
    ctx.fillStyle = 'rgba(18, 53, 122, 0.16)';
    ctx.beginPath(); ctx.ellipse(50, 88, 34, 6.5, 0, 0, Math.PI * 2); ctx.fill();
    // Tent stand
    drawRoundedRectPath(ctx, 16, 20, 68, 66, 9);
    ctx.fillStyle = '#FFFFFF'; ctx.strokeStyle = '#12357A'; ctx.lineWidth = 3;
    ctx.fill(); ctx.stroke();
    // Header bar
    ctx.save();
    drawRoundedRectPath(ctx, 16, 20, 68, 66, 9); ctx.clip();
    ctx.fillStyle = '#1E5CC7';
    ctx.fillRect(16, 20, 68, 22);
    ctx.restore();
    drawRoundedRectPath(ctx, 16, 20, 68, 66, 9);
    ctx.strokeStyle = '#12357A'; ctx.lineWidth = 3; ctx.stroke();
    // Spiral rings
    ctx.strokeStyle = '#64748B'; ctx.lineWidth = 3.2;
    for (const rx of [32, 50, 68]) {
      ctx.beginPath(); ctx.moveTo(rx, 12); ctx.lineTo(rx, 24); ctx.stroke();
    }
    ctx.fillStyle = '#FFFFFF';
    ctx.font = '800 9.5px "PingFang SC", system-ui, sans-serif';
    ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
    ctx.fillText('PAYDAY', 50, 32);
    ctx.fillStyle = '#DC2626';
    ctx.font = '900 30px "PingFang SC", system-ui, sans-serif';
    ctx.fillText('5', 50, 65);
    ctx.restore();
  }

  const BUILTIN_DEFS = [
    // --- 头顶 (headTop, baseY = -30 in head space) ---
    {
      id: 'crown',
      name: '小金皇冠',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -12,
      scale: 0.92,
      rotation: -5,
      w: 112,
      h: 76,
      draw(ctx) {
        ctx.save();
        // Crown body
        ctx.beginPath();
        ctx.moveTo(16, 62);
        ctx.lineTo(10, 22);
        ctx.lineTo(36, 40);
        ctx.lineTo(56, 12);
        ctx.lineTo(76, 40);
        ctx.lineTo(102, 22);
        ctx.lineTo(96, 62);
        ctx.closePath();
        const grad = ctx.createLinearGradient(0, 12, 0, 64);
        grad.addColorStop(0, '#FFE478');
        grad.addColorStop(0.6, '#F5B938');
        grad.addColorStop(1, '#DC9220');
        ctx.fillStyle = grad;
        ctx.fill();
        ctx.strokeStyle = '#9C6214';
        ctx.lineWidth = 3.2;
        ctx.stroke();

        // Base rim
        drawRoundedRectPath(ctx, 14, 54, 84, 13, 6);
        ctx.fillStyle = '#E69F26';
        ctx.fill();
        ctx.stroke();

        // Top pearls
        for (const [px, py] of [[10, 20], [56, 10], [102, 20]]) {
          ctx.beginPath();
          ctx.arc(px, py, 5.5, 0, Math.PI * 2);
          ctx.fillStyle = '#FFF5C4';
          ctx.fill();
          ctx.strokeStyle = '#9C6214';
          ctx.lineWidth = 2.4;
          ctx.stroke();
        }
        // Jewels
        ctx.fillStyle = '#EA5B6C';
        ctx.beginPath(); ctx.arc(56, 43, 6.2, 0, Math.PI * 2); ctx.fill();
        ctx.fillStyle = '#6CCBF0';
        ctx.beginPath(); ctx.arc(32, 47, 4.4, 0, Math.PI * 2); ctx.fill();
        ctx.beginPath(); ctx.arc(80, 47, 4.4, 0, Math.PI * 2); ctx.fill();
        // Specular glints
        ctx.fillStyle = 'rgba(255,255,255,0.8)';
        ctx.beginPath(); ctx.arc(54, 41, 2, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'beret',
      name: '画家贝雷帽',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 6,
      offsetY: -8,
      scale: 0.96,
      rotation: 9,
      w: 148,
      h: 78,
      draw(ctx) {
        ctx.save();
        // Little top stem
        ctx.strokeStyle = '#73302B';
        ctx.lineWidth = 5;
        ctx.beginPath();
        ctx.moveTo(74, 20);
        ctx.quadraticCurveTo(79, 8, 86, 8);
        ctx.stroke();

        // Plump beret dome
        ctx.beginPath();
        ctx.moveTo(18, 52);
        ctx.bezierCurveTo(6, 26, 44, 12, 78, 14);
        ctx.bezierCurveTo(118, 16, 144, 34, 134, 56);
        ctx.quadraticCurveTo(76, 68, 18, 52);
        ctx.closePath();
        const g = ctx.createLinearGradient(0, 14, 0, 66);
        g.addColorStop(0, '#D95B50');
        g.addColorStop(1, '#A93A32');
        ctx.fillStyle = g;
        ctx.fill();
        ctx.strokeStyle = '#732722';
        ctx.lineWidth = 3.2;
        ctx.stroke();

        // Soft top highlight
        ctx.fillStyle = 'rgba(255,225,215,0.28)';
        ctx.beginPath();
        ctx.ellipse(66, 30, 34, 9, -0.06, 0, Math.PI * 2);
        ctx.fill();

        // Rim band
        ctx.beginPath();
        ctx.moveTo(22, 54);
        ctx.quadraticCurveTo(76, 67, 130, 56);
        ctx.lineTo(127, 65);
        ctx.quadraticCurveTo(76, 75, 25, 63);
        ctx.closePath();
        ctx.fillStyle = '#8C2F28';
        ctx.fill();
        ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'topHat',
      name: '小绅士礼帽',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -15,
      scale: 0.92,
      rotation: -6,
      w: 136,
      h: 96,
      draw(ctx) {
        ctx.save();
        // Brim
        ctx.beginPath();
        ctx.ellipse(68, 76, 58, 13, 0, 0, Math.PI * 2);
        ctx.fillStyle = '#2B282A';
        ctx.fill();
        ctx.strokeStyle = '#151315';
        ctx.lineWidth = 3;
        ctx.stroke();

        // Crown cylinder
        ctx.beginPath();
        ctx.moveTo(32, 74);
        ctx.lineTo(26, 18);
        ctx.quadraticCurveTo(68, 9, 110, 18);
        ctx.lineTo(104, 74);
        ctx.quadraticCurveTo(68, 82, 32, 74);
        ctx.closePath();
        const g = ctx.createLinearGradient(26, 0, 110, 0);
        g.addColorStop(0, '#262326');
        g.addColorStop(0.35, '#423E42');
        g.addColorStop(1, '#1E1C1F');
        ctx.fillStyle = g;
        ctx.fill();
        ctx.stroke();

        // Warm amber ribbon band
        ctx.beginPath();
        ctx.moveTo(31, 58);
        ctx.quadraticCurveTo(68, 66, 105, 58);
        ctx.lineTo(104, 72);
        ctx.quadraticCurveTo(68, 80, 32, 72);
        ctx.closePath();
        ctx.fillStyle = '#E8923E';
        ctx.fill();
        ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'pinkBow',
      name: '草莓蝴蝶结',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 18,
      offsetY: -6,
      scale: 0.92,
      rotation: 16,
      w: 112,
      h: 72,
      draw(ctx) {
        ctx.save();
        const fillBow = (sign) => {
          ctx.beginPath();
          ctx.moveTo(56, 36);
          ctx.bezierCurveTo(56 + sign * 24, 6, 56 + sign * 52, 10, 56 + sign * 48, 36);
          ctx.bezierCurveTo(56 + sign * 52, 62, 56 + sign * 24, 66, 56, 36);
          ctx.closePath();
          ctx.fillStyle = '#FF8FA3';
          ctx.fill();
          ctx.strokeStyle = '#B84862';
          ctx.lineWidth = 3;
          ctx.stroke();

          // Inner fold crease
          ctx.beginPath();
          ctx.moveTo(56 + sign * 12, 36);
          ctx.lineTo(56 + sign * 29, 32);
          ctx.strokeStyle = '#D9667F';
          ctx.lineWidth = 2.6;
          ctx.stroke();
        };
        fillBow(-1);
        fillBow(1);

        // Center knot
        drawRoundedRectPath(ctx, 45, 24, 22, 24, 10);
        ctx.fillStyle = '#FF6E88';
        ctx.fill();
        ctx.strokeStyle = '#B84862';
        ctx.lineWidth = 3;
        ctx.stroke();

        // Cute white dots
        ctx.fillStyle = 'rgba(255,255,255,0.75)';
        for (const [x, y] of [[24, 28], [32, 44], [88, 28], [80, 44]]) {
          ctx.beginPath(); ctx.arc(x, y, 3.2, 0, Math.PI * 2); ctx.fill();
        }
        ctx.restore();
      }
    },
    {
      id: 'headphones',
      name: '电竞耳机',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: 22,
      scale: 0.96,
      rotation: 0,
      w: 204,
      h: 136,
      draw(ctx) {
        ctx.save();
        // Top arc headband
        ctx.beginPath();
        ctx.arc(102, 82, 74, Math.PI * 1.06, Math.PI * 1.94);
        ctx.strokeStyle = '#2B2D34';
        ctx.lineWidth = 14;
        ctx.stroke();
        ctx.beginPath();
        ctx.arc(102, 82, 74, Math.PI * 1.15, Math.PI * 1.85);
        ctx.strokeStyle = '#E8923E';
        ctx.lineWidth = 5;
        ctx.stroke();

        // Ear cups
        for (const sign of [-1, 1]) {
          const cx = 102 + sign * 79;
          ctx.save();
          ctx.translate(cx, 88);
          ctx.rotate(sign * -0.10);
          // Soft cushion
          drawRoundedRectPath(ctx, -14, -25, 28, 50, 12);
          ctx.fillStyle = '#3D404A';
          ctx.fill();
          ctx.strokeStyle = '#191B20';
          ctx.lineWidth = 3;
          ctx.stroke();
          // Outer shell
          drawRoundedRectPath(ctx, sign > 0 ? -4 : -16, -21, 20, 42, 9);
          ctx.fillStyle = '#24262D';
          ctx.fill();
          ctx.stroke();
          // Glowing accent ring
          drawRoundedRectPath(ctx, sign > 0 ? 4 : -10, -12, 6, 24, 3);
          ctx.fillStyle = '#C9F240';
          ctx.fill();
          ctx.restore();
        }
        ctx.restore();
      }
    },
    {
      id: 'sprout',
      name: '幸运小发芽',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -13,
      scale: 0.92,
      rotation: 0,
      w: 92,
      h: 78,
      draw(ctx) {
        ctx.save();
        // Stem
        ctx.strokeStyle = '#4B8B3B';
        ctx.lineWidth = 5.5;
        ctx.beginPath();
        ctx.moveTo(46, 70);
        ctx.quadraticCurveTo(44, 48, 46, 34);
        ctx.stroke();

        // Left leaf
        ctx.beginPath();
        ctx.moveTo(46, 38);
        ctx.bezierCurveTo(32, 14, 10, 14, 10, 30);
        ctx.bezierCurveTo(10, 46, 34, 48, 46, 38);
        ctx.closePath();
        ctx.fillStyle = '#7ED457';
        ctx.fill();
        ctx.strokeStyle = '#3F7D2E';
        ctx.lineWidth = 3;
        ctx.stroke();

        // Right leaf
        ctx.beginPath();
        ctx.moveTo(46, 36);
        ctx.bezierCurveTo(56, 8, 82, 10, 82, 26);
        ctx.bezierCurveTo(82, 42, 58, 46, 46, 36);
        ctx.closePath();
        ctx.fillStyle = '#92E368';
        ctx.fill();
        ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'sakura',
      name: '樱花小发卡',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: -24,
      offsetY: -4,
      scale: 0.88,
      rotation: -14,
      w: 84,
      h: 84,
      draw(ctx) {
        ctx.save();
        ctx.translate(42, 42);
        for (let i = 0; i < 5; i++) {
          ctx.save();
          ctx.rotate((i * Math.PI * 2) / 5);
          ctx.beginPath();
          ctx.moveTo(0, -4);
          ctx.bezierCurveTo(-16, -12, -16, -34, -4, -34);
          ctx.lineTo(0, -28);
          ctx.lineTo(4, -34);
          ctx.bezierCurveTo(16, -34, 16, -12, 0, -4);
          ctx.closePath();
          ctx.fillStyle = '#FFB7C8';
          ctx.fill();
          ctx.strokeStyle = '#D66D88';
          ctx.lineWidth = 2.4;
          ctx.stroke();
          ctx.restore();
        }
        ctx.beginPath();
        ctx.arc(0, 0, 7.5, 0, Math.PI * 2);
        ctx.fillStyle = '#FFE278';
        ctx.fill();
        ctx.strokeStyle = '#D68A2E';
        ctx.lineWidth = 2.2;
        ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'halo',
      name: '小天使光环',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -22,
      scale: 0.96,
      rotation: 0,
      w: 132,
      h: 52,
      draw(ctx) {
        ctx.save();
        // Soft glow
        ctx.strokeStyle = 'rgba(255, 224, 102, 0.42)';
        ctx.lineWidth = 15;
        ctx.beginPath();
        ctx.ellipse(66, 26, 48, 13, 0, 0, Math.PI * 2);
        ctx.stroke();

        ctx.strokeStyle = '#FFD84D';
        ctx.lineWidth = 7;
        ctx.beginPath();
        ctx.ellipse(66, 26, 48, 13, 0, 0, Math.PI * 2);
        ctx.stroke();

        ctx.strokeStyle = '#FFF8CC';
        ctx.lineWidth = 2.5;
        ctx.beginPath();
        ctx.ellipse(66, 24.5, 46, 11.5, 0, Math.PI * 1.1, Math.PI * 1.9);
        ctx.stroke();
        ctx.restore();
      }
    },

    // --- 脸部 (face, baseY = +4 in head space; eyes are at (±17.2, -2), so yOffset = -6 hits exact eye line!) ---
    {
      id: 'sunglasses',
      name: '酷酷墨镜',
      category: 'face',
      anchor: 'face',
      offsetX: 0,
      offsetY: -6,
      scale: 1.0,
      rotation: 0,
      w: 146,
      h: 56,
      draw(ctx) {
        ctx.save();
        // Bridge
        ctx.strokeStyle = '#1A1A1E';
        ctx.lineWidth = 6;
        ctx.beginPath();
        ctx.moveTo(58, 22);
        ctx.quadraticCurveTo(73, 17, 88, 22);
        ctx.stroke();

        // Lenses
        for (const [lx, sign] of [[10, -1], [84, 1]]) {
          drawRoundedRectPath(ctx, lx, 10, 52, 36, [8, 8, 16, 16]);
          const g = ctx.createLinearGradient(lx, 10, lx, 46);
          g.addColorStop(0, '#363A45');
          g.addColorStop(1, '#14151A');
          ctx.fillStyle = g;
          ctx.fill();
          ctx.strokeStyle = '#101014';
          ctx.lineWidth = 3.6;
          ctx.stroke();

          // Diagonal specular stripe
          ctx.strokeStyle = 'rgba(255,255,255,0.42)';
          ctx.lineWidth = 5;
          ctx.beginPath();
          ctx.moveTo(lx + 11, 36);
          ctx.lineTo(lx + 27, 17);
          ctx.stroke();
          ctx.lineWidth = 2.4;
          ctx.beginPath();
          ctx.moveTo(lx + 24, 38);
          ctx.lineTo(lx + 37, 22);
          ctx.stroke();
        }
        ctx.restore();
      }
    },
    {
      id: 'roundGlasses',
      name: '金丝圆眼镜',
      category: 'face',
      anchor: 'face',
      offsetX: 0,
      offsetY: -6,
      scale: 1.0,
      rotation: 0,
      w: 146,
      h: 62,
      draw(ctx) {
        ctx.save();
        // Subtle lens tint
        for (const cx of [38, 108]) {
          ctx.beginPath();
          ctx.arc(cx, 31, 25, 0, Math.PI * 2);
          ctx.fillStyle = 'rgba(235, 248, 255, 0.22)';
          ctx.fill();
          ctx.strokeStyle = '#D49A38';
          ctx.lineWidth = 4.2;
          ctx.stroke();
          // Tiny glass glint
          ctx.strokeStyle = 'rgba(255,255,255,0.68)';
          ctx.lineWidth = 3;
          ctx.beginPath();
          ctx.arc(cx, 31, 17, Math.PI * 1.15, Math.PI * 1.42);
          ctx.stroke();
        }
        // Bridge
        ctx.strokeStyle = '#D49A38';
        ctx.lineWidth = 4;
        ctx.beginPath();
        ctx.moveTo(63, 29);
        ctx.quadraticCurveTo(73, 23, 83, 29);
        ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'blush',
      name: '害羞粉腮红',
      category: 'face',
      anchor: 'face',
      offsetX: 0,
      offsetY: 8,
      scale: 1.0,
      rotation: 0,
      w: 148,
      h: 36,
      draw(ctx) {
        ctx.save();
        for (const cx of [26, 122]) {
          const g = ctx.createRadialGradient(cx, 18, 2, cx, 18, 22);
          g.addColorStop(0, 'rgba(255, 130, 150, 0.72)');
          g.addColorStop(1, 'rgba(255, 130, 150, 0)');
          ctx.fillStyle = g;
          ctx.beginPath();
          ctx.ellipse(cx, 18, 22, 13, 0, 0, Math.PI * 2);
          ctx.fill();
          ctx.strokeStyle = 'rgba(232, 82, 112, 0.65)';
          ctx.lineWidth = 2.4;
          for (const dx of [-6, 0, 6]) {
            ctx.beginPath();
            ctx.moveTo(cx + dx - 2, 22);
            ctx.lineTo(cx + dx + 3, 14);
            ctx.stroke();
          }
        }
        ctx.restore();
      }
    },
    {
      id: 'bandaid',
      name: '呆萌创可贴',
      category: 'face',
      anchor: 'face',
      offsetX: 24,
      offsetY: 11,
      scale: 0.78,
      rotation: -18,
      w: 76,
      h: 34,
      draw(ctx) {
        ctx.save();
        drawRoundedRectPath(ctx, 6, 5, 64, 24, 12);
        ctx.fillStyle = '#F2C9A2';
        ctx.fill();
        ctx.strokeStyle = '#B8845A';
        ctx.lineWidth = 2.8;
        ctx.stroke();
        drawRoundedRectPath(ctx, 26, 7, 24, 20, 4);
        ctx.fillStyle = '#FFF5E8';
        ctx.fill();
        ctx.fillStyle = '#C9956A';
        for (const [x, y] of [[15, 13], [15, 21], [61, 13], [61, 21]]) {
          ctx.beginPath(); ctx.arc(x, y, 1.8, 0, Math.PI * 2); ctx.fill();
        }
        ctx.restore();
      }
    },

    // --- 颈部 (neck, baseY = -64 in body space) ---
    {
      id: 'bellCollar',
      name: '红项圈金铃铛',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 2,
      scale: 0.96,
      rotation: 0,
      w: 174,
      h: 64,
      draw(ctx) {
        ctx.save();
        // Curved collar strap
        ctx.beginPath();
        ctx.moveTo(14, 16);
        ctx.quadraticCurveTo(87, 46, 160, 16);
        ctx.lineTo(156, 30);
        ctx.quadraticCurveTo(87, 60, 18, 30);
        ctx.closePath();
        ctx.fillStyle = '#D9433A';
        ctx.fill();
        ctx.strokeStyle = '#85221C';
        ctx.lineWidth = 3;
        ctx.stroke();

        // Golden bell
        ctx.beginPath();
        ctx.arc(87, 45, 14, 0, Math.PI * 2);
        const bg = ctx.createRadialGradient(82, 40, 2, 87, 45, 15);
        bg.addColorStop(0, '#FFF199');
        bg.addColorStop(0.55, '#F5BD38');
        bg.addColorStop(1, '#C98418');
        ctx.fillStyle = bg;
        ctx.fill();
        ctx.strokeStyle = '#8A560E';
        ctx.lineWidth = 2.8;
        ctx.stroke();

        // Bell slit
        ctx.strokeStyle = '#754708';
        ctx.lineWidth = 2.5;
        ctx.beginPath();
        ctx.moveTo(76, 48);
        ctx.quadraticCurveTo(87, 52, 98, 48);
        ctx.stroke();
        ctx.fillStyle = '#754708';
        ctx.beginPath(); ctx.arc(87, 52, 2.8, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'redScarf',
      name: '暖冬小红围巾',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 12,
      scale: 0.98,
      rotation: 0,
      w: 186,
      h: 96,
      draw(ctx) {
        ctx.save();
        // Hanging tail on right
        ctx.beginPath();
        ctx.moveTo(116, 36);
        ctx.quadraticCurveTo(132, 62, 128, 84);
        ctx.lineTo(100, 82);
        ctx.quadraticCurveTo(104, 60, 96, 38);
        ctx.closePath();
        ctx.fillStyle = '#C93832';
        ctx.fill();
        ctx.strokeStyle = '#7A1E1B';
        ctx.lineWidth = 3;
        ctx.stroke();

        // Stripes & fringe
        ctx.strokeStyle = '#F7DFB2';
        ctx.lineWidth = 4;
        ctx.beginPath();
        ctx.moveTo(102, 70); ctx.lineTo(126, 72);
        ctx.stroke();
        ctx.strokeStyle = '#A62B26';
        ctx.lineWidth = 3;
        for (const fx of [104, 111, 118, 125]) {
          ctx.beginPath(); ctx.moveTo(fx, 83); ctx.lineTo(fx, 92); ctx.stroke();
        }

        // Main wrapped neck tube
        ctx.beginPath();
        ctx.moveTo(16, 14);
        ctx.quadraticCurveTo(93, 38, 170, 14);
        ctx.quadraticCurveTo(174, 34, 162, 42);
        ctx.quadraticCurveTo(93, 62, 24, 42);
        ctx.quadraticCurveTo(12, 34, 16, 14);
        ctx.closePath();
        const sg = ctx.createLinearGradient(0, 14, 0, 58);
        sg.addColorStop(0, '#E44B42');
        sg.addColorStop(1, '#B8302A');
        ctx.fillStyle = sg;
        ctx.fill();
        ctx.strokeStyle = '#7A1E1B';
        ctx.lineWidth = 3.2;
        ctx.stroke();

        // Cozy knit lines
        ctx.strokeStyle = 'rgba(255,220,200,0.32)';
        ctx.lineWidth = 2.4;
        for (const kx of [44, 72, 100, 128, 148]) {
          ctx.beginPath();
          ctx.moveTo(kx, 26); ctx.lineTo(kx - 3, 44);
          ctx.stroke();
        }
        ctx.restore();
      }
    },
    {
      id: 'bowtie',
      name: '绅士红领结',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 3,
      scale: 0.92,
      rotation: 0,
      w: 102,
      h: 58,
      draw(ctx) {
        ctx.save();
        for (const sign of [-1, 1]) {
          ctx.beginPath();
          ctx.moveTo(51, 29);
          ctx.lineTo(51 + sign * 42, 10);
          ctx.quadraticCurveTo(51 + sign * 48, 29, 51 + sign * 42, 48);
          ctx.closePath();
          ctx.fillStyle = '#D63D44';
          ctx.fill();
          ctx.strokeStyle = '#7D1E24';
          ctx.lineWidth = 3;
          ctx.stroke();
        }
        drawRoundedRectPath(ctx, 42, 18, 18, 22, 7);
        ctx.fillStyle = '#B82E36';
        ctx.fill();
        ctx.strokeStyle = '#7D1E24';
        ctx.lineWidth = 3;
        ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'necktie',
      name: '打工人小领带',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 16,
      scale: 0.90,
      rotation: 0,
      w: 58,
      h: 102,
      pendant: { mode: 'topRing', hingeY: 0.16, slide: 5.6 },
      draw(ctx) {
        ctx.save();
        // Blade
        ctx.beginPath();
        ctx.moveTo(22, 24);
        ctx.lineTo(36, 24);
        ctx.lineTo(44, 78);
        ctx.lineTo(29, 94);
        ctx.lineTo(14, 78);
        ctx.closePath();
        ctx.fillStyle = '#334E7B';
        ctx.fill();
        ctx.strokeStyle = '#1B2A45';
        ctx.lineWidth = 3;
        ctx.stroke();

        // Diagonal gold stripes
        ctx.save();
        ctx.clip();
        ctx.strokeStyle = '#F2BD4B';
        ctx.lineWidth = 5;
        for (const sy of [34, 54, 74]) {
          ctx.beginPath();
          ctx.moveTo(8, sy + 12);
          ctx.lineTo(52, sy - 6);
          ctx.stroke();
        }
        ctx.restore();
        ctx.strokeStyle = '#1B2A45';
        ctx.lineWidth = 3;
        ctx.stroke();

        // Knot
        ctx.beginPath();
        ctx.moveTo(16, 10);
        ctx.lineTo(42, 10);
        ctx.lineTo(36, 27);
        ctx.lineTo(22, 27);
        ctx.closePath();
        ctx.fillStyle = '#294066';
        ctx.fill();
        ctx.stroke();
        ctx.restore();
      }
    },

    // --- 尾尖 (tailTip) ---
    {
      id: 'tailRibbon',
      name: '尾尖蝴蝶结',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: -4,
      offsetY: -2,
      scale: 0.78,
      rotation: -18,
      w: 92,
      h: 72,
      draw(ctx) {
        ctx.save();
        // Trailing tails
        ctx.strokeStyle = '#4FB5A8';
        ctx.lineWidth = 8;
        ctx.beginPath();
        ctx.moveTo(46, 36); ctx.quadraticCurveTo(36, 54, 24, 62);
        ctx.moveTo(46, 36); ctx.quadraticCurveTo(56, 54, 68, 62);
        ctx.stroke();

        for (const sign of [-1, 1]) {
          ctx.beginPath();
          ctx.moveTo(46, 32);
          ctx.bezierCurveTo(46 + sign * 20, 8, 46 + sign * 40, 12, 46 + sign * 36, 32);
          ctx.bezierCurveTo(46 + sign * 40, 50, 46 + sign * 20, 52, 46, 32);
          ctx.closePath();
          ctx.fillStyle = '#70D1C4';
          ctx.fill();
          ctx.strokeStyle = '#337F76';
          ctx.lineWidth = 2.8;
          ctx.stroke();
        }
        ctx.beginPath();
        ctx.arc(46, 32, 8, 0, Math.PI * 2);
        ctx.fillStyle = '#4FB5A8';
        ctx.fill();
        ctx.strokeStyle = '#337F76';
        ctx.lineWidth = 2.6;
        ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'tailStar',
      name: '尾尖小星星',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 6,
      offsetY: -4,
      scale: 0.80,
      rotation: 12,
      w: 76,
      h: 76,
      draw(ctx) {
        ctx.save();
        ctx.translate(38, 38);
        ctx.beginPath();
        for (let i = 0; i < 10; i++) {
          const r = i % 2 === 0 ? 30 : 14;
          const a = -Math.PI / 2 + (i * Math.PI) / 5;
          const x = Math.cos(a) * r, y = Math.sin(a) * r;
          if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        }
        ctx.closePath();
        const g = ctx.createLinearGradient(0, -30, 0, 30);
        g.addColorStop(0, '#FFF18A');
        g.addColorStop(1, '#F5B52E');
        ctx.fillStyle = g;
        ctx.fill();
        ctx.strokeStyle = '#A86E14';
        ctx.lineWidth = 3;
        ctx.stroke();
        ctx.restore();
      }
    },

    // --- 长鑫打工人专属配饰 (CXMT, 1.4.0+ 通用) ---
    {
      id: 'cxmtChipClip',
      name: '长鑫芯片发卡',
      category: 'headTop',
      cxmt: true,
      anchor: 'headTop',
      offsetX: 28,
      offsetY: -2,
      scale: 0.78,
      rotation: 16,
      w: 112,
      h: 92,
      draw(ctx) {
        ctx.save();
        // Metallic hairpin clip backing
        ctx.fillStyle = '#D5DEE8';
        ctx.strokeStyle = '#4B5868';
        ctx.lineWidth = 2.6;
        drawRoundedRectPath(ctx, 14, 52, 84, 14, 7);
        ctx.fill();
        ctx.stroke();
        // Gold DRAM pins (top & bottom)
        ctx.fillStyle = '#F5C443';
        ctx.strokeStyle = '#8F6210';
        ctx.lineWidth = 1.6;
        for (let i = 0; i < 6; i++) {
          const px = 26 + i * 11;
          ctx.fillRect(px, 14, 5, 11);
          ctx.strokeRect(px, 14, 5, 11);
          ctx.fillRect(px, 65, 5, 11);
          ctx.strokeRect(px, 65, 5, 11);
        }
        // CXMT Blue chip package
        const g = ctx.createLinearGradient(20, 22, 92, 68);
        g.addColorStop(0, '#286CE0');
        g.addColorStop(1, '#143F94');
        ctx.fillStyle = g;
        ctx.strokeStyle = '#0E285E';
        ctx.lineWidth = 3.2;
        drawRoundedRectPath(ctx, 20, 22, 72, 46, 9);
        ctx.fill();
        ctx.stroke();
        // Inner die frame + pin-1 dot
        ctx.strokeStyle = 'rgba(255,255,255,0.35)';
        ctx.lineWidth = 1.6;
        drawRoundedRectPath(ctx, 26, 28, 60, 34, 5);
        ctx.stroke();
        ctx.fillStyle = '#93C5FD';
        ctx.beginPath();
        ctx.arc(32, 34, 2.5, 0, Math.PI * 2);
        ctx.fill();
        // Crisp CXMT silkscreen
        ctx.fillStyle = '#FFFFFF';
        ctx.font = '800 15px "PingFang SC", "Microsoft YaHei", system-ui, sans-serif';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText('CXMT', 56, 46);
        ctx.restore();
      }
    },
    {
      id: 'cxmtCleanCap',
      name: '长鑫无尘帽',
      category: 'headTop',
      cxmt: true,
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -10,
      scale: 0.96,
      rotation: 0,
      w: 168,
      h: 96,
      draw(ctx) {
        ctx.save();
        // Soft puffy cleanroom cap dome
        const dome = ctx.createLinearGradient(84, 10, 84, 78);
        dome.addColorStop(0, '#FFFFFF');
        dome.addColorStop(0.65, '#EBF4FF');
        dome.addColorStop(1, '#C9E0FF');
        ctx.beginPath();
        ctx.moveTo(22, 66);
        ctx.bezierCurveTo(16, 28, 46, 10, 84, 10);
        ctx.bezierCurveTo(122, 10, 152, 28, 146, 66);
        ctx.quadraticCurveTo(84, 78, 22, 66);
        ctx.closePath();
        ctx.fillStyle = dome;
        ctx.fill();
        ctx.strokeStyle = '#1E5CC7';
        ctx.lineWidth = 3.2;
        ctx.stroke();
        // Elastic pleated band in CXMT Blue
        ctx.beginPath();
        ctx.moveTo(20, 62);
        ctx.quadraticCurveTo(84, 76, 148, 62);
        ctx.lineTo(145, 76);
        ctx.quadraticCurveTo(84, 90, 23, 76);
        ctx.closePath();
        ctx.fillStyle = '#1E5CC7';
        ctx.fill();
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 3;
        ctx.stroke();
        // Soft vertical pleats on cap
        ctx.strokeStyle = 'rgba(30, 92, 199, 0.22)';
        ctx.lineWidth = 2;
        for (const px of [52, 84, 116]) {
          ctx.beginPath();
          ctx.moveTo(px, 18);
          ctx.quadraticCurveTo(px + (px < 84 ? -5 : px > 84 ? 5 : 0), 42, px, 64);
          ctx.stroke();
        }
        // Mini silicon wafer emblem in center
        ctx.beginPath();
        ctx.arc(84, 42, 14, 0, Math.PI * 2);
        const wg = ctx.createLinearGradient(70, 28, 98, 56);
        wg.addColorStop(0, '#93C5FD');
        wg.addColorStop(0.5, '#3B82F6');
        wg.addColorStop(1, '#1D4ED8');
        ctx.fillStyle = wg;
        ctx.fill();
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 2.4;
        ctx.stroke();
        // Wafer grid lines
        ctx.save();
        ctx.beginPath();
        ctx.arc(84, 42, 12, 0, Math.PI * 2);
        ctx.clip();
        ctx.strokeStyle = 'rgba(255,255,255,0.55)';
        ctx.lineWidth = 1.2;
        for (let d = -8; d <= 8; d += 5) {
          ctx.beginPath(); ctx.moveTo(84 + d, 28); ctx.lineTo(84 + d, 56); ctx.stroke();
          ctx.beginPath(); ctx.moveTo(70, 42 + d); ctx.lineTo(98, 42 + d); ctx.stroke();
        }
        ctx.restore();
        ctx.restore();
      }
    },
    {
      id: 'cxmtWaferCollar',
      name: '长鑫晶圆项圈',
      category: 'neck',
      cxmt: true,
      anchor: 'neck',
      offsetX: 0,
      offsetY: 12,
      scale: 0.48,
      rotation: 0,
      w: 500,
      h: 216,
      pendant: { mode: 'collarSplit', splitY: 0.3889, slide: 6.4 },
      draw(ctx, w) {
        ctx.save();
        const cx = w / 2;
        const xTop = 192;
        const xBot = 196;
        // Full-width CXMT Blue collar strap strictly in y <= 84 (matches 2-part hinge!)
        ctx.beginPath();
        ctx.moveTo(cx - xTop, 20);
        ctx.quadraticCurveTo(cx, 82, cx + xTop, 20);
        ctx.quadraticCurveTo(cx + xBot + 4, 34, cx + xBot - 4, 48);
        ctx.quadraticCurveTo(cx, 112, cx - xBot + 4, 48);
        ctx.quadraticCurveTo(cx - xBot - 4, 34, cx - xTop, 20);
        ctx.closePath();
        ctx.fillStyle = '#1E5CC7';
        ctx.fill();
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 6;
        ctx.stroke();
        // Stitch highlight
        ctx.beginPath();
        ctx.moveTo(cx - xTop + 18, 36);
        ctx.quadraticCurveTo(cx, 95, cx + xTop - 18, 36);
        ctx.strokeStyle = 'rgba(255,255,255,0.28)';
        ctx.lineWidth = 3;
        ctx.setLineDash([10, 10]);
        ctx.stroke();
        ctx.setLineDash([]);

        // Hanging silver ring + iridescent silicon wafer charm (strictly in y >= 84)
        ctx.beginPath();
        ctx.arc(cx, 93, 9, 0, Math.PI * 2);
        ctx.fillStyle = '#E6EEF9';
        ctx.fill();
        ctx.strokeStyle = '#334155';
        ctx.lineWidth = 5;
        ctx.stroke();

        ctx.beginPath();
        ctx.arc(cx, 132, 34, 0, Math.PI * 2);
        const wg = ctx.createLinearGradient(cx - 34, 98, cx + 34, 166);
        wg.addColorStop(0, '#BAE6FD');
        wg.addColorStop(0.35, '#60A5FA');
        wg.addColorStop(0.7, '#A78BFA');
        wg.addColorStop(1, '#2563EB');
        ctx.fillStyle = wg;
        ctx.fill();
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 6;
        ctx.stroke();
        // Die grid inside wafer
        ctx.save();
        ctx.beginPath();
        ctx.arc(cx, 132, 30, 0, Math.PI * 2);
        ctx.clip();
        ctx.strokeStyle = 'rgba(255,255,255,0.58)';
        ctx.lineWidth = 2.4;
        for (let d = -22; d <= 22; d += 11) {
          ctx.beginPath(); ctx.moveTo(cx + d, 98); ctx.lineTo(cx + d, 166); ctx.stroke();
          ctx.beginPath(); ctx.moveTo(cx - 34, 132 + d); ctx.lineTo(cx + 34, 132 + d); ctx.stroke();
        }
        ctx.fillStyle = 'rgba(255,255,255,0.34)';
        ctx.beginPath();
        ctx.ellipse(cx - 11, 118, 13, 7, -0.5, 0, Math.PI * 2);
        ctx.fill();
        ctx.restore();
        ctx.restore();
      }
    },
    // --- 长鑫桌面摆件 (desk, 固定在桌面，绝不随小猫移动) ---
    {
      id: 'cxmtCoffee',
      name: '长鑫续命咖啡',
      category: 'desk',
      cxmt: true,
      anchor: 'desk',
      offsetX: 112,
      offsetY: -6,
      scale: 0.78,
      rotation: 0,
      w: 104,
      h: 120,
      draw(ctx) {
        ctx.save();
        // Grounding desk shadow
        ctx.fillStyle = 'rgba(28, 36, 52, 0.16)';
        ctx.beginPath();
        ctx.ellipse(52, 106, 26, 7.5, 0, 0, Math.PI * 2);
        ctx.fill();
        // Straw
        ctx.strokeStyle = '#1E5CC7';
        ctx.lineWidth = 6;
        ctx.beginPath();
        ctx.moveTo(58, 28);
        ctx.lineTo(66, 8);
        ctx.stroke();
        // Cup body (iced americano)
        ctx.beginPath();
        ctx.moveTo(26, 38);
        ctx.lineTo(78, 38);
        ctx.lineTo(70, 102);
        ctx.lineTo(34, 102);
        ctx.closePath();
        const cg = ctx.createLinearGradient(52, 38, 52, 102);
        cg.addColorStop(0, '#D6A46E');
        cg.addColorStop(0.28, '#6B3E26');
        cg.addColorStop(1, '#3B1F11');
        ctx.fillStyle = cg;
        ctx.fill();
        ctx.strokeStyle = '#2B170C';
        ctx.lineWidth = 3;
        ctx.stroke();
        // Ice cubes
        ctx.fillStyle = 'rgba(255,255,255,0.48)';
        drawRoundedRectPath(ctx, 36, 42, 12, 9, 2); ctx.fill();
        drawRoundedRectPath(ctx, 54, 43, 11, 8, 2); ctx.fill();
        // CXMT Blue cup sleeve
        ctx.beginPath();
        ctx.moveTo(29, 56);
        ctx.lineTo(75, 56);
        ctx.lineTo(72, 86);
        ctx.lineTo(32, 86);
        ctx.closePath();
        ctx.fillStyle = '#1E5CC7';
        ctx.fill();
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 2.6;
        ctx.stroke();
        ctx.fillStyle = '#FFFFFF';
        ctx.font = '800 12px "PingFang SC", "Microsoft YaHei", system-ui, sans-serif';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText('CXMT', 52, 71);
        // Clear domed lid
        ctx.beginPath();
        ctx.moveTo(22, 38);
        ctx.quadraticCurveTo(52, 16, 82, 38);
        ctx.closePath();
        ctx.fillStyle = 'rgba(241, 247, 255, 0.90)';
        ctx.fill();
        ctx.strokeStyle = '#3B5998';
        ctx.lineWidth = 2.8;
        ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'cxmtWaferStand',
      name: '长鑫晶圆展示座',
      category: 'desk',
      cxmt: true,
      anchor: 'desk',
      offsetX: -106,
      offsetY: -22,
      scale: 0.78,
      rotation: 0,
      w: 116,
      h: 118,
      draw(ctx) {
        ctx.save();
        // Desk shadow
        ctx.fillStyle = 'rgba(24, 34, 54, 0.16)';
        ctx.beginPath();
        ctx.ellipse(58, 105, 36, 8, 0, 0, Math.PI * 2);
        ctx.fill();
        // Back easel leg
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 5;
        ctx.beginPath();
        ctx.moveTo(58, 56);
        ctx.lineTo(74, 96);
        ctx.stroke();
        // 12-inch iridescent silicon wafer disc
        ctx.beginPath();
        ctx.arc(58, 50, 38, 0, Math.PI * 2);
        const wg = ctx.createLinearGradient(20, 12, 96, 88);
        wg.addColorStop(0, '#DBEAFE');
        wg.addColorStop(0.28, '#60A5FA');
        wg.addColorStop(0.55, '#818CF8');
        wg.addColorStop(0.8, '#2563EB');
        wg.addColorStop(1, '#1E40AF');
        ctx.fillStyle = wg;
        ctx.fill();
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 3.2;
        ctx.stroke();
        // Fine silicon die grid clipped inside wafer
        ctx.save();
        ctx.beginPath();
        ctx.arc(58, 50, 35, 0, Math.PI * 2);
        ctx.clip();
        ctx.strokeStyle = 'rgba(255,255,255,0.42)';
        ctx.lineWidth = 1.25;
        for (let d = -30; d <= 30; d += 7.5) {
          ctx.beginPath(); ctx.moveTo(58 + d, 12); ctx.lineTo(58 + d, 88); ctx.stroke();
          ctx.beginPath(); ctx.moveTo(20, 50 + d); ctx.lineTo(96, 50 + d); ctx.stroke();
        }
        // Diagonal rainbow specular reflection
        const sheen = ctx.createLinearGradient(24, 24, 88, 74);
        sheen.addColorStop(0, 'rgba(255,255,255,0)');
        sheen.addColorStop(0.45, 'rgba(255,255,255,0.42)');
        sheen.addColorStop(0.55, 'rgba(186,230,253,0.28)');
        sheen.addColorStop(1, 'rgba(255,255,255,0)');
        ctx.fillStyle = sheen;
        ctx.fillRect(18, 12, 80, 78);
        ctx.restore();
        // Wafer bottom notch
        ctx.fillStyle = '#12357A';
        ctx.beginPath();
        ctx.arc(58, 86, 3.2, 0, Math.PI * 2);
        ctx.fill();
        // CXMT Blue acrylic stand base
        drawRoundedRectPath(ctx, 24, 84, 68, 20, 7);
        const bg = ctx.createLinearGradient(24, 84, 24, 104);
        bg.addColorStop(0, '#286CE0');
        bg.addColorStop(1, '#16459E');
        ctx.fillStyle = bg;
        ctx.fill();
        ctx.strokeStyle = '#0F2C6B';
        ctx.lineWidth = 2.8;
        ctx.stroke();
        ctx.fillStyle = '#FFFFFF';
        ctx.font = '800 11px "PingFang SC", "Microsoft YaHei", system-ui, sans-serif';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText('CXMT', 58, 94.5);
        ctx.restore();
      }
    },
    {
      id: 'cxmtDramStick',
      name: '长鑫 DDR5 内存条',
      category: 'desk',
      cxmt: true,
      anchor: 'desk',
      offsetX: 110,
      offsetY: -16,
      scale: 0.72,
      rotation: 0,
      w: 144,
      h: 82,
      draw(ctx) {
        ctx.save();
        // Desk shadow
        ctx.fillStyle = 'rgba(24, 34, 54, 0.15)';
        ctx.beginPath();
        ctx.ellipse(72, 68, 56, 7.5, 0, 0, Math.PI * 2);
        ctx.fill();
        // Dark PCB backing
        drawRoundedRectPath(ctx, 14, 20, 116, 40, 6);
        ctx.fillStyle = '#1C2636';
        ctx.fill();
        ctx.strokeStyle = '#0E1726';
        ctx.lineWidth = 2.8;
        ctx.stroke();
        // Gold edge connector fingers (with center notch)
        ctx.fillStyle = '#F5C443';
        for (let x = 20; x <= 62; x += 5) ctx.fillRect(x, 53, 3, 7);
        for (let x = 76; x <= 120; x += 5) ctx.fillRect(x, 53, 3, 7);
        // CXMT Blue stylized heatsink armor
        const hg = ctx.createLinearGradient(12, 14, 132, 54);
        hg.addColorStop(0, '#3074EB');
        hg.addColorStop(0.55, '#1E5CC7');
        hg.addColorStop(1, '#123C8C');
        ctx.beginPath();
        ctx.moveTo(14, 24);
        ctx.lineTo(24, 14);
        ctx.lineTo(120, 14);
        ctx.lineTo(130, 24);
        ctx.lineTo(130, 52);
        ctx.lineTo(14, 52);
        ctx.closePath();
        ctx.fillStyle = hg;
        ctx.fill();
        ctx.strokeStyle = '#0E285E';
        ctx.lineWidth = 3;
        ctx.stroke();
        // Top cyber light bar accent
        drawRoundedRectPath(ctx, 32, 16.5, 80, 5, 2.5);
        ctx.fillStyle = '#93C5FD';
        ctx.fill();
        // White CXMT DDR5 print
        ctx.fillStyle = '#FFFFFF';
        ctx.font = '800 13px "PingFang SC", "Microsoft YaHei", system-ui, sans-serif';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText('CXMT DDR5', 72, 37);
        ctx.restore();
      }
    },
    {
      id: 'cxmtMug',
      name: '长鑫保温杯',
      category: 'desk',
      cxmt: true,
      anchor: 'desk',
      offsetX: -106,
      offsetY: -12,
      scale: 0.76,
      rotation: 0,
      w: 102,
      h: 118,
      draw(ctx) {
        ctx.save();
        // Desk shadow
        ctx.fillStyle = 'rgba(24, 34, 54, 0.16)';
        ctx.beginPath();
        ctx.ellipse(50, 105, 26, 7, 0, 0, Math.PI * 2);
        ctx.fill();
        // Gentle steam curls
        ctx.strokeStyle = 'rgba(148, 163, 184, 0.75)';
        ctx.lineWidth = 2.6;
        for (const sx of [40, 52, 63]) {
          ctx.beginPath();
          ctx.moveTo(sx, 28);
          ctx.quadraticCurveTo(sx - 5, 20, sx + 2, 12);
          ctx.stroke();
        }
        // Handle on right
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 7.5;
        ctx.beginPath();
        ctx.arc(73, 66, 13, -Math.PI * 0.45, Math.PI * 0.45);
        ctx.stroke();
        ctx.strokeStyle = '#286CE0';
        ctx.lineWidth = 3.5;
        ctx.beginPath();
        ctx.arc(73, 66, 13, -Math.PI * 0.45, Math.PI * 0.45);
        ctx.stroke();
        // Matte CXMT Blue tumbler body
        drawRoundedRectPath(ctx, 25, 36, 50, 66, 11);
        const mg = ctx.createLinearGradient(25, 36, 75, 102);
        mg.addColorStop(0, '#3278EE');
        mg.addColorStop(0.5, '#1E5CC7');
        mg.addColorStop(1, '#133F91');
        ctx.fillStyle = mg;
        ctx.fill();
        ctx.strokeStyle = '#0F2C6B';
        ctx.lineWidth = 3;
        ctx.stroke();
        // Metallic rim lid
        drawRoundedRectPath(ctx, 23, 33, 54, 11, 5);
        ctx.fillStyle = '#E2E8F0';
        ctx.fill();
        ctx.strokeStyle = '#334155';
        ctx.lineWidth = 2.6;
        ctx.stroke();
        // White CXMT emblem
        ctx.fillStyle = '#FFFFFF';
        ctx.font = '800 12px "PingFang SC", "Microsoft YaHei", system-ui, sans-serif';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText('CXMT', 50, 69);
        ctx.restore();
      }
    },
    {
      id: 'cxmtPlant',
      name: '长鑫工位小盆栽',
      category: 'desk',
      cxmt: true,
      anchor: 'desk',
      offsetX: 112,
      offsetY: -10,
      scale: 0.78,
      rotation: 0,
      w: 104,
      h: 118,
      draw(ctx) {
        ctx.save();
        // Desk shadow
        ctx.fillStyle = 'rgba(24, 34, 54, 0.16)';
        ctx.beginPath();
        ctx.ellipse(52, 105, 27, 7.5, 0, 0, Math.PI * 2);
        ctx.fill();
        // Cute round succulent / mini cactus leaves
        ctx.fillStyle = '#53B46F';
        ctx.strokeStyle = '#215A33';
        ctx.lineWidth = 2.8;
        // Side buds
        ctx.beginPath(); ctx.ellipse(31, 54, 12, 17, -0.35, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.beginPath(); ctx.ellipse(73, 54, 12, 17, 0.35, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Center plump body
        const pg = ctx.createRadialGradient(46, 38, 4, 52, 48, 26);
        pg.addColorStop(0, '#86EFAC');
        pg.addColorStop(0.55, '#4ADE80');
        pg.addColorStop(1, '#228B4E');
        ctx.fillStyle = pg;
        ctx.beginPath(); ctx.ellipse(52, 47, 19, 24, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Tiny yellow flower on top
        ctx.fillStyle = '#FDE047';
        ctx.strokeStyle = '#A16207';
        ctx.lineWidth = 1.8;
        for (let i = 0; i < 5; i++) {
          const a = (i / 5) * Math.PI * 2 - Math.PI / 2;
          ctx.beginPath();
          ctx.arc(52 + Math.cos(a) * 5.5, 22 + Math.sin(a) * 5.5, 4, 0, Math.PI * 2);
          ctx.fill(); ctx.stroke();
        }
        ctx.fillStyle = '#F59E0B';
        ctx.beginPath(); ctx.arc(52, 22, 3.2, 0, Math.PI * 2); ctx.fill();
        // CXMT Blue ceramic pot
        ctx.beginPath();
        ctx.moveTo(26, 66);
        ctx.lineTo(78, 66);
        ctx.lineTo(70, 102);
        ctx.lineTo(34, 102);
        ctx.closePath();
        ctx.fillStyle = '#1E5CC7';
        ctx.fill();
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 3;
        ctx.stroke();
        // Pot rim
        drawRoundedRectPath(ctx, 22, 60, 60, 11, 5);
        ctx.fillStyle = '#3B82F6';
        ctx.fill();
        ctx.strokeStyle = '#12357A';
        ctx.lineWidth = 2.8;
        ctx.stroke();
        // Mini white CXMT text on pot
        ctx.fillStyle = '#FFFFFF';
        ctx.font = '800 10.5px "PingFang SC", "Microsoft YaHei", system-ui, sans-serif';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText('CXMT', 52, 86);
        ctx.restore();
      }
    },

    // =========================================================================
    // 新增 50 款精致 2× 矢量装饰品（摆件 / 头顶 / 脸部 / 颈部 / 尾尖 各 +10 款）
    // =========================================================================

    // --- 摆件 (desk) +10 ---
    {
      id: 'deskGoldIngot',
      name: '发薪金元宝',
      category: 'desk',
      anchor: 'desk',
      offsetX: -108,
      offsetY: 16,
      scale: 0.78,
      rotation: 0,
      w: 116,
      h: 82,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = 'rgba(40, 28, 12, 0.18)';
        ctx.beginPath(); ctx.ellipse(58, 70, 40, 8, 0, 0, Math.PI * 2); ctx.fill();
        // Red festive mat
        ctx.fillStyle = '#D93B3B';
        ctx.strokeStyle = '#7E1A1A';
        ctx.lineWidth = 2.6;
        drawRoundedRectPath(ctx, 18, 57, 80, 14, 7);
        ctx.fill(); ctx.stroke();
        // Golden dome center
        const dg = ctx.createRadialGradient(54, 22, 4, 58, 30, 26);
        dg.addColorStop(0, '#FFF8C4'); dg.addColorStop(0.55, '#F5B938'); dg.addColorStop(1, '#C98316');
        ctx.fillStyle = dg;
        ctx.strokeStyle = '#7D4B0A';
        ctx.lineWidth = 3;
        ctx.beginPath(); ctx.ellipse(58, 34, 23, 18, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Boat-shaped ingot body
        const bg = ctx.createLinearGradient(14, 24, 14, 62);
        bg.addColorStop(0, '#FFE478'); bg.addColorStop(0.55, '#F2AE2E'); bg.addColorStop(1, '#C77E12');
        ctx.fillStyle = bg;
        ctx.beginPath();
        ctx.moveTo(14, 34);
        ctx.quadraticCurveTo(36, 46, 58, 46);
        ctx.quadraticCurveTo(80, 46, 102, 34);
        ctx.quadraticCurveTo(96, 60, 58, 62);
        ctx.quadraticCurveTo(20, 60, 14, 34);
        ctx.closePath();
        ctx.fill(); ctx.stroke();
        // Sparkle glint
        ctx.fillStyle = '#FFFDF0';
        ctx.beginPath(); ctx.arc(46, 28, 3.2, 0, Math.PI * 2); ctx.fill();
        ctx.beginPath(); ctx.arc(82, 45, 2.2, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'deskFishTin',
      name: '小鱼干罐头',
      category: 'desk',
      anchor: 'desk',
      offsetX: 112,
      offsetY: 16,
      scale: 0.78,
      rotation: 0,
      w: 112,
      h: 92,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = 'rgba(24, 34, 54, 0.16)';
        ctx.beginPath(); ctx.ellipse(56, 80, 38, 8, 0, 0, Math.PI * 2); ctx.fill();
        // Open curled lid on back
        ctx.fillStyle = '#DCE4EE';
        ctx.strokeStyle = '#536275';
        ctx.lineWidth = 2.6;
        ctx.beginPath(); ctx.ellipse(66, 25, 24, 10, -0.35, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.beginPath(); ctx.arc(86, 17, 5, 0, Math.PI * 2); ctx.stroke();
        // Can cylinder body
        drawRoundedRectPath(ctx, 18, 38, 76, 40, 10);
        const cg = ctx.createLinearGradient(18, 38, 94, 38);
        cg.addColorStop(0, '#3B82F6'); cg.addColorStop(0.5, '#60A5FA'); cg.addColorStop(1, '#2563EB');
        ctx.fillStyle = cg;
        ctx.strokeStyle = '#1E3A8A';
        ctx.lineWidth = 3;
        ctx.fill(); ctx.stroke();
        // Rim ellipse
        ctx.fillStyle = '#F3F7FC';
        ctx.strokeStyle = '#536275';
        ctx.lineWidth = 2.6;
        ctx.beginPath(); ctx.ellipse(56, 40, 38, 12, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Cute fish icon on label
        ctx.fillStyle = '#FFE484';
        ctx.strokeStyle = '#854D0E';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.ellipse(54, 61, 14, 7.5, 0, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
        ctx.beginPath();
        ctx.moveTo(67, 61); ctx.lineTo(76, 54); ctx.lineTo(76, 68); ctx.closePath();
        ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#1E293B';
        ctx.beginPath(); ctx.arc(46, 60, 1.8, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'deskMilkTea',
      name: '续命珍珠奶茶',
      category: 'desk',
      anchor: 'desk',
      offsetX: -112,
      offsetY: -8,
      scale: 0.78,
      rotation: 0,
      w: 96,
      h: 124,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = 'rgba(40, 28, 18, 0.16)';
        ctx.beginPath(); ctx.ellipse(48, 114, 26, 7, 0, 0, Math.PI * 2); ctx.fill();
        // Straw
        ctx.fillStyle = '#F97316';
        ctx.strokeStyle = '#7C2D12';
        ctx.lineWidth = 2.6;
        ctx.beginPath();
        ctx.moveTo(48, 10); ctx.lineTo(58, 10); ctx.lineTo(52, 54); ctx.lineTo(42, 54); ctx.closePath();
        ctx.fill(); ctx.stroke();
        // Dome lid
        ctx.fillStyle = 'rgba(255,255,255,0.82)';
        ctx.strokeStyle = '#8C6239';
        ctx.lineWidth = 2.6;
        ctx.beginPath(); ctx.arc(48, 46, 26, Math.PI, 0); ctx.closePath(); ctx.fill(); ctx.stroke();
        // Cup body
        ctx.beginPath();
        ctx.moveTo(22, 46); ctx.lineTo(74, 46); ctx.lineTo(66, 110); ctx.lineTo(30, 110); ctx.closePath();
        const tg = ctx.createLinearGradient(0, 46, 0, 110);
        tg.addColorStop(0, '#F5DEC4'); tg.addColorStop(0.55, '#DFB07C'); tg.addColorStop(1, '#BD844D');
        ctx.fillStyle = tg; ctx.fill(); ctx.stroke();
        // Boba pearls at bottom
        ctx.fillStyle = '#3B2314';
        for (const [bx, by] of [[37, 101], [47, 103], [57, 101], [42, 93], [52, 94], [60, 93]]) {
          ctx.beginPath(); ctx.arc(bx, by, 4.3, 0, Math.PI * 2); ctx.fill();
        }
        // Lid rim
        drawRoundedRectPath(ctx, 18, 42, 60, 8, 4);
        ctx.fillStyle = '#FFFFFF'; ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'deskCxmtFoup',
      name: '长鑫晶圆盒 FOUP',
      category: 'desk',
      cxmt: true,
      anchor: 'desk',
      offsetX: -110,
      offsetY: -2,
      scale: 0.76,
      rotation: 0,
      w: 112,
      h: 108,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = 'rgba(18, 53, 122, 0.18)';
        ctx.beginPath(); ctx.ellipse(56, 98, 36, 7.5, 0, 0, Math.PI * 2); ctx.fill();
        // Top OHT flange
        drawRoundedRectPath(ctx, 40, 10, 32, 10, 4);
        ctx.fillStyle = '#1E5CC7'; ctx.strokeStyle = '#12357A'; ctx.lineWidth = 2.6;
        ctx.fill(); ctx.stroke();
        ctx.fillRect(50, 18, 12, 8);
        // Main FOUP shell
        drawRoundedRectPath(ctx, 18, 24, 76, 70, 12);
        const fg = ctx.createLinearGradient(18, 24, 94, 94);
        fg.addColorStop(0, '#F8FBFF'); fg.addColorStop(1, '#D8E7FA');
        ctx.fillStyle = fg; ctx.strokeStyle = '#12357A'; ctx.lineWidth = 3;
        ctx.fill(); ctx.stroke();
        // Front smoked window with stacked glowing wafers
        drawRoundedRectPath(ctx, 28, 34, 56, 42, 7);
        ctx.fillStyle = '#172554'; ctx.fill(); ctx.stroke();
        for (let wy = 41; wy <= 69; wy += 7) {
          ctx.fillStyle = wy === 55 ? '#60A5FA' : '#93C5FD';
          ctx.fillRect(34, wy, 44, 3);
        }
        // CXMT blue bottom bar
        drawRoundedRectPath(ctx, 26, 80, 60, 10, 4);
        ctx.fillStyle = '#1E5CC7'; ctx.fill();
        ctx.fillStyle = '#FFFFFF';
        ctx.font = '800 8.5px "PingFang SC", system-ui, sans-serif';
        ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
        ctx.fillText('FOUP · CXMT', 56, 85);
        ctx.restore();
      }
    },
    {
      id: 'deskCxmtOscillo',
      name: '示波器小屏',
      category: 'desk',
      cxmt: true,
      anchor: 'desk',
      offsetX: 112,
      offsetY: -10,
      scale: 0.78,
      rotation: 0,
      w: 118,
      h: 92,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = 'rgba(15, 23, 42, 0.18)';
        ctx.beginPath(); ctx.ellipse(59, 82, 42, 7, 0, 0, Math.PI * 2); ctx.fill();
        // Chassis
        drawRoundedRectPath(ctx, 12, 16, 94, 62, 10);
        ctx.fillStyle = '#E2E8F0'; ctx.strokeStyle = '#1E293B'; ctx.lineWidth = 3;
        ctx.fill(); ctx.stroke();
        // Dark green/navy CRT screen
        drawRoundedRectPath(ctx, 20, 24, 58, 46, 6);
        ctx.fillStyle = '#0F172A'; ctx.fill();
        // Grid lines
        ctx.strokeStyle = 'rgba(56, 189, 248, 0.22)'; ctx.lineWidth = 1;
        for (let gx = 32; gx < 76; gx += 12) { ctx.beginPath(); ctx.moveTo(gx, 25); ctx.lineTo(gx, 69); ctx.stroke(); }
        for (let gy = 36; gy < 68; gy += 11) { ctx.beginPath(); ctx.moveTo(21, gy); ctx.lineTo(77, gy); ctx.stroke(); }
        // Crisp DRAM green waveform
        ctx.strokeStyle = '#4ADE80'; ctx.lineWidth = 2.6;
        ctx.beginPath();
        ctx.moveTo(23, 52); ctx.lineTo(31, 52); ctx.lineTo(34, 34); ctx.lineTo(44, 34);
        ctx.lineTo(47, 56); ctx.lineTo(56, 56); ctx.lineTo(59, 36); ctx.lineTo(68, 36); ctx.lineTo(74, 52);
        ctx.stroke();
        // Knobs on right panel
        ctx.fillStyle = '#1E5CC7';
        ctx.beginPath(); ctx.arc(91, 34, 6.5, 0, Math.PI * 2); ctx.fill();
        ctx.fillStyle = '#F59E0B';
        ctx.beginPath(); ctx.arc(91, 52, 5.5, 0, Math.PI * 2); ctx.fill();
        ctx.fillStyle = '#22C55E';
        ctx.beginPath(); ctx.arc(91, 65, 3, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'deskLuckyCat',
      name: '迷你招财猫',
      category: 'desk',
      anchor: 'desk',
      offsetX: 112,
      offsetY: -6,
      scale: 0.78,
      rotation: 0,
      w: 96,
      h: 114,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = 'rgba(40, 28, 18, 0.16)';
        ctx.beginPath(); ctx.ellipse(48, 104, 28, 7, 0, 0, Math.PI * 2); ctx.fill();
        // Cushion
        drawRoundedRectPath(ctx, 18, 90, 60, 13, 6);
        ctx.fillStyle = '#DC2626'; ctx.strokeStyle = '#7F1D1D'; ctx.lineWidth = 2.6;
        ctx.fill(); ctx.stroke();
        // White chubby body + head
        ctx.fillStyle = '#FFFDF9'; ctx.strokeStyle = '#473E3A'; ctx.lineWidth = 2.8;
        ctx.beginPath(); ctx.ellipse(48, 72, 26, 22, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Ears
        ctx.beginPath(); ctx.moveTo(28, 36); ctx.lineTo(24, 16); ctx.lineTo(40, 26); ctx.closePath(); ctx.fill(); ctx.stroke();
        ctx.beginPath(); ctx.moveTo(68, 36); ctx.lineTo(72, 16); ctx.lineTo(56, 26); ctx.closePath(); ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#FDA4AF';
        ctx.beginPath(); ctx.moveTo(29, 32); ctx.lineTo(27, 21); ctx.lineTo(36, 27); ctx.closePath(); ctx.fill();
        ctx.beginPath(); ctx.moveTo(67, 32); ctx.lineTo(69, 21); ctx.lineTo(60, 27); ctx.closePath(); ctx.fill();
        // Head
        ctx.fillStyle = '#FFFDF9';
        ctx.beginPath(); ctx.ellipse(48, 40, 24, 19, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Raised left paw
        ctx.beginPath(); ctx.ellipse(22, 42, 8.5, 13, -0.3, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Red collar + gold coin (Koban)
        ctx.strokeStyle = '#DC2626'; ctx.lineWidth = 5;
        ctx.beginPath(); ctx.arc(48, 52, 16, 0.25, Math.PI - 0.25); ctx.stroke();
        ctx.fillStyle = '#FACC15'; ctx.strokeStyle = '#92400E'; ctx.lineWidth = 2.2;
        ctx.beginPath(); ctx.ellipse(54, 74, 11, 14, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Happy eyes
        ctx.strokeStyle = '#292524'; ctx.lineWidth = 2.4;
        ctx.beginPath(); ctx.arc(39, 39, 4.5, Math.PI * 1.1, Math.PI * 1.9); ctx.stroke();
        ctx.beginPath(); ctx.arc(57, 39, 4.5, Math.PI * 1.1, Math.PI * 1.9); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'deskDeskLamp',
      name: '护眼小台灯',
      category: 'desk',
      anchor: 'desk',
      offsetX: -112,
      offsetY: -16,
      scale: 0.78,
      rotation: 0,
      w: 112,
      h: 126,
      draw(ctx) {
        ctx.save();
        // Warm glow cone
        const lg = ctx.createRadialGradient(72, 48, 4, 76, 86, 46);
        lg.addColorStop(0, 'rgba(254, 240, 138, 0.55)');
        lg.addColorStop(1, 'rgba(254, 240, 138, 0)');
        ctx.fillStyle = lg;
        ctx.beginPath(); ctx.moveTo(56, 42); ctx.lineTo(106, 110); ctx.lineTo(44, 110); ctx.closePath(); ctx.fill();
        // Lamp arm
        ctx.strokeStyle = '#334155'; ctx.lineWidth = 6.5;
        ctx.beginPath(); ctx.moveTo(36, 108); ctx.lineTo(24, 66); ctx.lineTo(54, 28); ctx.stroke();
        ctx.strokeStyle = '#94A3B8'; ctx.lineWidth = 2.2;
        ctx.beginPath(); ctx.moveTo(36, 108); ctx.lineTo(24, 66); ctx.lineTo(54, 28); ctx.stroke();
        // Base
        ctx.fillStyle = '#1E5CC7'; ctx.strokeStyle = '#12357A'; ctx.lineWidth = 2.8;
        ctx.beginPath(); ctx.ellipse(38, 110, 22, 8, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Lamp shade
        ctx.beginPath();
        ctx.moveTo(46, 22); ctx.lineTo(66, 14); ctx.lineTo(86, 44); ctx.lineTo(50, 50); ctx.closePath();
        ctx.fillStyle = '#F59E0B'; ctx.strokeStyle = '#92400E'; ctx.lineWidth = 2.8;
        ctx.fill(); ctx.stroke();
        // Bulb
        ctx.fillStyle = '#FEF08A';
        ctx.beginPath(); ctx.arc(68, 45, 7, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'deskStickyNote',
      name: '摸鱼便利贴',
      category: 'desk',
      anchor: 'desk',
      offsetX: 110,
      offsetY: 4,
      scale: 0.78,
      rotation: 0,
      w: 100,
      h: 100,
      draw(ctx) {
        ctx.save();
        ctx.translate(50, 52);
        ctx.rotate(-0.07);
        // Shadow
        ctx.fillStyle = 'rgba(40, 32, 16, 0.16)';
        drawRoundedRectPath(ctx, -34, -30, 72, 70, 6); ctx.fill();
        // Yellow paper pad
        const pg = ctx.createLinearGradient(-36, -34, 36, 36);
        pg.addColorStop(0, '#FEF08A'); pg.addColorStop(1, '#FDE047');
        ctx.fillStyle = pg; ctx.strokeStyle = '#A16207'; ctx.lineWidth = 2.8;
        drawRoundedRectPath(ctx, -36, -34, 72, 70, 6); ctx.fill(); ctx.stroke();
        // Red pushpin
        ctx.fillStyle = '#EF4444'; ctx.strokeStyle = '#991B1B'; ctx.lineWidth = 2.2;
        ctx.beginPath(); ctx.arc(0, -28, 7.5, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.fillStyle = 'rgba(255,255,255,0.65)';
        ctx.beginPath(); ctx.arc(-2.5, -30, 2.2, 0, Math.PI * 2); ctx.fill();
        // Cute Chinese text
        ctx.fillStyle = '#713F12';
        ctx.font = '800 13.5px "PingFang SC", "Microsoft YaHei", system-ui, sans-serif';
        ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
        ctx.fillText('早点', 0, -4);
        ctx.fillText('下班!', 0, 15);
        ctx.restore();
      }
    },
    {
      id: 'deskCannedPeach',
      name: '鲜甜大橘子',
      category: 'desk',
      anchor: 'desk',
      offsetX: -108,
      offsetY: 16,
      scale: 0.76,
      rotation: 0,
      w: 94,
      h: 92,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = 'rgba(40, 28, 12, 0.16)';
        ctx.beginPath(); ctx.ellipse(47, 80, 29, 7, 0, 0, Math.PI * 2); ctx.fill();
        const og = ctx.createRadialGradient(38, 38, 4, 47, 50, 32);
        og.addColorStop(0, '#FDBA74'); og.addColorStop(0.55, '#F97316'); og.addColorStop(1, '#C2410C');
        ctx.fillStyle = og; ctx.strokeStyle = '#7C2D12'; ctx.lineWidth = 3;
        ctx.beginPath(); ctx.ellipse(47, 52, 30, 26, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Leaf
        ctx.fillStyle = '#4ADE80'; ctx.strokeStyle = '#166534'; ctx.lineWidth = 2.6;
        ctx.beginPath(); ctx.ellipse(58, 22, 13, 6.5, -0.42, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Stem
        ctx.strokeStyle = '#713F12'; ctx.lineWidth = 3.2;
        ctx.beginPath(); ctx.moveTo(47, 27); ctx.lineTo(44, 18); ctx.stroke();
        // Highlight
        ctx.fillStyle = 'rgba(255,255,255,0.45)';
        ctx.beginPath(); ctx.ellipse(35, 42, 7, 4.5, -0.4, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    countdownCard('payday'),
    countdownCard('bonus'),
    clockCard('offwork'),
    clockCard('holiday'),

    // --- 头顶 (headTop) +10 ---
    {
      id: 'headSafetyHelmet',
      name: '长鑫工程安全帽',
      category: 'headTop',
      cxmt: true,
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -6,
      scale: 0.94,
      rotation: 0,
      w: 146,
      h: 88,
      draw(ctx) {
        ctx.save();
        // Dome
        const hg = ctx.createLinearGradient(0, 14, 0, 68);
        hg.addColorStop(0, '#3B82F6'); hg.addColorStop(0.65, '#1E5CC7'); hg.addColorStop(1, '#164396');
        ctx.fillStyle = hg; ctx.strokeStyle = '#0F2A63'; ctx.lineWidth = 3.2;
        ctx.beginPath();
        ctx.arc(73, 62, 52, Math.PI, 0);
        ctx.closePath();
        ctx.fill(); ctx.stroke();
        // Top center ridge
        drawRoundedRectPath(ctx, 64, 10, 18, 34, 8);
        ctx.fillStyle = '#60A5FA'; ctx.fill(); ctx.stroke();
        // Brim
        ctx.beginPath();
        ctx.ellipse(73, 65, 62, 12, 0, 0, Math.PI * 2);
        ctx.fillStyle = '#1D4ED8'; ctx.fill(); ctx.stroke();
        // White reflective stripe + badge
        drawRoundedRectPath(ctx, 51, 36, 44, 18, 6);
        ctx.fillStyle = '#FFFFFF'; ctx.fill();
        ctx.fillStyle = '#1E5CC7';
        ctx.font = '900 10.5px "PingFang SC", system-ui, sans-serif';
        ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
        ctx.fillText('CXMT', 73, 45.5);
        ctx.restore();
      }
    },
    {
      id: 'headChefHat',
      name: '大厨高帽',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -16,
      scale: 0.92,
      rotation: -4,
      w: 128,
      h: 102,
      draw(ctx) {
        ctx.save();
        // Fluffy puffs
        ctx.fillStyle = '#FFFFFF'; ctx.strokeStyle = '#64748B'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.arc(40, 38, 22, Math.PI * 0.65, Math.PI * 1.9);
        ctx.arc(64, 28, 24, Math.PI * 1.05, Math.PI * 1.95);
        ctx.arc(88, 38, 22, Math.PI * 1.1, Math.PI * 0.35);
        ctx.lineTo(96, 78); ctx.lineTo(32, 78); ctx.closePath();
        ctx.fill(); ctx.stroke();
        // Band
        drawRoundedRectPath(ctx, 30, 68, 68, 20, 6);
        ctx.fillStyle = '#F1F5F9'; ctx.fill(); ctx.stroke();
        // Pleat lines
        ctx.strokeStyle = '#CBD5E1'; ctx.lineWidth = 2.2;
        for (const px of [48, 64, 80]) {
          ctx.beginPath(); ctx.moveTo(px, 44); ctx.lineTo(px, 65); ctx.stroke();
        }
        ctx.restore();
      }
    },
    {
      id: 'headStrawHat',
      name: '夏日草帽',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -7,
      scale: 0.95,
      rotation: 4,
      w: 160,
      h: 78,
      draw(ctx) {
        ctx.save();
        // Wide brim
        ctx.fillStyle = '#F3CF7A'; ctx.strokeStyle = '#9A6B22'; ctx.lineWidth = 3;
        ctx.beginPath(); ctx.ellipse(80, 56, 72, 16, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Crown
        ctx.beginPath();
        ctx.moveTo(38, 52);
        ctx.bezierCurveTo(38, 16, 122, 16, 122, 52);
        ctx.closePath();
        ctx.fillStyle = '#F7DC94'; ctx.fill(); ctx.stroke();
        // Red ribbon
        ctx.beginPath();
        ctx.moveTo(38, 43); ctx.quadraticCurveTo(80, 53, 122, 43);
        ctx.lineTo(122, 53); ctx.quadraticCurveTo(80, 63, 38, 53); ctx.closePath();
        ctx.fillStyle = '#E11D48'; ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'headSantaHat',
      name: '圣诞小红帽',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 4,
      offsetY: -12,
      scale: 0.94,
      rotation: 6,
      w: 146,
      h: 98,
      draw(ctx) {
        ctx.save();
        // Red drooping cone
        ctx.fillStyle = '#DC2626'; ctx.strokeStyle = '#7F1D1D'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(24, 68);
        ctx.bezierCurveTo(38, 14, 96, 8, 126, 46);
        ctx.bezierCurveTo(106, 40, 96, 52, 102, 68);
        ctx.closePath();
        ctx.fill(); ctx.stroke();
        // White fluffy trim
        drawRoundedRectPath(ctx, 18, 60, 90, 22, 11);
        ctx.fillStyle = '#FFFFFF'; ctx.strokeStyle = '#CBD5E1'; ctx.lineWidth = 2.8;
        ctx.fill(); ctx.stroke();
        // Pom-pom
        ctx.beginPath(); ctx.arc(128, 50, 12, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'headGraduationCap',
      name: '学士帽',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -12,
      scale: 0.94,
      rotation: -5,
      w: 152,
      h: 82,
      draw(ctx) {
        ctx.save();
        // Cap skull base
        ctx.fillStyle = '#1E293B'; ctx.strokeStyle = '#0F172A'; ctx.lineWidth = 2.8;
        ctx.beginPath(); ctx.moveTo(42, 42); ctx.lineTo(110, 42); ctx.lineTo(104, 66); ctx.quadraticCurveTo(76, 74, 48, 66); ctx.closePath();
        ctx.fill(); ctx.stroke();
        // Diamond board
        ctx.beginPath();
        ctx.moveTo(76, 12); ctx.lineTo(142, 34); ctx.lineTo(76, 54); ctx.lineTo(10, 34); ctx.closePath();
        ctx.fillStyle = '#334155'; ctx.fill(); ctx.stroke();
        // Golden tassel
        ctx.strokeStyle = '#F59E0B'; ctx.lineWidth = 3.2;
        ctx.beginPath(); ctx.moveTo(76, 33); ctx.lineTo(122, 42); ctx.lineTo(128, 66); ctx.stroke();
        ctx.fillStyle = '#FBBF24';
        ctx.beginPath(); ctx.arc(76, 33, 4.5, 0, Math.PI * 2); ctx.fill();
        ctx.beginPath(); ctx.ellipse(128, 69, 5, 8, 0, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'headTangerine',
      name: '顶颗小橘子',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -10,
      scale: 0.86,
      rotation: 0,
      w: 84,
      h: 78,
      draw(ctx) {
        ctx.save();
        const og = ctx.createRadialGradient(34, 34, 4, 42, 46, 26);
        og.addColorStop(0, '#FDBA74'); og.addColorStop(0.55, '#F97316'); og.addColorStop(1, '#C2410C');
        ctx.fillStyle = og; ctx.strokeStyle = '#7C2D12'; ctx.lineWidth = 3;
        ctx.beginPath(); ctx.ellipse(42, 46, 25, 21, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#4ADE80'; ctx.strokeStyle = '#166534'; ctx.lineWidth = 2.4;
        ctx.beginPath(); ctx.ellipse(52, 20, 12, 5.5, -0.45, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.fillStyle = 'rgba(255,255,255,0.45)';
        ctx.beginPath(); ctx.ellipse(32, 38, 6, 3.8, -0.4, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'headLittleDuck',
      name: '头顶小黄鸭',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 2,
      offsetY: -14,
      scale: 0.88,
      rotation: 0,
      w: 98,
      h: 86,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#FDE047'; ctx.strokeStyle = '#A16207'; ctx.lineWidth = 2.8;
        // Body
        ctx.beginPath(); ctx.ellipse(50, 58, 28, 18, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Head
        ctx.beginPath(); ctx.arc(38, 34, 17, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Wing
        ctx.fillStyle = '#FACC15';
        ctx.beginPath(); ctx.ellipse(54, 58, 12, 7.5, -0.2, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Orange beak
        ctx.fillStyle = '#F97316'; ctx.strokeStyle = '#9A3412'; ctx.lineWidth = 2.2;
        ctx.beginPath(); ctx.ellipse(20, 38, 9, 5, -0.1, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Eye
        ctx.fillStyle = '#1C1917';
        ctx.beginPath(); ctx.arc(33, 31, 2.8, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'headCloud',
      name: '发呆小云朵',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -22,
      scale: 0.90,
      rotation: 0,
      w: 122,
      h: 72,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#FFFFFF'; ctx.strokeStyle = '#93C5FD'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.arc(36, 44, 18, Math.PI * 0.5, Math.PI * 1.65);
        ctx.arc(60, 30, 22, Math.PI * 1.05, Math.PI * 1.95);
        ctx.arc(86, 42, 18, Math.PI * 1.35, Math.PI * 0.5);
        ctx.closePath();
        ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'headWitchHat',
      name: '魔法小尖帽',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -16,
      scale: 0.94,
      rotation: -6,
      w: 148,
      h: 108,
      draw(ctx) {
        ctx.save();
        // Brim
        ctx.fillStyle = '#4C1D95'; ctx.strokeStyle = '#2E1065'; ctx.lineWidth = 3;
        ctx.beginPath(); ctx.ellipse(74, 86, 64, 14, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        // Pointed cone
        ctx.beginPath();
        ctx.moveTo(34, 82);
        ctx.quadraticCurveTo(56, 34, 88, 12);
        ctx.quadraticCurveTo(92, 46, 114, 82);
        ctx.closePath();
        ctx.fillStyle = '#5B21B6'; ctx.fill(); ctx.stroke();
        // Gold band + buckle
        ctx.strokeStyle = '#F59E0B'; ctx.lineWidth = 8;
        ctx.beginPath(); ctx.moveTo(38, 76); ctx.quadraticCurveTo(74, 84, 110, 76); ctx.stroke();
        drawRoundedRectPath(ctx, 64, 68, 20, 16, 4);
        ctx.fillStyle = '#FDE047'; ctx.strokeStyle = '#92400E'; ctx.lineWidth = 2.4;
        ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'headFrogHat',
      name: '青蛙眼发箍',
      category: 'headTop',
      anchor: 'headTop',
      offsetX: 0,
      offsetY: -4,
      scale: 0.94,
      rotation: 0,
      w: 144,
      h: 74,
      draw(ctx) {
        ctx.save();
        // Green headband arch
        ctx.strokeStyle = '#22C55E'; ctx.lineWidth = 10;
        ctx.beginPath(); ctx.arc(72, 74, 52, Math.PI * 1.15, Math.PI * 1.85); ctx.stroke();
        ctx.strokeStyle = '#15803D'; ctx.lineWidth = 2.8;
        ctx.beginPath(); ctx.arc(72, 74, 57, Math.PI * 1.15, Math.PI * 1.85); ctx.stroke();
        // Two big frog eyes
        for (const fx of [42, 102]) {
          ctx.fillStyle = '#4ADE80'; ctx.strokeStyle = '#15803D'; ctx.lineWidth = 3;
          ctx.beginPath(); ctx.arc(fx, 28, 19, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
          ctx.fillStyle = '#FFFFFF';
          ctx.beginPath(); ctx.arc(fx, 28, 12.5, 0, Math.PI * 2); ctx.fill();
          ctx.fillStyle = '#111827';
          ctx.beginPath(); ctx.arc(fx, 28, 6.2, 0, Math.PI * 2); ctx.fill();
          ctx.fillStyle = '#FFFFFF';
          ctx.beginPath(); ctx.arc(fx - 2.5, 25.5, 2.2, 0, Math.PI * 2); ctx.fill();
        }
        ctx.restore();
      }
    },

    // --- 脸部 (face) +10 ---
    {
      id: 'faceGoggles',
      name: 'FAB 护目镜',
      category: 'face',
      cxmt: true,
      anchor: 'face',
      offsetX: 0,
      offsetY: -6,
      scale: 0.96,
      rotation: 0,
      w: 138,
      h: 58,
      draw(ctx) {
        ctx.save();
        // White cleanroom shield frame
        drawRoundedRectPath(ctx, 10, 10, 118, 38, 16);
        ctx.fillStyle = 'rgba(224, 242, 254, 0.52)';
        ctx.strokeStyle = '#F8FAFC';
        ctx.lineWidth = 6;
        ctx.fill(); ctx.stroke();
        ctx.strokeStyle = '#1E5CC7';
        ctx.lineWidth = 2.6;
        ctx.stroke();
        // Nose arch cutout shadow
        ctx.fillStyle = '#1E5CC7';
        ctx.beginPath(); ctx.arc(69, 46, 10, Math.PI, 0); ctx.fill();
        // Crisp diagonal lens reflections
        ctx.strokeStyle = 'rgba(255,255,255,0.78)'; ctx.lineWidth = 3.5;
        ctx.beginPath(); ctx.moveTo(26, 38); ctx.lineTo(42, 16); ctx.stroke();
        ctx.beginPath(); ctx.moveTo(86, 38); ctx.lineTo(102, 16); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'faceHeartGlasses',
      name: '爱心墨镜',
      category: 'face',
      anchor: 'face',
      offsetX: 0,
      offsetY: -5,
      scale: 0.96,
      rotation: 0,
      w: 136,
      h: 58,
      draw(ctx) {
        ctx.save();
        const drawHeart = (cx, cy) => {
          ctx.beginPath();
          ctx.moveTo(cx, cy + 18);
          ctx.bezierCurveTo(cx - 26, cy + 4, cx - 26, cy - 18, cx - 10, cy - 18);
          ctx.bezierCurveTo(cx - 2, cy - 18, cx, cy - 10, cx, cy - 8);
          ctx.bezierCurveTo(cx, cy - 10, cx + 2, cy - 18, cx + 10, cy - 18);
          ctx.bezierCurveTo(cx + 26, cy - 18, cx + 26, cy + 4, cx, cy + 18);
          ctx.closePath();
          ctx.fillStyle = 'rgba(244, 63, 94, 0.82)';
          ctx.strokeStyle = '#FFF1F2';
          ctx.lineWidth = 3.2;
          ctx.fill(); ctx.stroke();
        };
        ctx.strokeStyle = '#FB7185'; ctx.lineWidth = 3.5;
        ctx.beginPath(); ctx.moveTo(56, 22); ctx.lineTo(80, 22); ctx.stroke();
        drawHeart(36, 28);
        drawHeart(100, 28);
        ctx.restore();
      }
    },
    {
      id: 'facePixelShades',
      name: '像素墨镜',
      category: 'face',
      anchor: 'face',
      offsetX: 0,
      offsetY: -6,
      scale: 0.98,
      rotation: 0,
      w: 138,
      h: 44,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#0F172A';
        ctx.fillRect(10, 10, 118, 8);
        ctx.fillRect(18, 18, 42, 16);
        ctx.fillRect(78, 18, 42, 16);
        ctx.fillRect(26, 34, 26, 6);
        ctx.fillRect(86, 34, 26, 6);
        // Classic 8-bit white specular pixels
        ctx.fillStyle = '#FFFFFF';
        for (const bx of [24, 84]) {
          ctx.fillRect(bx, 18, 7, 6);
          ctx.fillRect(bx + 7, 24, 7, 6);
        }
        ctx.restore();
      }
    },
    {
      id: 'faceMonocle',
      name: '绅士单片镜',
      category: 'face',
      anchor: 'face',
      offsetX: 20,
      offsetY: 2,
      scale: 0.92,
      rotation: 0,
      w: 76,
      h: 92,
      draw(ctx) {
        ctx.save();
        // Dangling gold chain
        ctx.strokeStyle = '#D97706'; ctx.lineWidth = 2.4; ctx.setLineDash([4, 3]);
        ctx.beginPath(); ctx.moveTo(52, 34); ctx.quadraticCurveTo(64, 62, 54, 86); ctx.stroke();
        ctx.setLineDash([]);
        // Glass lens + gold rim
        ctx.fillStyle = 'rgba(224, 242, 254, 0.35)';
        ctx.strokeStyle = '#F59E0B'; ctx.lineWidth = 4;
        ctx.beginPath(); ctx.arc(34, 30, 20, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.strokeStyle = 'rgba(255,255,255,0.8)'; ctx.lineWidth = 2.6;
        ctx.beginPath(); ctx.arc(34, 30, 14, -2.5, -1.7); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'faceCleanMask',
      name: '无尘室口罩',
      category: 'face',
      cxmt: true,
      anchor: 'face',
      offsetX: 0,
      offsetY: 11,
      scale: 0.94,
      rotation: 0,
      w: 112,
      h: 58,
      draw(ctx) {
        ctx.save();
        // Ear loops
        ctx.strokeStyle = '#E2E8F0'; ctx.lineWidth = 2.6;
        ctx.beginPath(); ctx.moveTo(22, 18); ctx.quadraticCurveTo(4, 24, 20, 40); ctx.stroke();
        ctx.beginPath(); ctx.moveTo(90, 18); ctx.quadraticCurveTo(108, 24, 92, 40); ctx.stroke();
        // Sky blue medical/cleanroom mask body
        ctx.fillStyle = '#BAE6FD'; ctx.strokeStyle = '#0284C7'; ctx.lineWidth = 2.8;
        ctx.beginPath();
        ctx.moveTo(20, 14); ctx.quadraticCurveTo(56, 8, 92, 14);
        ctx.lineTo(88, 44); ctx.quadraticCurveTo(56, 54, 24, 44); ctx.closePath();
        ctx.fill(); ctx.stroke();
        // Pleats
        ctx.strokeStyle = '#38BDF8'; ctx.lineWidth = 2;
        for (const py of [23, 32, 40]) {
          ctx.beginPath(); ctx.moveTo(26, py); ctx.quadraticCurveTo(56, py + 4, 86, py); ctx.stroke();
        }
        ctx.restore();
      }
    },
    {
      id: 'faceStarSticker',
      name: '眼角小星星',
      category: 'face',
      anchor: 'face',
      offsetX: 0,
      offsetY: 4,
      scale: 0.95,
      rotation: 0,
      w: 128,
      h: 48,
      draw(ctx) {
        ctx.save();
        const star = (cx, cy, r, fill, stroke) => {
          ctx.beginPath();
          for (let i = 0; i < 10; i++) {
            const a = (i / 10) * Math.PI * 2 - Math.PI / 2;
            const rad = i % 2 === 0 ? r : r * 0.45;
            if (i === 0) ctx.moveTo(cx + Math.cos(a) * rad, cy + Math.sin(a) * rad);
            else ctx.lineTo(cx + Math.cos(a) * rad, cy + Math.sin(a) * rad);
          }
          ctx.closePath();
          ctx.fillStyle = fill; ctx.strokeStyle = stroke; ctx.lineWidth = 2.2;
          ctx.fill(); ctx.stroke();
        };
        star(22, 24, 12, '#FDE047', '#CA8A04');
        star(106, 24, 12, '#FDE047', '#CA8A04');
        star(37, 34, 6, '#F9A8D4', '#BE185D');
        star(91, 34, 6, '#F9A8D4', '#BE185D');
        ctx.restore();
      }
    },
    {
      id: 'faceMustache',
      name: '卷翘小胡子',
      category: 'face',
      anchor: 'face',
      offsetX: 0,
      offsetY: 8,
      scale: 0.90,
      rotation: 0,
      w: 112,
      h: 42,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#3F2A1D'; ctx.strokeStyle = '#1E130C'; ctx.lineWidth = 2.4;
        for (const s of [-1, 1]) {
          ctx.beginPath();
          ctx.moveTo(56, 20);
          ctx.bezierCurveTo(56 + s * 14, 6, 56 + s * 36, 12, 56 + s * 46, 24);
          ctx.bezierCurveTo(56 + s * 38, 34, 56 + s * 16, 32, 56, 24);
          ctx.closePath();
          ctx.fill(); ctx.stroke();
        }
        ctx.restore();
      }
    },
    {
      id: 'faceSweatDrop',
      name: '加班小汗珠',
      category: 'face',
      anchor: 'face',
      offsetX: 30,
      offsetY: -18,
      scale: 0.88,
      rotation: 8,
      w: 56,
      h: 72,
      draw(ctx) {
        ctx.save();
        const sg = ctx.createLinearGradient(28, 8, 28, 64);
        sg.addColorStop(0, '#E0F2FE'); sg.addColorStop(0.55, '#38BDF8'); sg.addColorStop(1, '#0284C7');
        ctx.fillStyle = sg; ctx.strokeStyle = '#0369A1'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(28, 8);
        ctx.bezierCurveTo(46, 32, 48, 62, 28, 62);
        ctx.bezierCurveTo(8, 62, 10, 32, 28, 8);
        ctx.closePath();
        ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#FFFFFF';
        ctx.beginPath(); ctx.ellipse(22, 42, 3.5, 7, -0.2, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'faceCatWhiskerBlush',
      name: '元气桃心腮红',
      category: 'face',
      anchor: 'face',
      offsetX: 0,
      offsetY: 5,
      scale: 0.96,
      rotation: 0,
      w: 132,
      h: 44,
      draw(ctx) {
        ctx.save();
        for (const cx of [24, 108]) {
          const g = ctx.createRadialGradient(cx, 22, 2, cx, 22, 18);
          g.addColorStop(0, 'rgba(251, 113, 133, 0.78)');
          g.addColorStop(1, 'rgba(251, 113, 133, 0)');
          ctx.fillStyle = g;
          ctx.beginPath(); ctx.ellipse(cx, 22, 18, 12, 0, 0, Math.PI * 2); ctx.fill();
          ctx.fillStyle = '#FFF1F2';
          ctx.beginPath(); ctx.arc(cx - 3, 20, 3.2, 0, Math.PI * 2); ctx.arc(cx + 3, 20, 3.2, 0, Math.PI * 2);
          ctx.moveTo(cx - 6, 21); ctx.lineTo(cx, 28); ctx.lineTo(cx + 6, 21); ctx.fill();
        }
        ctx.restore();
      }
    },
    {
      id: 'faceSleepMask',
      name: '午休眼罩',
      category: 'face',
      anchor: 'face',
      offsetX: 0,
      offsetY: -22,
      scale: 0.94,
      rotation: 0,
      w: 136,
      h: 58,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#818CF8'; ctx.strokeStyle = '#3730A3'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(14, 24);
        ctx.bezierCurveTo(14, 8, 56, 8, 68, 18);
        ctx.bezierCurveTo(80, 8, 122, 8, 122, 24);
        ctx.bezierCurveTo(122, 48, 86, 52, 68, 38);
        ctx.bezierCurveTo(50, 52, 14, 48, 14, 24);
        ctx.closePath();
        ctx.fill(); ctx.stroke();
        // Cute sleeping closed-eye arcs on mask
        ctx.strokeStyle = '#EEF2FF'; ctx.lineWidth = 3;
        ctx.beginPath(); ctx.arc(42, 26, 9, 0.2, Math.PI - 0.2); ctx.stroke();
        ctx.beginPath(); ctx.arc(94, 26, 9, 0.2, Math.PI - 0.2); ctx.stroke();
        ctx.restore();
      }
    },

    // --- 颈部 (neck) +10 ---
    {
      id: 'neckGoldLock',
      name: '平安长命锁',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 4,
      scale: 0.42,
      rotation: 0,
      w: 500,
      h: 216,
      pendant: { mode: 'collarSplit', splitY: 84 / 216, slide: 6.4 },
      draw(ctx) {
        ctx.save();
        // Red braided neck cord
        ctx.strokeStyle = '#DC2626'; ctx.lineWidth = 18;
        ctx.beginPath(); ctx.moveTo(112, 26); ctx.quadraticCurveTo(250, 108, 388, 26); ctx.stroke();
        ctx.strokeStyle = '#7F1D1D'; ctx.lineWidth = 3.5;
        ctx.beginPath(); ctx.moveTo(112, 17); ctx.quadraticCurveTo(250, 99, 388, 17); ctx.stroke();
        ctx.beginPath(); ctx.moveTo(112, 35); ctx.quadraticCurveTo(250, 117, 388, 35); ctx.stroke();
        // Jump ring
        ctx.strokeStyle = '#F59E0B'; ctx.lineWidth = 6;
        ctx.beginPath(); ctx.arc(250, 86, 11, 0, Math.PI * 2); ctx.stroke();
        // Traditional Ruyi peace lock
        const lg = ctx.createLinearGradient(192, 92, 192, 194);
        lg.addColorStop(0, '#FFF3B0'); lg.addColorStop(0.5, '#F5B938'); lg.addColorStop(1, '#C98316');
        ctx.fillStyle = lg; ctx.strokeStyle = '#7C4A0B'; ctx.lineWidth = 5;
        ctx.beginPath();
        ctx.moveTo(202, 112); ctx.quadraticCurveTo(250, 92, 298, 112);
        ctx.bezierCurveTo(324, 128, 314, 184, 250, 192);
        ctx.bezierCurveTo(186, 184, 176, 128, 202, 112);
        ctx.closePath(); ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#7C2D12';
        ctx.font = '900 32px "PingFang SC", "Songti SC", serif';
        ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
        ctx.fillText('平安', 250, 148);
        ctx.restore();
      }
    },
    {
      id: 'neckPearlNecklace',
      name: '小珍珠项链',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 0,
      scale: 0.90,
      rotation: 0,
      w: 156,
      h: 64,
      draw(ctx) {
        ctx.save();
        for (let i = 0; i <= 10; i++) {
          const t = i / 10;
          const x = 18 + t * 120;
          const y = 16 + Math.sin(t * Math.PI) * 28;
          const g = ctx.createRadialGradient(x - 2, y - 2, 1, x, y, 7.5);
          g.addColorStop(0, '#FFFFFF'); g.addColorStop(0.65, '#FDF2F8'); g.addColorStop(1, '#CBD5E1');
          ctx.fillStyle = g; ctx.strokeStyle = '#94A3B8'; ctx.lineWidth = 1.8;
          ctx.beginPath(); ctx.arc(x, y, 7.2, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        }
        ctx.restore();
      }
    },
    {
      id: 'neckCxmtBadge',
      name: '长鑫蓝色工牌',
      category: 'neck',
      cxmt: true,
      anchor: 'neck',
      offsetX: 0,
      offsetY: 5,
      scale: 0.42,
      rotation: 0,
      w: 500,
      h: 216,
      pendant: { mode: 'collarSplit', splitY: 84 / 216, slide: 6.4 },
      draw(ctx) {
        ctx.save();
        ctx.strokeStyle = '#1E5CC7'; ctx.lineWidth = 18;
        ctx.beginPath(); ctx.moveTo(116, 22); ctx.quadraticCurveTo(250, 108, 384, 22); ctx.stroke();
        ctx.strokeStyle = '#12357A'; ctx.lineWidth = 3;
        ctx.beginPath(); ctx.moveTo(116, 13); ctx.quadraticCurveTo(250, 99, 384, 13); ctx.stroke();
        // Clip clasp
        drawRoundedRectPath(ctx, 238, 76, 24, 20, 5);
        ctx.fillStyle = '#CBD5E1'; ctx.strokeStyle = '#475569'; ctx.lineWidth = 3.5;
        ctx.fill(); ctx.stroke();
        // Vertical CXMT ID card
        drawRoundedRectPath(ctx, 204, 94, 92, 112, 12);
        ctx.fillStyle = '#FFFFFF'; ctx.strokeStyle = '#12357A'; ctx.lineWidth = 4.5;
        ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#1E5CC7';
        ctx.fillRect(206, 96, 88, 28);
        ctx.fillStyle = '#FFFFFF';
        ctx.font = '900 16px "PingFang SC", system-ui, sans-serif';
        ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
        ctx.fillText('CXMT', 250, 111);
        // Mini blue cat avatar circle
        ctx.fillStyle = '#DBEAFE';
        ctx.beginPath(); ctx.arc(250, 152, 20, 0, Math.PI * 2); ctx.fill();
        ctx.fillStyle = '#1E5CC7';
        ctx.fillRect(224, 182, 52, 8);
        ctx.restore();
      }
    },
    {
      id: 'neckCamera',
      name: '复古小相机',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 5,
      scale: 0.42,
      rotation: 0,
      w: 500,
      h: 216,
      pendant: { mode: 'collarSplit', splitY: 84 / 216, slide: 6.4 },
      draw(ctx) {
        ctx.save();
        ctx.strokeStyle = '#78350F'; ctx.lineWidth = 14;
        ctx.beginPath(); ctx.moveTo(120, 24); ctx.quadraticCurveTo(250, 108, 380, 24); ctx.stroke();
        // Retro camera body
        drawRoundedRectPath(ctx, 184, 102, 132, 86, 14);
        ctx.fillStyle = '#27272A'; ctx.strokeStyle = '#09090B'; ctx.lineWidth = 4.5;
        ctx.fill(); ctx.stroke();
        // Silver top cap
        drawRoundedRectPath(ctx, 184, 102, 132, 26, 12);
        ctx.fillStyle = '#E4E4E7'; ctx.fill(); ctx.stroke();
        // Lens
        ctx.fillStyle = '#3F3F46'; ctx.strokeStyle = '#D4D4D8'; ctx.lineWidth = 5;
        ctx.beginPath(); ctx.arc(250, 150, 28, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#0EA5E9';
        ctx.beginPath(); ctx.arc(250, 150, 16, 0, Math.PI * 2); ctx.fill();
        ctx.fillStyle = 'rgba(255,255,255,0.75)';
        ctx.beginPath(); ctx.arc(243, 143, 5, 0, Math.PI * 2); ctx.fill();
        // Shutter button
        ctx.fillStyle = '#EF4444';
        ctx.fillRect(282, 92, 18, 10);
        ctx.restore();
      }
    },
    {
      id: 'neckRibbonBell',
      name: '樱花丝带铃',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 3,
      scale: 0.42,
      rotation: 0,
      w: 500,
      h: 216,
      pendant: { mode: 'collarSplit', splitY: 84 / 216, slide: 6.4 },
      draw(ctx) {
        ctx.save();
        ctx.strokeStyle = '#F472B6'; ctx.lineWidth = 20;
        ctx.beginPath(); ctx.moveTo(112, 26); ctx.quadraticCurveTo(250, 108, 388, 26); ctx.stroke();
        ctx.strokeStyle = '#9D174D'; ctx.lineWidth = 3.5;
        ctx.beginPath(); ctx.moveTo(112, 16); ctx.quadraticCurveTo(250, 98, 388, 16); ctx.stroke();
        // Ribbon tails
        ctx.fillStyle = '#F9A8D4'; ctx.strokeStyle = '#9D174D'; ctx.lineWidth = 4;
        ctx.beginPath(); ctx.moveTo(250, 96); ctx.lineTo(208, 178); ctx.lineTo(234, 168); ctx.lineTo(250, 118); ctx.closePath(); ctx.fill(); ctx.stroke();
        ctx.beginPath(); ctx.moveTo(250, 96); ctx.lineTo(292, 178); ctx.lineTo(266, 168); ctx.lineTo(250, 118); ctx.closePath(); ctx.fill(); ctx.stroke();
        // Gold bell
        const bg = ctx.createRadialGradient(242, 118, 4, 250, 128, 30);
        bg.addColorStop(0, '#FEF08A'); bg.addColorStop(0.6, '#F59E0B'); bg.addColorStop(1, '#B45309');
        ctx.fillStyle = bg; ctx.strokeStyle = '#78350F'; ctx.lineWidth = 4.5;
        ctx.beginPath(); ctx.arc(250, 128, 28, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#78350F';
        ctx.beginPath(); ctx.arc(250, 138, 6, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'neckSailorCollar',
      name: '海军领结',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 6,
      scale: 0.92,
      rotation: 0,
      w: 156,
      h: 78,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#1E3A8A'; ctx.strokeStyle = '#0F172A'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(18, 14); ctx.lineTo(78, 42); ctx.lineTo(138, 14);
        ctx.lineTo(144, 44); ctx.lineTo(78, 66); ctx.lineTo(12, 44); ctx.closePath();
        ctx.fill(); ctx.stroke();
        // Double white stripes
        ctx.strokeStyle = '#FFFFFF'; ctx.lineWidth = 2.4;
        ctx.beginPath(); ctx.moveTo(20, 38); ctx.lineTo(78, 58); ctx.lineTo(136, 38); ctx.stroke();
        // Red sailor scarf knot
        ctx.fillStyle = '#EF4444'; ctx.strokeStyle = '#7F1D1D'; ctx.lineWidth = 2.4;
        ctx.beginPath(); ctx.moveTo(78, 42); ctx.lineTo(62, 72); ctx.lineTo(78, 62); ctx.lineTo(94, 72); ctx.closePath();
        ctx.fill(); ctx.stroke();
        ctx.beginPath(); ctx.arc(78, 44, 7.5, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'neckWoolScarf',
      name: '长鑫蓝围巾',
      category: 'neck',
      cxmt: true,
      anchor: 'neck',
      offsetX: 0,
      offsetY: 4,
      scale: 0.94,
      rotation: 0,
      w: 162,
      h: 88,
      draw(ctx) {
        ctx.save();
        // Hanging tail
        drawRoundedRectPath(ctx, 94, 34, 30, 48, 8);
        ctx.fillStyle = '#1D4ED8'; ctx.strokeStyle = '#0F2A63'; ctx.lineWidth = 3;
        ctx.fill(); ctx.stroke();
        // Main neck wrap
        ctx.beginPath();
        ctx.moveTo(16, 18); ctx.quadraticCurveTo(81, 36, 146, 18);
        ctx.lineTo(142, 44); ctx.quadraticCurveTo(81, 62, 20, 44); ctx.closePath();
        ctx.fillStyle = '#2563EB'; ctx.fill(); ctx.stroke();
        // Cozy cream knit stripe
        ctx.strokeStyle = '#DBEAFE'; ctx.lineWidth = 4;
        ctx.beginPath(); ctx.moveTo(22, 31); ctx.quadraticCurveTo(81, 48, 140, 31); ctx.stroke();
        ctx.fillRect(98, 64, 22, 5);
        ctx.restore();
      }
    },
    {
      id: 'neckFishPendant',
      name: '小鱼干吊坠',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 4,
      scale: 0.42,
      rotation: 0,
      w: 500,
      h: 216,
      pendant: { mode: 'collarSplit', splitY: 84 / 216, slide: 6.4 },
      draw(ctx) {
        ctx.save();
        ctx.strokeStyle = '#B45309'; ctx.lineWidth = 16;
        ctx.beginPath(); ctx.moveTo(114, 26); ctx.quadraticCurveTo(250, 108, 386, 26); ctx.stroke();
        // Jump ring
        ctx.strokeStyle = '#F59E0B'; ctx.lineWidth = 6;
        ctx.beginPath(); ctx.arc(250, 88, 10, 0, Math.PI * 2); ctx.stroke();
        // Crispy golden dried fish pendant
        ctx.fillStyle = '#FBBF24'; ctx.strokeStyle = '#78350F'; ctx.lineWidth = 5;
        ctx.beginPath(); ctx.ellipse(238, 144, 52, 28, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.beginPath(); ctx.moveTo(286, 144); ctx.lineTo(318, 118); ctx.lineTo(318, 170); ctx.closePath(); ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#451A03';
        ctx.beginPath(); ctx.arc(210, 140, 6, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'neckFlowerWreath',
      name: '小雏菊花环',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 2,
      scale: 0.92,
      rotation: 0,
      w: 162,
      h: 68,
      draw(ctx) {
        ctx.save();
        ctx.strokeStyle = '#22C55E'; ctx.lineWidth = 6;
        ctx.beginPath(); ctx.moveTo(18, 18); ctx.quadraticCurveTo(81, 64, 144, 18); ctx.stroke();
        const daisy = (cx, cy) => {
          ctx.fillStyle = '#FFFFFF'; ctx.strokeStyle = '#CBD5E1'; ctx.lineWidth = 1.4;
          for (let i = 0; i < 6; i++) {
            const a = (i / 6) * Math.PI * 2;
            ctx.beginPath(); ctx.arc(cx + Math.cos(a) * 6.5, cy + Math.sin(a) * 6.5, 4.5, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
          }
          ctx.fillStyle = '#FACC15';
          ctx.beginPath(); ctx.arc(cx, cy, 4.5, 0, Math.PI * 2); ctx.fill();
        };
        for (const [fx, fy] of [[28, 26], [54, 40], [81, 46], [108, 40], [134, 26]]) daisy(fx, fy);
        ctx.restore();
      }
    },
    {
      id: 'neckLuckyClover',
      name: '四叶草吊坠',
      category: 'neck',
      anchor: 'neck',
      offsetX: 0,
      offsetY: 4,
      scale: 0.42,
      rotation: 0,
      w: 500,
      h: 216,
      pendant: { mode: 'collarSplit', splitY: 84 / 216, slide: 6.4 },
      draw(ctx) {
        ctx.save();
        ctx.strokeStyle = '#16A34A'; ctx.lineWidth = 16;
        ctx.beginPath(); ctx.moveTo(116, 26); ctx.quadraticCurveTo(250, 108, 384, 26); ctx.stroke();
        ctx.strokeStyle = '#FACC15'; ctx.lineWidth = 6;
        ctx.beginPath(); ctx.arc(250, 88, 10, 0, Math.PI * 2); ctx.stroke();
        ctx.fillStyle = '#4ADE80'; ctx.strokeStyle = '#14532D'; ctx.lineWidth = 5;
        for (let i = 0; i < 4; i++) {
          const a = (i / 4) * Math.PI * 2 + Math.PI / 4;
          ctx.beginPath(); ctx.arc(250 + Math.cos(a) * 24, 146 + Math.sin(a) * 24, 22, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        }
        ctx.fillStyle = '#FEF08A';
        ctx.beginPath(); ctx.arc(250, 146, 8, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },

    // --- 尾尖 (tailTip) +10 ---
    {
      id: 'tailMoon',
      name: '弯弯小月亮',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 4,
      offsetY: -8,
      scale: 0.88,
      rotation: 12,
      w: 74,
      h: 74,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#FDE047'; ctx.strokeStyle = '#CA8A04'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.arc(38, 37, 24, 0.45, Math.PI * 1.65);
        ctx.bezierCurveTo(24, 28, 24, 52, 56, 48);
        ctx.closePath();
        ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'tailHeart',
      name: '粉红小爱心',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 4,
      offsetY: -6,
      scale: 0.88,
      rotation: 15,
      w: 74,
      h: 70,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#FB7185'; ctx.strokeStyle = '#9F1239'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(37, 58);
        ctx.bezierCurveTo(6, 38, 8, 12, 24, 12);
        ctx.bezierCurveTo(32, 12, 37, 20, 37, 22);
        ctx.bezierCurveTo(37, 20, 42, 12, 50, 12);
        ctx.bezierCurveTo(66, 12, 68, 38, 37, 58);
        ctx.closePath(); ctx.fill(); ctx.stroke();
        ctx.fillStyle = 'rgba(255,255,255,0.6)';
        ctx.beginPath(); ctx.arc(24, 24, 4.5, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'tailSakura',
      name: '樱花尾花',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 2,
      offsetY: -6,
      scale: 0.86,
      rotation: 0,
      w: 76,
      h: 76,
      draw(ctx) {
        ctx.save();
        for (let i = 0; i < 5; i++) {
          ctx.save();
          ctx.translate(38, 38);
          ctx.rotate((i / 5) * Math.PI * 2);
          ctx.fillStyle = '#FBCFE8'; ctx.strokeStyle = '#DB2777'; ctx.lineWidth = 2.4;
          ctx.beginPath(); ctx.ellipse(0, -16, 10, 14, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
          ctx.restore();
        }
        ctx.fillStyle = '#FDE047';
        ctx.beginPath(); ctx.arc(38, 38, 6.5, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'tailBell',
      name: '金色尾铃铛',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 2,
      offsetY: 4,
      scale: 0.86,
      rotation: 10,
      w: 68,
      h: 72,
      draw(ctx) {
        ctx.save();
        ctx.strokeStyle = '#DC2626'; ctx.lineWidth = 6;
        ctx.beginPath(); ctx.moveTo(22, 14); ctx.lineTo(46, 14); ctx.stroke();
        const bg = ctx.createRadialGradient(28, 32, 3, 34, 40, 22);
        bg.addColorStop(0, '#FEF08A'); bg.addColorStop(0.6, '#F59E0B'); bg.addColorStop(1, '#B45309');
        ctx.fillStyle = bg; ctx.strokeStyle = '#78350F'; ctx.lineWidth = 3;
        ctx.beginPath(); ctx.arc(34, 42, 20, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#78350F';
        ctx.beginPath(); ctx.arc(34, 48, 4.5, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'tailCloud',
      name: '尾尖软云',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 4,
      offsetY: -4,
      scale: 0.86,
      rotation: 0,
      w: 84,
      h: 58,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#FFFFFF'; ctx.strokeStyle = '#93C5FD'; ctx.lineWidth = 2.8;
        ctx.beginPath();
        ctx.arc(26, 36, 13, Math.PI * 0.5, Math.PI * 1.65);
        ctx.arc(42, 26, 16, Math.PI * 1.05, Math.PI * 1.95);
        ctx.arc(58, 35, 13, Math.PI * 1.35, Math.PI * 0.5);
        ctx.closePath(); ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'tailButterfly',
      name: '蓝蝶停尾',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 4,
      offsetY: -10,
      scale: 0.88,
      rotation: 12,
      w: 84,
      h: 72,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#60A5FA'; ctx.strokeStyle = '#1D4ED8'; ctx.lineWidth = 2.6;
        for (const s of [-1, 1]) {
          ctx.beginPath(); ctx.ellipse(42 + s * 18, 28, 16, 13, s * 0.35, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
          ctx.fillStyle = '#93C5FD';
          ctx.beginPath(); ctx.ellipse(42 + s * 14, 47, 11, 10, -s * 0.3, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
          ctx.fillStyle = '#60A5FA';
        }
        ctx.fillStyle = '#1E293B';
        ctx.beginPath(); ctx.ellipse(42, 38, 3.8, 15, 0, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'tailCxmtDie',
      name: '长鑫微芯片',
      category: 'tailTip',
      cxmt: true,
      anchor: 'tailTip',
      offsetX: 4,
      offsetY: -4,
      scale: 0.86,
      rotation: 14,
      w: 76,
      h: 76,
      draw(ctx) {
        ctx.save();
        // Gold pins
        ctx.strokeStyle = '#F59E0B'; ctx.lineWidth = 3.2;
        for (const p of [24, 38, 52]) {
          ctx.beginPath(); ctx.moveTo(p, 10); ctx.lineTo(p, 66); ctx.stroke();
          ctx.beginPath(); ctx.moveTo(10, p); ctx.lineTo(66, p); ctx.stroke();
        }
        drawRoundedRectPath(ctx, 18, 18, 40, 40, 6);
        ctx.fillStyle = '#1E293B'; ctx.strokeStyle = '#38BDF8'; ctx.lineWidth = 3;
        ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#38BDF8';
        ctx.font = '900 10px "PingFang SC", system-ui, sans-serif';
        ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
        ctx.fillText('DRAM', 38, 38.5);
        ctx.restore();
      }
    },
    {
      id: 'tailLightning',
      name: '元气小闪电',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 4,
      offsetY: -8,
      scale: 0.88,
      rotation: 16,
      w: 68,
      h: 82,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#FACC15'; ctx.strokeStyle = '#A16207'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(42, 8); ctx.lineTo(14, 44); ctx.lineTo(34, 44);
        ctx.lineTo(24, 74); ctx.lineTo(54, 36); ctx.lineTo(35, 36);
        ctx.closePath(); ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    },
    {
      id: 'tailClover',
      name: '幸运四叶草',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 3,
      offsetY: -6,
      scale: 0.86,
      rotation: 8,
      w: 76,
      h: 76,
      draw(ctx) {
        ctx.save();
        ctx.fillStyle = '#4ADE80'; ctx.strokeStyle = '#15803D'; ctx.lineWidth = 2.6;
        for (let i = 0; i < 4; i++) {
          const a = (i / 4) * Math.PI * 2 + Math.PI / 4;
          ctx.beginPath(); ctx.arc(38 + Math.cos(a) * 14, 36 + Math.sin(a) * 14, 13, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        }
        ctx.fillStyle = '#FEF08A';
        ctx.beginPath(); ctx.arc(38, 36, 4.5, 0, Math.PI * 2); ctx.fill();
        ctx.restore();
      }
    },
    {
      id: 'tailFlame',
      name: '小火苗尾巴',
      category: 'tailTip',
      anchor: 'tailTip',
      offsetX: 4,
      offsetY: -12,
      scale: 0.88,
      rotation: 10,
      w: 72,
      h: 86,
      draw(ctx) {
        ctx.save();
        const fg = ctx.createLinearGradient(36, 10, 36, 76);
        fg.addColorStop(0, '#FEF08A'); fg.addColorStop(0.45, '#F97316'); fg.addColorStop(1, '#DC2626');
        ctx.fillStyle = fg; ctx.strokeStyle = '#9A3412'; ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(36, 10);
        ctx.bezierCurveTo(60, 34, 62, 74, 36, 74);
        ctx.bezierCurveTo(10, 74, 12, 38, 36, 10);
        ctx.closePath(); ctx.fill(); ctx.stroke();
        ctx.fillStyle = '#FEF08A';
        ctx.beginPath();
        ctx.moveTo(36, 36);
        ctx.bezierCurveTo(48, 50, 48, 66, 36, 66);
        ctx.bezierCurveTo(24, 66, 24, 50, 36, 36);
        ctx.closePath(); ctx.fill();
        ctx.restore();
      }
    }
  ];

  let cachedBuiltins = null, cardDay = -1, lastMinute;
  function clockMinute() { const d = new Date(); return d.getHours()*60 + d.getMinutes(); }
  function getBuiltins() {
    const today = chinaDay();
    const minute = clockMinute();
    if (!cachedBuiltins) {
      lastMinute = minute;
      cardDay = today;
      cachedBuiltins = BUILTIN_DEFS.map((def) => {
        const rendered = renderVectorSticker(def.w, def.h, def.draw);
        return {
          id: def.id,
          countdown: def.countdown,
          name: def.name,
          category: def.category,
          cxmt: Boolean(def.cxmt),
          anchor: def.anchor,
          offsetX: def.offsetX,
          offsetY: def.offsetY,
          scale: def.scale,
          rotation: def.rotation,
          pendant: def.pendant ? Object.assign({}, def.pendant) : undefined,
          png: rendered.png,
          dataUrl: rendered.dataUrl,
          width: rendered.width,
          height: rendered.height
        };
      });
    } else if (cardDay !== today || minute !== lastMinute) {
      const newDay = cardDay !== today;
      cardDay = today;
      lastMinute = minute;
      customClocks.clear();
      BUILTIN_DEFS.forEach((def,i) => {
        if (def.countdown && (newDay || def.countdown === 'offwork'))
          Object.assign(cachedBuiltins[i], renderVectorSticker(def.w, def.h, def.draw));
      });
    }
    return cachedBuiltins;
  }

  // Edge flood-fill background remover (strips solid white / solid border background without touching interior white)
  function removeEdgeBackground(imgData, tolerance) {
    const { data, width: w, height: h } = imgData;
    const tol = tolerance || 34;

    // Sample corner pixels; if corners are already transparent, skip removal
    const corners = [
      [0, 0], [w - 1, 0], [0, h - 1], [w - 1, h - 1]
    ];
    let opaqueCorners = 0;
    let sr = 0, sg = 0, sb = 0;
    for (const [cx, cy] of corners) {
      const i = (cy * w + cx) * 4;
      if (data[i + 3] > 200) {
        opaqueCorners++;
        sr += data[i]; sg += data[i + 1]; sb += data[i + 2];
      }
    }
    if (opaqueCorners < 2) return imgData;
    const bgR = sr / opaqueCorners, bgG = sg / opaqueCorners, bgB = sb / opaqueCorners;

    const visited = new Uint8Array(w * h);
    const queue = new Int32Array(w * h);
    let qh = 0, qt = 0;

    const matchBg = (idx) => {
      const a = data[idx + 3];
      if (a < 20) return true;
      const dr = data[idx] - bgR, dg = data[idx + 1] - bgG, db = data[idx + 2] - bgB;
      return Math.hypot(dr, dg, db) <= tol;
    };

    const seed = (x, y) => {
      const p = y * w + x;
      if (visited[p]) return;
      if (matchBg(p * 4)) {
        visited[p] = 1;
        queue[qt++] = p;
      }
    };

    for (let x = 0; x < w; x++) { seed(x, 0); seed(x, h - 1); }
    for (let y = 0; y < h; y++) { seed(0, y); seed(w - 1, y); }

    while (qh < qt) {
      const p = queue[qh++];
      const x = p % w, y = (p - x) / w;
      data[p * 4 + 3] = 0;
      if (x > 0) seed(x - 1, y);
      if (x + 1 < w) seed(x + 1, y);
      if (y > 0) seed(x, y - 1);
      if (y + 1 < h) seed(x, y + 1);
    }

    // Softly feather 1-pixel fringe adjacent to removed background
    for (let y = 1; y < h - 1; y++) {
      for (let x = 1; x < w - 1; x++) {
        const p = y * w + x;
        if (visited[p] || data[p * 4 + 3] < 20) continue;
        if (visited[p - 1] || visited[p + 1] || visited[p - w] || visited[p + w]) {
          const d = Math.hypot(data[p * 4] - bgR, data[p * 4 + 1] - bgG, data[p * 4 + 2] - bgB);
          if (d < tol * 1.45) {
            data[p * 4 + 3] = Math.round(data[p * 4 + 3] * Math.max(0.15, (d - tol * 0.7) / (tol * 0.75)));
          }
        }
      }
    }
    return imgData;
  }

  // Auto-trim transparent borders so dragging & rotating centers cleanly on the sticker artwork
  function trimTransparentCanvas(srcCanvas) {
    const w = srcCanvas.width, h = srcCanvas.height;
    const ctx = srcCanvas.getContext('2d', { willReadFrequently: true });
    const data = ctx.getImageData(0, 0, w, h).data;
    let minX = w, minY = h, maxX = -1, maxY = -1;
    for (let y = 0; y < h; y++) {
      for (let x = 0; x < w; x++) {
        if (data[(y * w + x) * 4 + 3] > 12) {
          if (x < minX) minX = x;
          if (y < minY) minY = y;
          if (x > maxX) maxX = x;
          if (y > maxY) maxY = y;
        }
      }
    }
    if (maxX < minX || maxY < minY) return srcCanvas;
    const pad = 4;
    const tx = Math.max(0, minX - pad);
    const ty = Math.max(0, minY - pad);
    const tw = Math.min(w - tx, maxX - minX + 1 + pad * 2);
    const th = Math.min(h - ty, maxY - minY + 1 + pad * 2);
    const out = document.createElement('canvas');
    out.width = tw;
    out.height = th;
    out.getContext('2d').drawImage(srcCanvas, tx, ty, tw, th, 0, 0, tw, th);
    return out;
  }

  // Convert an uploaded image File (PNG/JPG/WebP/SVG) into a valid, compact 2x .kurocat PNG sticker
  function processUploadedFile(file, options) {
    const opts = Object.assign({
      anchor: 'headTop',
      removeBg: false,
      tolerance: 36,
      maxDim: 220
    }, options || {});

    return new Promise((resolve, reject) => {
      if (!file || (!file.type.startsWith('image/') && !/\.(png|jpe?g|webp|gif|svg)$/i.test(file.name || ''))) {
        reject(new Error('请上传 PNG / WebP / JPG / SVG 图片'));
        return;
      }
      const reader = new FileReader();
      reader.onerror = () => reject(new Error('读取图片失败'));
      reader.onload = () => {
        const img = new Image();
        img.onerror = () => reject(new Error('无法解析这张图片'));
        img.onload = () => {
          const nw = img.naturalWidth || img.width || 128;
          const nh = img.naturalHeight || img.height || 128;
          const scale = Math.min(1, opts.maxDim / Math.max(nw, nh));
          const dw = Math.max(8, Math.round(nw * scale));
          const dh = Math.max(8, Math.round(nh * scale));

          const work = document.createElement('canvas');
          work.width = dw;
          work.height = dh;
          const ctx = work.getContext('2d', { willReadFrequently: true });
          ctx.drawImage(img, 0, 0, dw, dh);

          if (opts.removeBg) {
            const id = ctx.getImageData(0, 0, dw, dh);
            removeEdgeBackground(id, opts.tolerance);
            ctx.putImageData(id, 0, 0);
          }

          const trimmed = trimTransparentCanvas(work);
          const dataUrl = trimmed.toDataURL('image/png');
          const b64 = dataUrl.replace(/^data:image\/png;base64,/, '');

          // Pick a pleasant default scale so the uploaded sticker sits around ~56 canvas units wide
          const desiredUnits = opts.anchor === 'tailTip' ? 38 : (opts.anchor === 'face' ? 58 : 64);
          const initialScale = Math.round(Math.min(2.0, Math.max(0.25, desiredUnits / Math.max(1, Math.max(trimmed.width, trimmed.height) * 0.5))) * 100) / 100;
          const defaultOffsetX = opts.anchor === 'desk' ? 104 : 0;
          const defaultOffsetY = opts.anchor === 'headTop' ? -10 : (opts.anchor === 'face' ? -4 : (opts.anchor === 'desk' ? -12 : 0));
          const cleanName = (file.name || '自定义配饰').replace(/\.[^.]+$/, '').slice(0, 18);

          resolve({
            _label: cleanName || '自定义配饰',
            png: b64,
            anchor: opts.anchor,
            offsetX: defaultOffsetX,
            offsetY: defaultOffsetY,
            scale: initialScale,
            rotation: 0
          });
        };
        img.src = String(reader.result);
      };
      reader.readAsDataURL(file);
    });
  }

  // --- Custom Name-Tag Collar / Badge Generator (1.4.0+ compatible PNG decoration) ---
  const NAMETAG_STYLES = [
    { id: 'collar', label: '名牌项圈' },
    { id: 'badge', label: '挂绳工牌' },
    { id: 'bow', label: '蝴蝶结名牌' },
    { id: 'tag', label: '独立标签' }
  ];

  const NAMETAG_TAG_SHAPES = [
    { id: 'pill', label: '圆角牌' },
    { id: 'fish', label: '小鱼干' },
    { id: 'catHead', label: '猫头牌' },
    { id: 'cloud', label: '云朵牌' },
    { id: 'lock', label: '平安锁' },
    { id: 'bone', label: '骨头牌' },
    { id: 'heart', label: '爱心牌' },
    { id: 'chip', label: '芯片牌' }
  ];

  const NAMETAG_THEMES = [
    { id: 'redGold', label: '经典红金', strap: '#D9433A', strapStroke: '#7F201B', plate: '#FFF1B8', plateMid: '#F5C443', plateStroke: '#8A560E', text: '#5A2D0C', badgeHeader: '#D9433A', accent: '#FFE88A' },
    { id: 'cxmtBlue', label: '长鑫蓝', strap: '#1E5CC7', strapStroke: '#12357A', plate: '#F7FAFF', plateMid: '#E3EEFF', plateStroke: '#1D4FA8', text: '#14336E', badgeHeader: '#1E5CC7', accent: '#60A5FA' },
    { id: 'milkTea', label: '奶咖棕金', strap: '#A97149', strapStroke: '#5F3B20', plate: '#FFF6E3', plateMid: '#EBC88B', plateStroke: '#7B4E24', text: '#4C2B10', badgeHeader: '#A97149', accent: '#F6D9A4' },
    { id: 'sakura', label: '樱花粉', strap: '#EC769E', strapStroke: '#9B3359', plate: '#FFF5F8', plateMid: '#FFD6E5', plateStroke: '#B54770', text: '#7A2044', badgeHeader: '#EC769E', accent: '#FFB4CE' },
    { id: 'matcha', label: '抹茶绿', strap: '#4F9A68', strapStroke: '#285C3A', plate: '#F3FBF4', plateMid: '#D4EED9', plateStroke: '#346E48', text: '#1D472B', badgeHeader: '#4F9A68', accent: '#9AD8AE' },
    { id: 'obsidian', label: '酷黑银', strap: '#2A2D34', strapStroke: '#111317', plate: '#F6F8FB', plateMid: '#DCE2EC', plateStroke: '#39414E', text: '#1C222B', badgeHeader: '#2A2D34', accent: '#B8C4D4' }
  ];

  function drawRoundedRectPath(ctx, x, y, w, h, r) {
    const cap = (v) => Math.max(0, Math.min(v || 0, w / 2, h / 2));
    const arr = Array.isArray(r) ? r : [r, r, r, r];
    const rTL = cap(arr[0]);
    const rTR = cap(arr[1] !== undefined ? arr[1] : arr[0]);
    const rBR = cap(arr[2] !== undefined ? arr[2] : arr[0]);
    const rBL = cap(arr[3] !== undefined ? arr[3] : arr[0]);
    ctx.beginPath();
    ctx.moveTo(x + rTL, y);
    ctx.lineTo(x + w - rTR, y);
    ctx.quadraticCurveTo(x + w, y, x + w, y + rTR);
    ctx.lineTo(x + w, y + h - rBR);
    ctx.quadraticCurveTo(x + w, y + h, x + w - rBR, y + h);
    ctx.lineTo(x + rBL, y + h);
    ctx.quadraticCurveTo(x, y + h, x, y + h - rBL);
    ctx.lineTo(x, y + rTL);
    ctx.quadraticCurveTo(x, y, x + rTL, y);
    ctx.closePath();
  }

  function drawCenteredFittedText(ctx, text, cx, cy, maxWidth, baseSize, minSize, color, fontStack, fontWeight) {
    const stack = fontStack || '"PingFang SC", "Hiragino Sans GB", "Microsoft YaHei", "Noto Sans SC", system-ui, -apple-system, sans-serif';
    const weight = fontWeight || '800';
    let size = baseSize;
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    while (size > minSize) {
      ctx.font = `${weight} ${size}px ${stack}`;
      if (ctx.measureText(text).width <= maxWidth) break;
      size -= 2;
    }
    ctx.font = `${weight} ${size}px ${stack}`;
    ctx.fillStyle = color;
    ctx.fillText(text, cx, cy, maxWidth);
  }

  function drawTinyPaw(ctx, cx, cy, s, color) {
    ctx.save();
    ctx.fillStyle = color;
    ctx.beginPath();
    ctx.ellipse(cx, cy + 2.2 * s, 4.2 * s, 3.2 * s, 0, 0, Math.PI * 2);
    ctx.fill();
    const toes = [[-4.2, -2.0], [-1.5, -3.7], [1.5, -3.7], [4.2, -2.0]];
    for (const [tx, ty] of toes) {
      ctx.beginPath();
      ctx.ellipse(cx + tx * s, cy + ty * s, 1.55 * s, 2.0 * s, 0, 0, Math.PI * 2);
      ctx.fill();
    }
    ctx.restore();
  }

  // Exact Bezier silhouette neck half-width solver matching renderer.js traceSilhouette (at tTop=0.34, tBot=0.43)
  function computeCatNeckStrapPixels(shape, strapScale) {
    const sh = shape || {};
    const isSleek = sh.build === 'sleek';
    const cf = typeof sh.cheekFullness === 'number' ? sh.cheekFullness : 1.0;
    const nw = typeof sh.neckWidth === 'number' ? sh.neckWidth : 1.0;
    const bw = typeof sh.bodyWidth === 'number' ? sh.bodyWidth : 1.0;
    const hs = typeof sh.headScale === 'number' ? sh.headScale : 1.0;
    const mult = typeof strapScale === 'number' && isFinite(strapScale) ? Math.max(0.75, Math.min(1.30, strapScale)) : 1.0;

    const p0 = 42.5 * cf * hs;
    const p1 = (42.5 * cf - (isSleek ? 6.5 : 2.5)) * nw * hs;
    const p2 = (isSleek ? 41.0 : 51.5) * (1 + (nw - 1) * 0.32) * bw;
    const p3 = (isSleek ? 44.5 : 49.0) * bw;
    const bezierX = (t) => {
      const u = 1 - t;
      return u * u * u * p0 + 3 * u * u * t * p1 + 3 * u * t * t * p2 + t * t * t * p3;
    };
    // At scale=0.48, 1 image px = 0.24 canvas units; land flush right on the black neck outline
    const pxPerUnit = 1 / 0.24;
    const halfTop = Math.max(132, Math.min(236, Math.round((bezierX(0.34) - 0.6) * pxPerUnit * mult)));
    const halfBot = Math.max(136, Math.min(238, Math.round((bezierX(0.43) - 0.8) * pxPerUnit * mult)));
    return { halfTop, halfBot };
  }

  function renderNameTagDecoration(config) {
    const rawText = String((config && config.text) || '').trim().slice(0, 10);
    const label = rawText || '二狗';
    const rawSub = config && typeof config.subtitle === 'string' ? config.subtitle.trim().slice(0, 12) : '';
    const style = NAMETAG_STYLES.some((s) => s.id === (config && config.style)) ? config.style : 'collar';
    const tagShape = NAMETAG_TAG_SHAPES.some((s) => s.id === (config && config.tagShape)) ? config.tagShape : 'pill';
    const theme = NAMETAG_THEMES.find((t) => t.id === (config && config.theme)) || NAMETAG_THEMES[0];
    const strapScale = config && typeof config.strapScale === 'number' ? config.strapScale : 1.0;
    const badgeSub = rawSub;

    const isTagOnly = style === 'tag';
    // 500x216 at scale 0.48: upper band y in [0..84] = collar/lanyard, lower band y in [84..216] = swinging pendant!
    const w = isTagOnly ? 260 : 500;
    const h = isTagOnly ? 148 : 216;
    const { halfTop, halfBot } = computeCatNeckStrapPixels(config && config.shape, strapScale);

    const rendered = renderVectorSticker(w, h, (ctx) => {
      const cx = w / 2;

      if (style === 'collar' || style === 'bow') {
        // Full-width curved collar strap strictly in y <= 84 so 2-part hinge at y=84 has zero seam!
        ctx.save();
        ctx.beginPath();
        ctx.moveTo(cx - halfTop, 20);
        ctx.quadraticCurveTo(cx, 82, cx + halfTop, 20);
        ctx.quadraticCurveTo(cx + halfBot + 4, 34, cx + halfBot - 4, 48);
        ctx.quadraticCurveTo(cx, 112, cx - halfBot + 4, 48);
        ctx.quadraticCurveTo(cx - halfBot - 4, 34, cx - halfTop, 20);
        ctx.closePath();
        ctx.fillStyle = theme.strap;
        ctx.fill();
        ctx.strokeStyle = theme.strapStroke;
        ctx.lineWidth = 6;
        ctx.stroke();

        // Subtle stitch highlight along strap
        ctx.beginPath();
        ctx.moveTo(cx - halfTop + 18, 35);
        ctx.quadraticCurveTo(cx, 95, cx + halfTop - 18, 35);
        ctx.strokeStyle = 'rgba(255,255,255,0.28)';
        ctx.lineWidth = 3;
        ctx.setLineDash([10, 10]);
        ctx.stroke();
        ctx.setLineDash([]);

        if (style === 'bow') {
          // Cute bow wings sitting on the collar center (strictly in y <= 83!)
          const by = 68;
          ctx.fillStyle = theme.strap;
          ctx.strokeStyle = theme.strapStroke;
          ctx.lineWidth = 5.5;
          ctx.beginPath();
          ctx.moveTo(cx - 8, by);
          ctx.bezierCurveTo(cx - 40, by - 22, cx - 60, by - 12, cx - 52, by + 5);
          ctx.bezierCurveTo(cx - 46, by + 17, cx - 24, by + 13, cx - 8, by + 5);
          ctx.closePath();
          ctx.fill();
          ctx.stroke();
          ctx.beginPath();
          ctx.moveTo(cx + 8, by);
          ctx.bezierCurveTo(cx + 40, by - 22, cx + 60, by - 12, cx + 52, by + 5);
          ctx.bezierCurveTo(cx + 46, by + 17, cx + 24, by + 13, cx + 8, by + 5);
          ctx.closePath();
          ctx.fill();
          ctx.stroke();
          drawRoundedRectPath(ctx, cx - 13, by - 9, 26, 20, 8);
          ctx.fillStyle = theme.accent;
          ctx.fill();
          ctx.stroke();
        }

        // Clasp jump-ring + hanging pill nameplate (strictly in y >= 84, swings under gravity!)
        ctx.beginPath();
        ctx.arc(cx, 93, 8.5, 0, Math.PI * 2);
        ctx.fillStyle = '#FFEFA6';
        ctx.fill();
        ctx.strokeStyle = theme.plateStroke;
        ctx.lineWidth = 5;
        ctx.stroke();

        // Keep exact nameplate size user liked (~50 canvas units wide)
        const pw = 210;
        const ph = 82;
        const px = cx - pw / 2;
        const py = 99;
        drawRoundedRectPath(ctx, px, py + 5, pw, ph, 25);
        ctx.fillStyle = 'rgba(0, 0, 0, 0.16)';
        ctx.fill();
        const grad = ctx.createLinearGradient(px, py, px, py + ph);
        grad.addColorStop(0, theme.plate);
        grad.addColorStop(1, theme.plateMid);
        drawRoundedRectPath(ctx, px, py, pw, ph, 25);
        ctx.fillStyle = grad;
        ctx.fill();
        ctx.strokeStyle = theme.plateStroke;
        ctx.lineWidth = 6;
        ctx.stroke();
        drawRoundedRectPath(ctx, px + 9, py + 9, pw - 18, ph - 18, 17);
        ctx.strokeStyle = 'rgba(255,255,255,0.65)';
        ctx.lineWidth = 2.5;
        ctx.stroke();
        ctx.fillStyle = theme.plateStroke;
        ctx.beginPath();
        ctx.arc(px + 21, py + ph / 2, 3.5, 0, Math.PI * 2);
        ctx.arc(px + pw - 21, py + ph / 2, 3.5, 0, Math.PI * 2);
        ctx.fill();

        drawCenteredFittedText(ctx, label, cx, py + ph / 2 + 1, pw - 60, 39, 20, theme.text);
        ctx.restore();
      } else if (style === 'badge') {
        // Full-width office V-lanyard reaching neck edges (strictly in y <= 84) + swinging ID card (y >= 84)
        ctx.save();
        const lanOut = halfTop - 4;
        const lanIn = halfTop - 22;
        ctx.beginPath();
        ctx.moveTo(cx - lanOut, 26);
        ctx.quadraticCurveTo(cx - lanOut * 0.48, 64, cx - 12, 81);
        ctx.lineTo(cx + 12, 81);
        ctx.quadraticCurveTo(cx + lanOut * 0.48, 64, cx + lanOut, 26);
        ctx.quadraticCurveTo(cx + lanOut + 2, 16, cx + lanIn, 12);
        ctx.quadraticCurveTo(cx + lanIn * 0.45, 48, cx, 65);
        ctx.quadraticCurveTo(cx - lanIn * 0.45, 48, cx - lanIn, 12);
        ctx.quadraticCurveTo(cx - lanOut - 2, 16, cx - lanOut, 26);
        ctx.closePath();
        ctx.fillStyle = theme.strap;
        ctx.fill();
        ctx.strokeStyle = theme.strapStroke;
        ctx.lineWidth = 5.5;
        ctx.stroke();

        // Metal badge clip + ID card strictly in y >= 84
        drawRoundedRectPath(ctx, cx - 16, 85, 32, 18, 6);
        ctx.fillStyle = '#E6ECF5';
        ctx.fill();
        ctx.strokeStyle = '#4A5568';
        ctx.lineWidth = 4.5;
        ctx.stroke();

        const bw = 218;
        const bh = 100;
        const bx = cx - bw / 2;
        const by = 98;
        drawRoundedRectPath(ctx, bx, by + 5, bw, bh, 18);
        ctx.fillStyle = 'rgba(0, 0, 0, 0.16)';
        ctx.fill();

        drawRoundedRectPath(ctx, bx, by, bw, bh, 18);
        ctx.fillStyle = '#FFFFFF';
        ctx.fill();

        ctx.save();
        drawRoundedRectPath(ctx, bx, by, bw, bh, 18);
        ctx.clip();
        ctx.fillStyle = theme.badgeHeader;
        ctx.fillRect(bx, by, bw, 31);
        ctx.fillStyle = 'rgba(255,255,255,0.18)';
        ctx.fillRect(bx, by, bw, 11);
        ctx.restore();

        drawRoundedRectPath(ctx, bx, by, bw, bh, 18);
        ctx.strokeStyle = theme.strapStroke;
        ctx.lineWidth = 5.5;
        ctx.stroke();

        if (badgeSub) {
          drawCenteredFittedText(ctx, badgeSub, cx, by + 16.5, bw - 32, 17, 12, '#FFFFFF');
        } else {
          drawRoundedRectPath(ctx, cx - 19, by + 9, 38, 9, 4.5);
          ctx.fillStyle = '#FFFFFF';
          ctx.fill();
        }

        drawTinyPaw(ctx, bx + 31, by + 65, 2.2, theme.strap);
        drawCenteredFittedText(ctx, label, cx + 14, by + 66, bw - 72, 37, 19, theme.text);
        ctx.restore();
      } else {
        // Standalone tag pendant (no strap): 8 custom shapes inside 260x148, hinged at top jump-ring (130, 23)
        ctx.save();
        const drawJumpRing = (ry) => {
          ctx.beginPath();
          ctx.arc(cx, ry, 11.5, 0, Math.PI * 2);
          ctx.fillStyle = '#FFEFA6';
          ctx.fill();
          ctx.strokeStyle = theme.plateStroke;
          ctx.lineWidth = 5.2;
          ctx.stroke();
          ctx.beginPath();
          ctx.arc(cx, ry, 4.5, 0, Math.PI * 2);
          ctx.fillStyle = '#FFFFFF';
          ctx.fill();
        };

        const fillAndStrokeShape = (traceFn, yTop, yBot) => {
          ctx.save();
          ctx.translate(0, 5);
          traceFn();
          ctx.fillStyle = 'rgba(0, 0, 0, 0.15)';
          ctx.fill();
          ctx.restore();

          const grad = ctx.createLinearGradient(0, yTop, 0, yBot);
          grad.addColorStop(0, theme.plate);
          grad.addColorStop(1, theme.plateMid);
          traceFn();
          ctx.fillStyle = grad;
          ctx.fill();
          ctx.strokeStyle = theme.plateStroke;
          ctx.lineWidth = 6;
          ctx.lineJoin = 'round';
          ctx.lineCap = 'round';
          ctx.stroke();
        };

        if (tagShape === 'fish') {
          drawJumpRing(37);
          const traceFish = () => {
            ctx.beginPath();
            ctx.moveTo(20, 84);
            ctx.bezierCurveTo(28, 42, 134, 30, 186, 68);
            ctx.quadraticCurveTo(212, 46, 238, 44);
            ctx.quadraticCurveTo(226, 70, 218, 84);
            ctx.quadraticCurveTo(226, 98, 238, 124);
            ctx.quadraticCurveTo(212, 122, 186, 100);
            ctx.bezierCurveTo(134, 138, 28, 126, 20, 84);
            ctx.closePath();
          };
          fillAndStrokeShape(traceFish, 34, 132);
          // Cute fish eye & gill curve
          ctx.fillStyle = theme.plateStroke;
          ctx.beginPath();
          ctx.arc(44, 76, 4.5, 0, Math.PI * 2);
          ctx.fill();
          ctx.fillStyle = '#FFFFFF';
          ctx.beginPath();
          ctx.arc(42.6, 74.5, 1.5, 0, Math.PI * 2);
          ctx.fill();
          ctx.strokeStyle = theme.strap;
          ctx.globalAlpha = 0.5;
          ctx.lineWidth = 3;
          ctx.beginPath();
          ctx.arc(54, 84, 12, -0.7, 0.7);
          ctx.stroke();
          ctx.globalAlpha = 1;
          drawCenteredFittedText(ctx, label, 118, 85, 118, 38, 18, theme.text);
        } else if (tagShape === 'catHead') {
          drawJumpRing(22);
          const traceCatHead = () => {
            ctx.beginPath();
            ctx.moveTo(cx, 35);
            ctx.quadraticCurveTo(156, 35, 174, 24);
            ctx.quadraticCurveTo(192, 14, 202, 22);
            ctx.quadraticCurveTo(214, 36, 214, 58);
            ctx.bezierCurveTo(234, 72, 236, 108, 206, 124);
            ctx.bezierCurveTo(180, 138, 80, 138, 54, 124);
            ctx.bezierCurveTo(24, 108, 26, 72, 46, 58);
            ctx.quadraticCurveTo(46, 36, 58, 22);
            ctx.quadraticCurveTo(68, 14, 86, 24);
            ctx.quadraticCurveTo(104, 35, cx, 35);
            ctx.closePath();
          };
          fillAndStrokeShape(traceCatHead, 18, 136);
          // Cute inner ear triangles
          ctx.fillStyle = theme.accent;
          ctx.globalAlpha = 0.65;
          ctx.beginPath();
          ctx.moveTo(64, 32); ctx.lineTo(80, 42); ctx.lineTo(60, 52); ctx.closePath(); ctx.fill();
          ctx.beginPath();
          ctx.moveTo(196, 32); ctx.lineTo(180, 42); ctx.lineTo(200, 52); ctx.closePath(); ctx.fill();
          // Tiny cheek whiskers
          ctx.strokeStyle = theme.plateStroke;
          ctx.globalAlpha = 0.42;
          ctx.lineWidth = 2.6;
          for (const [x1, y1, x2, y2] of [[34, 84, 50, 86], [35, 96, 51, 95], [226, 84, 210, 86], [225, 96, 209, 95]]) {
            ctx.beginPath(); ctx.moveTo(x1, y1); ctx.lineTo(x2, y2); ctx.stroke();
          }
          ctx.globalAlpha = 1;
          drawCenteredFittedText(ctx, label, cx, 90, 148, 39, 19, theme.text);
        } else if (tagShape === 'cloud') {
          drawJumpRing(22);
          const traceCloud = () => {
            ctx.beginPath();
            ctx.moveTo(58, 126);
            ctx.bezierCurveTo(22, 126, 16, 88, 42, 74);
            ctx.bezierCurveTo(36, 46, 74, 32, 98, 44);
            ctx.bezierCurveTo(112, 24, 148, 24, 162, 44);
            ctx.bezierCurveTo(186, 32, 224, 46, 218, 74);
            ctx.bezierCurveTo(244, 88, 238, 126, 202, 126);
            ctx.closePath();
          };
          fillAndStrokeShape(traceCloud, 28, 130);
          // Soft cloud inner gleam
          ctx.strokeStyle = 'rgba(255,255,255,0.72)';
          ctx.lineWidth = 3;
          ctx.beginPath();
          ctx.arc(82, 58, 14, Math.PI * 1.05, Math.PI * 1.65);
          ctx.stroke();
          ctx.beginPath();
          ctx.arc(130, 48, 18, Math.PI * 1.15, Math.PI * 1.80);
          ctx.stroke();
          drawCenteredFittedText(ctx, label, cx, 88, 152, 39, 19, theme.text);
        } else if (tagShape === 'lock') {
          drawJumpRing(22);
          const traceLock = () => {
            ctx.beginPath();
            ctx.moveTo(cx, 32);
            ctx.bezierCurveTo(158, 32, 178, 44, 204, 38);
            ctx.bezierCurveTo(226, 34, 236, 52, 224, 70);
            ctx.bezierCurveTo(216, 82, 220, 96, 228, 108);
            ctx.bezierCurveTo(234, 120, 220, 134, 194, 128);
            ctx.bezierCurveTo(166, 122, 154, 136, cx, 136);
            ctx.bezierCurveTo(106, 136, 94, 122, 66, 128);
            ctx.bezierCurveTo(40, 134, 26, 120, 32, 108);
            ctx.bezierCurveTo(40, 96, 44, 82, 36, 70);
            ctx.bezierCurveTo(24, 52, 34, 34, 56, 38);
            ctx.bezierCurveTo(82, 44, 102, 32, cx, 32);
            ctx.closePath();
          };
          fillAndStrokeShape(traceLock, 32, 136);
          // Ornamental longevity lock inner frame & corner beads
          drawRoundedRectPath(ctx, 56, 48, 148, 72, 22);
          ctx.strokeStyle = theme.strap;
          ctx.globalAlpha = 0.42;
          ctx.lineWidth = 2.6;
          ctx.stroke();
          ctx.globalAlpha = 1;
          ctx.fillStyle = theme.strap;
          for (const [dx, dy] of [[46, 55], [214, 55], [48, 113], [212, 113]]) {
            ctx.beginPath(); ctx.arc(dx, dy, 3.8, 0, Math.PI * 2); ctx.fill();
          }
          drawCenteredFittedText(ctx, label, cx, 85, 134, 38, 18, theme.text);
        } else if (tagShape === 'bone') {
          drawJumpRing(40);
          const traceBone = () => {
            ctx.beginPath();
            ctx.moveTo(64, 48);
            ctx.lineTo(196, 48);
            ctx.bezierCurveTo(202, 30, 238, 30, 238, 56);
            ctx.bezierCurveTo(238, 68, 229, 77, 220, 82);
            ctx.bezierCurveTo(229, 87, 238, 96, 238, 108);
            ctx.bezierCurveTo(238, 134, 202, 134, 196, 116);
            ctx.lineTo(64, 116);
            ctx.bezierCurveTo(58, 134, 22, 134, 22, 108);
            ctx.bezierCurveTo(22, 96, 31, 87, 40, 82);
            ctx.bezierCurveTo(31, 77, 22, 68, 22, 56);
            ctx.bezierCurveTo(22, 30, 58, 30, 64, 48);
            ctx.closePath();
          };
          fillAndStrokeShape(traceBone, 32, 132);
          // Subtle inner highlight along bridge
          ctx.strokeStyle = 'rgba(255,255,255,0.68)';
          ctx.lineWidth = 2.6;
          ctx.beginPath();
          ctx.moveTo(68, 57);
          ctx.lineTo(192, 57);
          ctx.stroke();
          drawCenteredFittedText(ctx, label, cx, 83, 144, 38, 18, theme.text);
        } else if (tagShape === 'heart') {
          drawJumpRing(34);
          const traceHeart = () => {
            ctx.beginPath();
            ctx.moveTo(cx, 44);
            ctx.bezierCurveTo(154, 22, 228, 30, 226, 74);
            ctx.bezierCurveTo(224, 108, 166, 126, cx, 138);
            ctx.bezierCurveTo(94, 126, 36, 108, 34, 74);
            ctx.bezierCurveTo(32, 30, 106, 22, cx, 44);
            ctx.closePath();
          };
          fillAndStrokeShape(traceHeart, 30, 138);
          // Glossy heart highlight
          ctx.strokeStyle = 'rgba(255,255,255,0.72)';
          ctx.lineWidth = 3.5;
          ctx.lineCap = 'round';
          ctx.beginPath();
          ctx.arc(76, 66, 20, Math.PI * 1.08, Math.PI * 1.52);
          ctx.stroke();
          drawCenteredFittedText(ctx, label, cx, 84, 138, 38, 18, theme.text);
        } else if (tagShape === 'chip') {
          drawJumpRing(22);
          // Golden IC pins protruding left, right, and bottom
          ctx.fillStyle = '#F5C443';
          ctx.strokeStyle = '#8A560E';
          ctx.lineWidth = 2.6;
          for (const py of [50, 68, 86, 104]) {
            drawRoundedRectPath(ctx, 18, py - 4, 20, 8, 3); ctx.fill(); ctx.stroke();
            drawRoundedRectPath(ctx, 222, py - 4, 20, 8, 3); ctx.fill(); ctx.stroke();
          }
          for (const px of [64, 90, 116, 144, 170, 196]) {
            drawRoundedRectPath(ctx, px - 4, 118, 8, 16, 3); ctx.fill(); ctx.stroke();
          }
          const traceChip = () => {
            const x = 36, y = 34, cw = 188, ch = 88, cut = 14;
            ctx.beginPath();
            ctx.moveTo(x + cut, y);
            ctx.lineTo(x + cw - cut, y);
            ctx.lineTo(x + cw, y + cut);
            ctx.lineTo(x + cw, y + ch - cut);
            ctx.lineTo(x + cw - cut, y + ch);
            ctx.lineTo(x + cut, y + ch);
            ctx.lineTo(x, y + ch - cut);
            ctx.lineTo(x, y + cut);
            ctx.closePath();
          };
          fillAndStrokeShape(traceChip, 34, 122);
          // Inner die bevel + pin-1 orientation dot
          drawRoundedRectPath(ctx, 48, 45, 164, 66, 8);
          ctx.strokeStyle = theme.strap;
          ctx.globalAlpha = 0.45;
          ctx.lineWidth = 2.5;
          ctx.stroke();
          ctx.globalAlpha = 1;
          ctx.fillStyle = theme.strap;
          ctx.beginPath();
          ctx.arc(57, 54, 4.2, 0, Math.PI * 2);
          ctx.fill();
          drawCenteredFittedText(ctx, label, cx, 79, 142, 38, 18, theme.text);
        } else {
          // Default: classic rounded rectangle ('pill')
          const tw = 226;
          const th = 96;
          const tx = cx - tw / 2;
          const ty = 32;
          drawJumpRing(24);
          fillAndStrokeShape(() => drawRoundedRectPath(ctx, tx, ty, tw, th, 28), ty, ty + th);
          drawRoundedRectPath(ctx, tx + 9, ty + 9, tw - 18, th - 18, 20);
          ctx.strokeStyle = 'rgba(255,255,255,0.65)';
          ctx.lineWidth = 2.5;
          ctx.stroke();
          drawCenteredFittedText(ctx, label, cx, ty + th / 2 + 1, tw - 44, 42, 20, theme.text);
        }
        ctx.restore();
      }
    });

    const tagJumpRingY = tagShape === 'fish' ? 37
      : tagShape === 'bone' ? 40
      : tagShape === 'heart' ? 34
      : (tagShape === 'catHead' || tagShape === 'cloud' || tagShape === 'lock' || tagShape === 'chip') ? 22
      : 24;
    const pendant = isTagOnly
      ? { mode: 'topRing', hingeY: Math.round((tagJumpRingY / h) * 10000) / 10000, slide: 5.6 }
      : { mode: 'collarSplit', splitY: Math.round((84 / h) * 10000) / 10000, slide: 6.4 };
    const styleMeta = NAMETAG_STYLES.find((s) => s.id === style) || NAMETAG_STYLES[0];
    const tagShapeMeta = NAMETAG_TAG_SHAPES.find((s) => s.id === tagShape) || NAMETAG_TAG_SHAPES[0];
    const labelPrefix = isTagOnly && tagShape !== 'pill' ? tagShapeMeta.label : styleMeta.label;
    return {
      _label: `${labelPrefix} · ${label}`,
      _customNameTag: true,
      _nameTagConfig: { text: label, subtitle: badgeSub, style, tagShape, theme: theme.id, strapScale },
      pendant,
      png: rendered.png,
      dataUrl: rendered.dataUrl,
      width: rendered.width,
      height: rendered.height,
      anchor: 'neck',
      offsetX: 0,
      offsetY: isTagOnly ? 20 : 12,
      scale: isTagOnly ? 0.44 : 0.48,
      rotation: 0
    };
  }

  const DESKSIGN_FONTS = [
    { id: 'sans', label: '黑体', stack: '"PingFang SC", "Hiragino Sans GB", "Microsoft YaHei UI", "Microsoft YaHei", "Segoe UI", "Noto Sans SC", system-ui, sans-serif', weight: '800' },
    { id: 'round', label: '圆体', stack: '"SF Pro Rounded", "Hiragino Maru Gothic ProN", "YouYuan", "Microsoft YaHei UI", "PingFang SC", "Microsoft YaHei", sans-serif', weight: '800' },
    { id: 'mono', label: '等宽', stack: '"SF Mono", "Menlo", "Consolas", "Monaco", "Microsoft YaHei", "PingFang SC", monospace', weight: '800' },
    { id: 'serif', label: '衬线', stack: '"Songti SC", "STSong", "Noto Serif SC", "SimSun", Georgia, serif', weight: '800' }
  ];

  const DESKSIGN_THEMES = [
    { id: 'cxmtBlue', label: '长鑫蓝', header: '#1E5CC7', headerText: '#FFFFFF', card: '#FFFFFF', cardMid: '#F8FBFF', border: '#12357A', back: '#CBD5E1', text: '#14336E' },
    { id: 'cleanSlate', label: '洁净白', header: '#334155', headerText: '#FFFFFF', card: '#FFFFFF', cardMid: '#F8FAFC', border: '#1E293B', back: '#CBD5E1', text: '#0F172A' },
    { id: 'amberAlert', label: '警报橙', header: '#D97706', headerText: '#FFFFFF', card: '#FFFDF5', cardMid: '#FEF3C7', border: '#92400E', back: '#DFCFA9', text: '#78350F' },
    { id: 'geekDark', label: '极客黑', header: '#1E5CC7', headerText: '#FFFFFF', card: '#111827', cardMid: '#1E293B', border: '#0B1220', back: '#475569', text: '#F1F5F9' },
    { id: 'forestGreen', label: '森系绿', header: '#15803D', headerText: '#FFFFFF', card: '#F7FEF9', cardMid: '#DCFCE7', border: '#14532D', back: '#BDD7C8', text: '#14532D' }
  ];

  const DESKSIGN_DOTS = [
    { id: 'green', label: '绿灯', color: '#22C55E', glow: 'rgba(34, 197, 94, 0.28)' },
    { id: 'amber', label: '黄灯', color: '#F59E0B', glow: 'rgba(245, 158, 11, 0.28)' },
    { id: 'red', label: '红灯', color: '#EF4444', glow: 'rgba(239, 68, 68, 0.28)' },
    { id: 'none', label: '无灯', color: null, glow: null }
  ];

  function renderDeskSignDecoration(config) {
    const rawText = String((config && config.text) || '').trim().slice(0, 12);
    const label = rawText || '调试中';
    const hasHeader = config && typeof config.header === 'string' ? config.header.trim().slice(0, 14) : 'CXMT · FAB';
    const fontMeta = DESKSIGN_FONTS.find((f) => f.id === (config && config.font)) || DESKSIGN_FONTS[0];
    const theme = DESKSIGN_THEMES.find((t) => t.id === (config && config.theme)) || DESKSIGN_THEMES[0];
    const dotMeta = DESKSIGN_DOTS.find((d) => d.id === (config && config.dot)) || DESKSIGN_DOTS[0];

    // 2x retina tabletop tent card (264x192 at scale 0.39 -> ~51.5 x 37.4 canvas units)
    const w = 264;
    const h = 192;
    const rendered = renderVectorSticker(w, h, (ctx) => {
      ctx.save();
      // Grounding desk shadow
      ctx.fillStyle = 'rgba(24, 34, 54, 0.16)';
      ctx.beginPath();
      ctx.ellipse(132, 168, 98, 15, 0, 0, Math.PI * 2);
      ctx.fill();

      // Back fold of 3D tent sign
      ctx.beginPath();
      ctx.moveTo(44, 32);
      ctx.lineTo(222, 32);
      ctx.lineTo(242, 148);
      ctx.lineTo(212, 156);
      ctx.closePath();
      ctx.fillStyle = theme.back;
      ctx.fill();
      ctx.strokeStyle = theme.border;
      ctx.lineWidth = 5;
      ctx.lineJoin = 'round';
      ctx.stroke();

      // Front face of tent sign
      const fx = 28, fy = 32, fw = 200, fh = 132, fr = 22;
      const cg = ctx.createLinearGradient(fx, fy, fx, fy + fh);
      cg.addColorStop(0, theme.card);
      cg.addColorStop(1, theme.cardMid);
      drawRoundedRectPath(ctx, fx, fy, fw, fh, fr);
      ctx.fillStyle = cg;
      ctx.fill();

      const headerH = hasHeader ? 46 : 0;
      if (hasHeader) {
        ctx.save();
        drawRoundedRectPath(ctx, fx, fy, fw, fh, fr);
        ctx.clip();
        ctx.fillStyle = theme.header;
        ctx.fillRect(fx, fy, fw, headerH);
        ctx.fillStyle = 'rgba(255,255,255,0.16)';
        ctx.fillRect(fx, fy, fw, 14);
        ctx.restore();
      }

      // Outer border
      drawRoundedRectPath(ctx, fx, fy, fw, fh, fr);
      ctx.strokeStyle = theme.border;
      ctx.lineWidth = 6;
      ctx.stroke();

      // Subtle inner sheen line
      drawRoundedRectPath(ctx, fx + 7, fy + 7, fw - 14, fh - 14, fr - 5);
      ctx.strokeStyle = theme.id === 'geekDark' ? 'rgba(255,255,255,0.10)' : 'rgba(255,255,255,0.65)';
      ctx.lineWidth = 2.5;
      ctx.stroke();

      // Header text
      if (hasHeader) {
        drawCenteredFittedText(ctx, hasHeader, fx + fw / 2, fy + headerH / 2 + 1, fw - 28, 22, 14, theme.headerText, fontMeta.stack, '800');
      }

      // Main label + optional status LED dot
      const bodyTop = fy + headerH;
      const bodyCenterY = bodyTop + (fh - headerH) / 2 + 1;
      if (dotMeta.color) {
        const dotX = fx + 28;
        ctx.fillStyle = dotMeta.glow;
        ctx.beginPath();
        ctx.arc(dotX, bodyCenterY, 14, 0, Math.PI * 2);
        ctx.fill();
        ctx.fillStyle = dotMeta.color;
        ctx.beginPath();
        ctx.arc(dotX, bodyCenterY, 8.5, 0, Math.PI * 2);
        ctx.fill();
        ctx.fillStyle = 'rgba(255,255,255,0.55)';
        ctx.beginPath();
        ctx.arc(dotX - 2.6, bodyCenterY - 2.6, 2.5, 0, Math.PI * 2);
        ctx.fill();
        drawCenteredFittedText(ctx, label, fx + fw / 2 + 13, bodyCenterY, fw - 66, 44, 20, theme.text, fontMeta.stack, fontMeta.weight);
      } else {
        drawCenteredFittedText(ctx, label, fx + fw / 2, bodyCenterY, fw - 34, 46, 20, theme.text, fontMeta.stack, fontMeta.weight);
      }

      ctx.restore();
    });

    return {
      _label: `长鑫工位牌 · ${label}`,
      _customDeskSign: true,
      _deskSignConfig: { text: label, header: hasHeader, font: fontMeta.id, theme: theme.id, dot: dotMeta.id },
      png: rendered.png,
      dataUrl: rendered.dataUrl,
      width: rendered.width,
      height: rendered.height,
      anchor: 'desk',
      offsetX: -102,
      offsetY: -20,
      scale: 0.39,
      rotation: 0
    };
  }

  global.KuroDecorations = {
    countdownDays, chinaDay, currentCard, restoreCountdown, offworkTime, timeLeft, clockMinute,
    ANCHOR_META,
    NAMETAG_STYLES,
    NAMETAG_TAG_SHAPES,
    NAMETAG_THEMES,
    DESKSIGN_FONTS,
    DESKSIGN_THEMES,
    DESKSIGN_DOTS,
    getBuiltins,
    processUploadedFile,
    renderNameTagDecoration,
    renderDeskSignDecoration
  };
})(window);
