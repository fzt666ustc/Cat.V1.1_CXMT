/* Fixed props are ordinary skin layers. Native desk companions never read
 * the list, the custom sign text or the user's image. */
(() => {
  'use strict';

  function catalog() {
    const list = window.KuroDecorations.getBuiltins();
    // Keep the counters within reach without changing the source catalog.
    return list.filter(b => b.countdown).concat(list.filter(b => !b.countdown));
  }

  function find(layers, b) {
    return layers.findIndex(d => d._builtinId === b.id ||
      (d.anchor === 'desk' && b.anchor === 'desk' && (b.countdown
        ? d.countdown === b.countdown
        : !d.countdown && !d._builtinId && d.png.replace(/^data:image\/png;base64,/, '') === b.png)));
  }

  // Prefer the original spot when possible. Never move existing layers.
  function place(item, layers) {
    if (item.anchor !== 'desk') return item;
    const filled = layers.filter(d => d.anchor === 'desk');
    const score = ([x,y]) => Math.min(78, ...filled.map(d =>
      Math.hypot((d.offsetX || 0) - x, (d.offsetY || 0) - y)));
    const first = [item.offsetX ?? 104, item.offsetY ?? -12];
    if (score(first) > 61) return item;
    const places = [first, [-first[0], first[1]], [-103, -94], [103, -94],
      [-111, -163], [112, -163], [-140, -39], [133, -42], [0, -188]];
    const [x,y] = places.reduce((best, point) => score(point) > score(best) ? point : best);
    return {...item, offsetX:x, offsetY:y};
  }

  function customCard(key, name, tag, image, placed, onClick) {
    const card = document.createElement('button');
    card.type = 'button';
    card.className = 'deco-card deco-card-custom' + (placed ? ' worn' : '');
    card.dataset.prop = key;
    const thumb = document.createElement('div');
    thumb.className = 'deco-card-thumb';
    if (image) {
      const img = document.createElement('img');
      img.src = image.startsWith('data:') ? image : 'data:image/png;base64,' + image;
      img.alt = '';
      thumb.appendChild(img);
    } else {
      thumb.classList.add('desk-upload-icon');
      thumb.textContent = '+';
      thumb.setAttribute('aria-hidden','true');
    }
    const title = document.createElement('span');
    title.className = 'deco-card-name';
    title.textContent = card.title = name;
    const detail = document.createElement('span');
    detail.className = 'deco-card-tag';
    detail.textContent = tag;
    card.append(thumb, title, detail);
    card.addEventListener('click', onClick);
    return card;
  }

  function openSign() {
    window.KuroExplodedStudio.openDrawer('accessories');
    const input = document.getElementById('desksign-text');
    document.getElementById('desksign-maker-card').scrollIntoView({block:'nearest'});
    input.focus({preventScroll:true});
    input.select();
  }

  window.CatDeskProps = {catalog, find, place, customCard, openSign};
})();
