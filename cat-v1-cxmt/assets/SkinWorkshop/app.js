/* KuroCat Skin Workshop Interactive Studio Controller */
(function () {
  'use strict';

  const Spec = window.KuroSpec;
  const Renderer = window.KuroRenderer;
  const Analyzer = window.KuroPhotoAnalyzer;
  const DecoLib = window.KuroDecorations;
  const DeskProps = window.CatDeskProps;
  const PixelLayers = window.KuroPixelLayers || null;
  const CAT_VERSION = '1.7.1';
  let usesPixelLayers = false;
  let pixelWorkspaceSkin = '';
  let loadingPixelWorkspaces = 0;

  // --- Application State ---
  const defaultBootPreset = Spec.EXTRA_PRESETS.find((p) => p.id === 'tuxedo') || Spec.EXTRA_PRESETS[0];
  let rawSkin = deepClone(defaultBootPreset.spec);
  rawSkin.author = Spec.DEFAULT_AUTHOR;
  if (!rawSkin.decorations) rawSkin.decorations = [];
  let resolvedSkin = Spec.resolveSkin(rawSkin);
  const animState = Renderer.createDefaultState();

  let currentPose = 'idle'; // optional API override; default 'idle' runs full live interactive mode
  let showWhiteOutline = false; // default OFF for clean canvas preview
  let kbTheme = 'classicMilk';
  let eyeTheme = 'neonChartreuse';
  let overrideSkinIris = false;
  let pointerTarget = { yaw: 0, pitch: 0, gazeX: 0, gazeY: 0, active: false };
  let editingRegionIdx = -1;
  let draggingHandle = null; // { anchorIdx, kind: 'main'|'in'|'out' }
  let selectedDecoIdx = -1;
  let draggingDeco = null; // { mode: 'move'|'scale'|'rotate', startPos, origOffsetX, origOffsetY, origScale, origRot, center, startDist, startAngle }
  let decoFilterCat = 'all';
  let lastRenderTransforms = { seatX: 184, seatY: 226, headCenter: { x: 184, y: 126 } };

  // Live interactive state (real keyboard typing, petting, hunting shake, scruff dragging, idle sleep)
  const pressedKeyCaps = new Map(); // KeyboardEvent.code -> KEYCAPS item
  const live = {
    lastActivity: performance.now(),
    lastKeyTime: 0,
    lastMouseClickTime: 0,
    huntEnergy: 0,
    petHead: 0,
    petBody: 0,
    lastClientX: 0,
    lastClientY: 0,
    lastClientTime: 0,
    draggingCat: null, // { pointerId, startClientX, startClientY, lastClientX, lastClientY, lastTime, downTime, engaged, startZone, startRegionIdx }
    dragOffsetX: 0,
    dragOffsetY: 0,
    dragVelX: 0,
    dragVelY: 0
  };

  // Photo state
  let photoImg = null;
  let photoOpts = {
    levelAngle: 0,
    photoRenderMode: 'photoCat', // smart coat, head only or vector
    colorCount: 4,
    smoothness: 1.0,
    tone: 'faithful',
    addTabby: 'auto',
    softColorpoint: true,
    includeNose: true,
    includePads: true,
    includeIris: true
  };
  let photoEyedropTarget = null; // null | 'iris' | 'body'
  let photoFilename = '';
  let lastPortrait = null, levelDirty = false, redrawCoat = null;
  const levelThumb=document.createElement('canvas');
  levelThumb.className='seg-thumb';levelThumb.hidden=true;
  const levelImg=document.getElementById('photo-seg-img');
  levelImg.after(levelThumb);
  const photoViews = window.KuroPhotoViews.bind({
    current:()=>Spec.photoLayer(rawSkin),
    image:png=>Renderer.getDecorationImage(png),
    level:()=>resolvedSkin._levelHead,
    changed:finish=>{
      if(finish){syncSkin(true);commitHistoryNow();}
      else syncSkin(true,{fastPaint:true,keepShapeControls:true});
    },
    notify:showToast
  });
  let photoGuide = null, activeGuide = null, photoLoadId = 0;
  let marksToPlace = [], previousPhotoMode = '';
  const landmarkSteps=['点照片左侧的耳尖','点照片右侧的耳尖','点下巴的最低处'];
  const fullBodyInput = document.getElementById('photo-full-body');
  const fitTools = document.getElementById('photo-fit-tools');
  const coverage = document.getElementById('photo-coverage');
  const coveragePanel = document.getElementById('photo-coverage-panel');
  const coatCard = document.getElementById('photo-body-card');
  const coatButton = document.getElementById('photo-apply-body');
  const coatNote = document.getElementById('photo-body-note');
  const smartMode = () => photoOpts.photoRenderMode==='photoCat';
  const withBody = () => smartMode() ? coverage.value!=='head' : fullBodyInput.checked;
  let estimate=null, pendingCoat=null, previewSerial=0, coatApplied=null;
  function invalidateCoat(){
    pendingCoat=null;redrawCoat=null;
    ++previewSerial;
    coatCard.hidden=true;
    coveragePanel.hidden=true;
  }
  function resetCoverage(auto){
    if(!photoGuide || !photoImg)return;
    estimate=window.KuroPhotoBody.estimate(photoImg,photoGuide);
    if(auto)coverage.value=estimate.kind;
    if(coverage.value!=='head')Object.assign(photoGuide,estimate.guides(coverage.value));
  }
  function setCoverage(auto){
    if(!fittingPhoto()||!smartMode())return;
    resetCoverage(auto);
    frameSelection();
    drawPhotoWorkspace();
    runPhotoAnalysis(true);
  }
  coverage.addEventListener('change',()=>setCoverage(false));
  document.getElementById('photo-auto').addEventListener('click',()=>setCoverage(true));
  function coatKey(){
    return JSON.stringify([workspaceId,photoLoadId,coverage.value,photoGuide.shoulderL,photoGuide.shoulderR,photoGuide.pawL,photoGuide.pawR]);
  }
  function showCoatPreview(head){
    if(!smartMode())return;
    const area=coverage.value;
    const proposal=window.KuroPhotoBody.generate(photoImg,photoGuide,area);
    const maps=proposal?.maps;
    const applied=maps && coatApplied===coatKey();
    pendingCoat=maps?{...proposal,head,workspace:workspaceId}:null;
    const title=document.getElementById('photo-body-title');
    coveragePanel.hidden=false;
    coatCard.hidden=false;
    coatButton.hidden=!maps||applied;
    title.textContent=area==='head'?'仅换猫头':!maps?'请调整取样点':applied?'已应用身体花纹':area==='full'?'全身预览':'半身预览';
    coatNote.textContent=area==='head'?'保留现在的身体。如果照片还拍到了胸口或前爪，可手动更改照片范围。':
      !maps?'青色点太近、交叉或超出猫咪。请重新定位，身体保持不变。':
      applied?'已分层放入各部位。可继续画，也可撤销。':
      area==='full'?'胸口和前爪取自照片，后腿和尾巴按毛色补配。确认后再换身体。':
      '胸口取自照片，四肢和尾巴按胸前毛色补配。确认后再换身体。';
    const st=Renderer.createDefaultState();
    st.time=.4;
    const skin={...resolvedSkin};
    if(maps){
      skin.photoCoat=true;
      skin.palette={...skin.palette};
      for(const [k,c] of Object.entries(proposal.palette))skin.palette[k]=Spec.parseHexColor(c);
      skin._livePartTextures={...skin._livePartTextures,...maps};
      skin._livePartTextureRev={};
    }
    const c=document.getElementById('photo-body-preview'),ctx=c.getContext('2d');
    const serial=++previewSerial;
    function render(){
      if(serial!==previewSerial)return;
      skin.decorations=resolvedSkin.decorations;
      skin._levelHead=resolvedSkin._levelHead;
      ctx.clearRect(0,0,c.width,c.height);
      Renderer.drawScene(ctx,skin,st,{kbTheme,eyeTheme,overrideSkinIris,whiteOutline:showWhiteOutline});
    }
    redrawCoat=render;
    // Decoration images can finish decoding one frame after a photo is replaced.
    render();
    const img=new Image();
    img.onload=()=>requestAnimationFrame(render);
    img.src='data:image/png;base64,'+head.png;
  }
  coatButton.addEventListener('click',()=>{
    if(!pendingCoat || !fittingPhoto() || !smartMode())return;
    if(loadingPixelWorkspaces || PixelLayers.getFloatingTransform()){
      showToast('请等图层载入并完成贴图调整。');return;
    }
    if(pendingCoat.workspace!==workspaceId || Spec.photoLayer(rawSkin)!==pendingCoat.head){
      runPhotoAnalysis(true);
      showToast('皮肤已变化，请重新确认预览。');return;
    }
    commitHistoryNow();
    preparePixelWorkspace();
    if(!PixelLayers.applyPhotoCoat(pendingCoat.maps,pendingCoat.palette,usesPixelLayers)){
      showToast('有部位已达图层上限，请先合并图层。');return;
    }
    coatApplied=coatKey();
    syncSkin(true);
    showCoatPreview(pendingCoat.head);
    stageCoatBadge.textContent='照片原貌 · 身体已分层';
    showToast('已应用身体花纹，原图层保留在下方');
  });
  const photoFocus = document.getElementById('photo-focus');
  let focusBounds = null;
  // Freeze the viewport while a handle is being dragged.
  function frameSelection() {
    const keys = Object.keys(photoGuide || {}).filter(key => withBody() || !/^(paw|shoulder)/.test(key));
    if (!keys.length || !photoFocus.checked) { focusBounds = null; return; }
    const xs = keys.map(key => photoGuide[key].x), ys = keys.map(key => photoGuide[key].y);
    focusBounds = {left:Math.min(...xs), right:Math.max(...xs), top:Math.min(...ys), bottom:Math.max(...ys)};
  }
  photoFocus.addEventListener('change', () => { frameSelection(); drawPhotoWorkspace(); });
  function fittingPhoto() { return framingStep === 'framed' && photoGuide; }
  function placePhotoGuide(box) {
    photoGuide = window.KuroPhotoFit.guides(box);
    if(smartMode())resetCoverage(true);
    frameSelection();
    setFramingStep('framed');
    drawPhotoWorkspace();
    runPhotoAnalysis(false);
    if(smartMode())coatCard.closest(".drawer-scroll-body").scrollTop=0;
  }
  fullBodyInput.addEventListener('change', () => {
    if (!fittingPhoto()) return;
    frameSelection();
    drawPhotoWorkspace();
    runPhotoAnalysis(true);
  });
  let framingStep = 'none'; // none | landmarks | framed
  let vectorRequested = false;

  // Pen tool (钢笔画分区) — see the "Pen Tool" section below
  let penSpace = 'head';
  let penMode = 'split';
  let penColor = '#FAF4EA';
  let penMirror = false;
  let penWidth = 2.2;
  let pen = null;          // active drawing session, null when the pen is off
  let penPreviewSkin = null; // resolved skin with the side / shape under the cursor added, for live preview

  // Blink & typing timers
  let nextBlinkAt = 2.6;
  let typingTimer = 0;

  // DOM References
  const catCanvas = document.getElementById('cat-canvas');
  const catCtx = catCanvas.getContext('2d');
  const canvasFrame = document.getElementById('canvas-frame');
  const skinNameInput = document.getElementById('skin-name');
  const skinAuthorInput = document.getElementById('skin-author');
  const validationPill = document.getElementById('validation-pill');
  const stageCoatBadge = document.getElementById('stage-coat-badge');
  const stageCard = canvasFrame ? canvasFrame.closest('.stage-card') : null;
  const stageColumn = canvasFrame ? canvasFrame.closest('.stage-column') : null;
  const editModeBanner = document.getElementById('btn-exit-region-edit') || { hidden: true };
  const decoBanner = document.getElementById('deco-banner');
  const decoRemoveButton = document.getElementById('btn-remove-selected-deco');
  const toastEl = document.getElementById('toast');

  // Floating transparent desktop pet layout controller (active when workbench is in .mode-editing)
  const PET_LAYOUT_KEY = 'kurocat_floating_pet_v2';
  const defaultPetLayout = () => ({ x: null, y: null, width: 228, minimized: false });
  let petLayout = (() => {
    try {
      const saved = JSON.parse(localStorage.getItem(PET_LAYOUT_KEY) || 'null');
      if (saved && typeof saved.width === 'number') {
        return {
          x: typeof saved.x === 'number' && isFinite(saved.x) ? saved.x : null,
          y: typeof saved.y === 'number' && isFinite(saved.y) ? saved.y : null,
          width: Spec.clamp(saved.width, 136, 480),
          minimized: Boolean(saved.minimized)
        };
      }
    } catch (_) {}
    return defaultPetLayout();
  })();

  function savePetLayout() {
    try { localStorage.setItem(PET_LAYOUT_KEY, JSON.stringify(petLayout)); } catch (_) {}
  }

  function isFloatingPetMode() {
    const wb = document.getElementById('workshop-view');
    return !!(wb && wb.classList.contains('mode-editing') && stageColumn);
  }

  function applyFloatingPetLayout() {
    if (!stageColumn) return;
    const isFloat = isFloatingPetMode();
    const toolbar = document.getElementById('floating-pet-toolbar');
    const resizeBtn = document.getElementById('btn-pet-resize');
    const bubble = document.getElementById('floating-pet-bubble');
    const settingsPop = document.getElementById('floating-pet-settings');
    const sizeValEl = document.getElementById('fpet-size-val');
    if (sizeValEl) sizeValEl.textContent = Math.round(petLayout.width) + 'px';

    if (!isFloat) {
      stageColumn.classList.remove('is-minimized', 'is-floating-active');
      stageColumn.style.width = '';
      stageColumn.style.left = '';
      stageColumn.style.top = '';
      stageColumn.style.right = '';
      stageColumn.style.bottom = '';
      if (toolbar) toolbar.hidden = true;
      if (resizeBtn) resizeBtn.hidden = true;
      if (bubble) bubble.hidden = true;
      if (settingsPop) settingsPop.hidden = true;
      return;
    }

    if (toolbar) toolbar.hidden = false;
    if (resizeBtn) resizeBtn.hidden = false;
    stageColumn.classList.toggle('is-minimized', !!petLayout.minimized);
    if (bubble) bubble.hidden = !petLayout.minimized;

    const w = Spec.clamp(Math.round(petLayout.width), 136, 480);
    const h = Math.round((w * 320) / 360);
    stageColumn.style.width = w + 'px';
    if (typeof petLayout.x === 'number' && typeof petLayout.y === 'number') {
      const clampedX = Spec.clamp(petLayout.x, 8, Math.max(8, window.innerWidth - w - 8));
      const clampedY = Spec.clamp(petLayout.y, 38, Math.max(38, window.innerHeight - h - 8));
      petLayout.x = clampedX;
      petLayout.y = clampedY;
      stageColumn.style.left = clampedX + 'px';
      stageColumn.style.top = clampedY + 'px';
      stageColumn.style.right = 'auto';
      stageColumn.style.bottom = 'auto';
    } else {
      stageColumn.style.left = '24px';
      stageColumn.style.top = '122px';
      stageColumn.style.right = 'auto';
      stageColumn.style.bottom = 'auto';
    }
  }

  const photoCanvas = document.getElementById('photo-canvas');
  const photoCtx = photoCanvas.getContext('2d');
  const photoDropzone = document.getElementById('photo-dropzone');
  const photoFileInput = document.getElementById('photo-file-input');

  function deepClone(o) {
    return JSON.parse(JSON.stringify(o));
  }

  let toastTimer = null;
  function showToast(msg) {
    toastEl.textContent = msg;
    toastEl.classList.add('show');
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => toastEl.classList.remove('show'), 2600);
  }

  function preparePixelWorkspace() {
    if (!PixelLayers || usesPixelLayers) return;
    const signature = JSON.stringify(rawSkin);
    if (signature === pixelWorkspaceSkin) return;
    PixelLayers.rasterizeFromSkin(rawSkin, Spec.resolveSkin(rawSkin), eyeTheme, true);
    pixelWorkspaceSkin = signature;
  }

  function resetPixelWorkspace(id = ++workspaceSerial) {
    workspaceId = id;
    const skin = rawSkin;
    usesPixelLayers = Boolean(skin.partTextures && Object.values(skin.partTextures).some(Boolean));
    pixelWorkspaceSkin = '';
    if (!PixelLayers) return;
    if (!usesPixelLayers) {
      preparePixelWorkspace();
      return;
    }
    const ready = PixelLayers.rasterizeFromSkin(skin, Spec.resolveSkin(skin), eyeTheme, true);
    if (ready) {
      loadingPixelWorkspaces++;
      ready.then(() => {
        if (rawSkin === skin) syncSkin(true);
      }).finally(() => loadingPixelWorkspaces--);
    }
  }

  function buildExportObject(preview) {
    const skin = Spec.sanitizeForExport(rawSkin, preview);
    return PixelLayers && usesPixelLayers ? PixelLayers.applyToExportObject(skin) : skin;
  }

  function skinForLayerProject() {
    return { ...rawSkin, _offlineUsesPixelLayers: usesPixelLayers };
  }

  async function restoreLayerProject(project) {
    if (project.skin && !Spec.validateRawSkin(project.skin).ok) throw new Error('Invalid project skin');
    if (!project.parts || !PixelLayers.PART_KEYS.some(k=>project.parts[k]?.layers?.length)) {
      throw new Error('Empty layer project');
    }
    snapshotCurrentSkinForUndo();
    if (project.skin) {
      const { _offlineUsesPixelLayers, ...skin } = project.skin;
      rawSkin = skin;
      rawSkin.author = Spec.skinAuthor(rawSkin.author);
      if (!rawSkin.decorations) rawSkin.decorations = [];
      if (!rawSkin.shape) rawSkin.shape = { build: 'standard' };
    }
    usesPixelLayers = project.skin?._offlineUsesPixelLayers !== false;
    pixelWorkspaceSkin = '';
    workspaceId = ++workspaceSerial;
    loadingPixelWorkspaces++;
    try { await PixelLayers.restoreProject(project); }
    finally { loadingPixelWorkspaces--; }
    syncPhotoSource();
    syncNameTagControlsFromSkin();
    syncDeskSignControlsFromSkin();
    syncEyeOpacityControlsFromSkin();
  }

  function getEyeOpacity(kind) {
    const pto = rawSkin.partTextureOptions || {};
    const rawVal = pto[kind];
    if (typeof rawVal === 'number' && Number.isFinite(rawVal)) return Spec.clamp(rawVal, 0, 1);
    if (PixelLayers && usesPixelLayers) {
      const plOpts = PixelLayers.getOptions();
      if (typeof plOpts[kind] === 'number' && Number.isFinite(plOpts[kind])) return Spec.clamp(plOpts[kind], 0, 1);
    }
    return 1;
  }

  function syncEyeOpacityControlsFromSkin() {
    const irisTrans = Math.round((1 - getEyeOpacity('irisOpacity')) * 100);
    const pupilTrans = Math.round((1 - getEyeOpacity('pupilOpacity')) * 100);
    const pIris = document.getElementById('photo-iris-transparency');
    const pIrisVal = document.getElementById('photo-iris-transparency-val');
    const pPupil = document.getElementById('photo-pupil-transparency');
    const pPupilVal = document.getElementById('photo-pupil-transparency-val');
    if (pIris) pIris.value = String(irisTrans);
    if (pIrisVal) pIrisVal.textContent = irisTrans >= 100 ? '100%（全透明）' : `${irisTrans}%`;
    if (pPupil) pPupil.value = String(pupilTrans);
    if (pPupilVal) pPupilVal.textContent = pupilTrans >= 100 ? '100%（全透明）' : `${pupilTrans}%`;

    const palIris = document.getElementById('pal-iris-transparency');
    const palIrisVal = document.getElementById('pal-iris-transparency-val');
    const palPupil = document.getElementById('pal-pupil-transparency');
    const palPupilVal = document.getElementById('pal-pupil-transparency-val');
    if (palIris) palIris.value = String(irisTrans);
    if (palIrisVal) palIrisVal.textContent = irisTrans >= 100 ? '100%（全透明）' : `${irisTrans}%`;
    if (palPupil) palPupil.value = String(pupilTrans);
    if (palPupilVal) palPupilVal.textContent = pupilTrans >= 100 ? '100%（全透明）' : `${pupilTrans}%`;

    const eyelessWarn = document.getElementById('photo-eyeless-warn');
    if (eyelessWarn) {
      const isVectorPhotoOnly = photoImg && photoOpts.photoRenderMode === 'vector'
        && !(rawSkin && rawSkin.partTextures && rawSkin.partTextures.head);
      eyelessWarn.hidden = !(isVectorPhotoOnly && irisTrans >= 100 && pupilTrans >= 100);
    }
  }

  function setEyeOpacity(kind, opacity, skipPaletteRebuild) {
    if (kind !== 'irisOpacity' && kind !== 'pupilOpacity') return;
    const clamped = Math.round(Spec.clamp(Number(opacity), 0, 1) * 100) / 100;
    if (!rawSkin.partTextureOptions || typeof rawSkin.partTextureOptions !== 'object') {
      rawSkin.partTextureOptions = {};
    }
    if (clamped >= 0.999) {
      delete rawSkin.partTextureOptions[kind];
      if (!Object.keys(rawSkin.partTextureOptions).length) delete rawSkin.partTextureOptions;
    } else {
      rawSkin.partTextureOptions[kind] = clamped;
    }
    if (PixelLayers) {
      PixelLayers.setOption(kind, clamped, { silent: true });
    }
    syncEyeOpacityControlsFromSkin();
    syncSkin(true, skipPaletteRebuild ? { skipPaletteUI: true } : undefined);
  }

  function resetPreviewEyeOverride() {
    overrideSkinIris = false;
    const sel = document.getElementById('eye-theme-select');
    if (sel) sel.value = 'skin';
  }

  // --- Core Sync ---
  function syncSkin(skipInputs, syncOpts) {
    const fastPaint = !!(syncOpts && syncOpts.fastPaint);
    if(resolvedSkin._levelHead||levelDirty)clearLevelPreview();
    if (!skipInputs) {
      if (skinNameInput) skinNameInput.value = rawSkin.name || '';
      if (skinAuthorInput) skinAuthorInput.value = rawSkin.author;
    }
    if (!rawSkin.decorations) rawSkin.decorations = [];
    rawSkin.decorations.forEach(DecoLib.restoreCountdown);
    if (selectedDecoIdx >= rawSkin.decorations.length) selectedDecoIdx = -1;
    resolvedSkin = Spec.resolveSkin(rawSkin);
    // The renderer draws the real photo face as layer zero. A skin made
    // in another editor may have put it elsewhere. Align the editable
    // layer indices before hit tests so dragging a prop never moves a face.
    if (resolvedSkin.hasPhotoHead) {
      const photo = rawSkin.decorations.indexOf(Spec.photoLayer(rawSkin));
      if (photo > 0) {
        rawSkin.decorations.unshift(...rawSkin.decorations.splice(photo, 1));
        if (selectedDecoIdx === photo) selectedDecoIdx = 0;
        else if (selectedDecoIdx >= 0 && selectedDecoIdx < photo) selectedDecoIdx++;
      }
    }
    refitWornNameTagToShape();
    if (PixelLayers && usesPixelLayers) PixelLayers.attachToResolvedSkin(resolvedSkin);
    document.getElementById('photo-template-options').hidden=!resolvedSkin.hasPhotoHead;
    Renderer.preloadDecorations(resolvedSkin.decorations);
    if(!fastPaint)photoViews.sync();

    if (!fastPaint) {
      const exportObj = buildExportObject();
      const check = Spec.validateRawSkin(exportObj);
      const jsonStr = JSON.stringify(exportObj, null, 2);
      const kb = (new Blob([jsonStr]).size / 1024).toFixed(1);

      if (validationPill) {
        if (check.ok) {
          const req = Spec.requiredAppVersion(exportObj);
          if (req.webOnly.length) {
            validationPill.className = 'validation-pill warn';
            validationPill.textContent = `⚠ 桌宠暂不支持「${req.webOnly.join('、')}」造型 · ${kb} KB`;
            validationPill.title = '这个造型仅供网页预览，请改用桌宠支持的造型后导出。';
          } else if (Spec.compareVersions(req.version, CAT_VERSION) > 0) {
            validationPill.className = 'validation-pill warn';
            validationPill.textContent = `⚠ 需 KuroCat ${req.version}+ · ${kb} KB`;
            validationPill.title = `此皮肤使用了透明纸贴图或新版图层选项，需 KuroCat ${req.version}+（当前 Cat 支持至 ${CAT_VERSION}）。`;
          } else {
            validationPill.className = 'validation-pill ok';
            validationPill.textContent = `✓ 桌宠 ${req.version}+ 可用 · ${kb} KB`;
            validationPill.title = req.reasons.length
              ? `需要 KuroCat ${req.version} 或更新版本：${[...new Set(req.reasons.filter((r) => r.version === req.version).map((r) => r.what))].join('、')}`
              : '所有支持皮肤的 KuroCat 版本（1.4.0 起）都能用';
          }
        } else {
          validationPill.className = 'validation-pill err';
          validationPill.textContent = `✕ ${check.error}`;
          validationPill.title = check.error;
        }
      }

      const jsonPre = document.getElementById('json-preview');
      if (jsonPre) jsonPre.textContent = jsonStr;
      const jsonNote = document.getElementById('json-size-note');
      if (jsonNote) jsonNote.textContent = `${kb} KB（导出时将附带 preview 缩略图）`;

      renderTurnCheck();
      if (!(syncOpts && syncOpts.skipPaletteUI)) renderPaletteUI();
      else syncEyeOpacityControlsFromSkin();
      if (!syncOpts?.keepShapeControls) renderShapeUI();
      renderDecorationsUI();
      syncEyeOpacityControlsFromSkin();
      scheduleHistory();
      if (PixelLayers) PixelLayers.scheduleSave();
    }
    if (window.KuroExplodedStudio && typeof window.KuroExplodedStudio.onSkinSynced === 'function') {
      window.KuroExplodedStudio.onSkinSynced(syncOpts);
    }
    updateHistoryButtons();
  }

  function updateSkullBanner() {}

  // --- Undo / Redo: unified pixel layer deltas + rawSkin metadata history ---
  const history = { undo: [], redo: [], current: null, timer: null, restoring: false, workspace: 0 };
  // Keep shape/photo edits in sequence with brush strokes, without flattening layers.
  let workspaceId = 0, workspaceSerial = 0;

  function updateHistoryButtons() {
    const canU = (PixelLayers && PixelLayers.canUndo()) || history.undo.length > 0;
    const canR = (PixelLayers && PixelLayers.canRedo()) || history.redo.length > 0;
    const btnU = document.getElementById('btn-undo');
    const btnR = document.getElementById('btn-redo');
    if (btnU) btnU.disabled = !canU;
    if (btnR) btnR.disabled = !canR;
  }

  function commitHistoryNow() {
    clearTimeout(history.timer);
    history.timer = null;
    const now = JSON.stringify(rawSkin);
    if (history.current === null || (now === history.current && history.workspace === workspaceId)) {
      history.current = now;
      history.workspace = workspaceId;
      return;
    }
    const order = PixelLayers ? PixelLayers.nextEditOrder() : 0;
    history.undo.push({ json:history.current, order, workspace:history.workspace, layers:history.leaving });
    history.leaving = null;
    history.workspace = workspaceId;
    PixelLayers?.discardRedo();
    if (history.undo.length > 80) history.undo.shift();
    // Bound the memory held by suspended canvases. Always retain the last switch.
    let bytes=0;
    for(let i=history.undo.length-1;i>=0;i--){
      bytes+=history.undo[i].layers?.bytes||0;
      if(bytes>96*1024*1024){history.undo.splice(0,i);break;}
    }
    history.current = now;
    history.redo = [];
    updateHistoryButtons();
  }

  function scheduleHistory() {
    if (history.restoring) return;
    clearTimeout(history.timer);
    history.timer = setTimeout(commitHistoryNow, 350);
  }

  function captureLayers() {
    if (!PixelLayers || !(usesPixelLayers || PixelLayers.canUndo() || PixelLayers.canRedo())) return null;
    return {...PixelLayers.captureWorkspace(), enabled:usesPixelLayers};
  }

  function snapshotCurrentSkinForUndo() {
    if (PixelLayers?.getFloatingTransform()) PixelLayers.commitFloatingTransform();
    commitHistoryNow();
    history.leaving = captureLayers();
    if(history.leaving) history.leaving.future = [];
  }

  function restoreHistory({json,workspace,layers}, sameWorkspace) {
    history.restoring = true;
    rawSkin = JSON.parse(json);
    if (!rawSkin.decorations) rawSkin.decorations = [];
    if (!rawSkin.regions) rawSkin.regions = [];
    if (!rawSkin.marks) rawSkin.marks = [];
    if (!rawSkin.shape) rawSkin.shape = { build: 'standard' };
    editingRegionIdx = -1;
    selectedDecoIdx = -1;
    editModeBanner.hidden = true;
    decoBanner.hidden = true;
    if (!sameWorkspace && layers) {
      workspaceId=workspace;
      usesPixelLayers=layers.enabled;
      pixelWorkspaceSkin=usesPixelLayers?'':json;
      PixelLayers.resumeWorkspace(layers);
    } else if (!sameWorkspace || !usesPixelLayers && !PixelLayers?.canRedo()) resetPixelWorkspace(workspace);
    history.workspace = workspaceId;
    syncSkin();
    syncPhotoSource();
    syncNameTagControlsFromSkin();
    syncDeskSignControlsFromSkin();
    syncEyeOpacityControlsFromSkin();
    history.restoring = false;
    updateHistoryButtons();
  }

  function navigateHistory(forward) {
    if (loadingPixelWorkspaces) return;
    commitHistoryNow();
    const from = forward ? history.redo : history.undo;
    const to = forward ? history.undo : history.redo;
    const next = from[from.length - 1];
    const paint = PixelLayers?.nextLayerEdit(forward);
    if (paint && (!next || (forward ? paint < next.order : paint > next.order))) {
      if (forward) PixelLayers.redo(); else PixelLayers.undo();
      syncSkin(true);
      showToast(forward ? '已重做画布操作' : '已撤销画布操作');
      return;
    }
    if (!next) return;
    from.pop();
    const sameWorkspace = next.workspace === workspaceId;
    to.push({json:history.current, order:next.order, workspace:history.workspace,
      layers:sameWorkspace?null:captureLayers()});
    history.current = next.json;
    restoreHistory(next, sameWorkspace);
    showToast(forward ? '已重做' : '已撤销');
  }

  function undo() { navigateHistory(false); }
  function redo() { navigateHistory(true); }

  document.getElementById('btn-undo').addEventListener('click', undo);
  document.getElementById('btn-redo').addEventListener('click', redo);

  // --- Top Bar & Export / Import ---
  skinNameInput.addEventListener('input', () => {
    rawSkin.name = skinNameInput.value.slice(0, 40);
    syncSkin(true);
  });

  if (skinAuthorInput) {
    skinAuthorInput.addEventListener('blur', () => { skinAuthorInput.value = rawSkin.author; });
    skinAuthorInput.addEventListener('input', () => {
      rawSkin.author = Spec.skinAuthor(skinAuthorInput.value);
      syncSkin(true);
    });
  }

  function sanitizeFileBaseName(rawName, fallback) {
    const cleaned = String(rawName || '')
      .replace(/[\x00-\x1f\\/:*?"<>|]/g, '_')
      .replace(/[. ]+$/g, '')
      .trim();
    return cleaned || fallback;
  }

  function buildExportObjectWithPreview() {
    return buildExportObject(Renderer.renderPreviewBase64(resolvedSkin, kbTheme, eyeTheme));
  }

  document.getElementById('btn-export').addEventListener('click', () => {
    if (loadingPixelWorkspaces) { showToast('请等图层载入并完成贴图调整。');return; }
    if (framingStep === 'landmarks' && document.getElementById('tab-photo').getClientRects().length) {
      showToast('请先点选两耳和下巴，或使用默认轮廓。');
      return;
    }
    const preReq = Spec.requiredAppVersion(rawSkin);
    if (preReq.webOnly.length) {
      showToast(`「${preReq.webOnly.join('、')}」仅供网页预览，请改用桌宠支持的造型。`);
      return;
    }
    const exportObj = buildExportObjectWithPreview();
    const check = Spec.validateRawSkin(exportObj);
    if (!check.ok) {
      showToast('导出失败：' + check.error);
      return;
    }
    const req = Spec.requiredAppVersion(exportObj);
    if (req.webOnly.length) {
      showToast(`「${req.webOnly.join('、')}」仅供网页预览，请改用桌宠支持的造型。`);
      return;
    }
    let blob = new Blob([JSON.stringify(exportObj)], { type: 'application/json;charset=utf-8' });
    if (blob.size > Spec.MAX_SKIN_BYTES) {
      // The preview is optional in Cat. Omit it before rejecting an otherwise valid skin.
      delete exportObj.preview;
      blob = new Blob([JSON.stringify(exportObj)], { type: 'application/json;charset=utf-8' });
    }
    if (blob.size > Spec.MAX_SKIN_BYTES) {
      showToast('导出失败：皮肤超过 2 MB，请缩小贴纸或减少图层内容。');
      return;
    }
    const safeName = sanitizeFileBaseName(exportObj.name, 'kurocat-skin');
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `${safeName}.kurocat`;
    document.body.appendChild(a);
    a.click();
    a.remove();
    setTimeout(() => URL.revokeObjectURL(url), 60000);
    showToast(`已导出 ${safeName}.kurocat，可直接导入 Cat 桌宠！`);
  });

  function upgradeLegacyNeckPendants(skin) {
    if (!skin || !Array.isArray(skin.decorations) || !skin.decorations.length) return;
    skin.decorations.forEach((d) => {
      if (!d || d.anchor !== 'neck' || d.pendant || !d.png) return;
      const info = Spec.pngInfo(d.png);
      if (!info) return;
      const is500 = info.width === 500 && info.height === 216;
      const is260 = info.width === 260 && info.height === 148;
      const is58 = info.width === 58 && info.height === 102;
      if (!is500 && !is260 && !is58) return;
      const img = new Image();
      img.onload = () => {
        try {
          const c = document.createElement('canvas');
          c.width = info.width;
          c.height = info.height;
          const ctx = c.getContext('2d', { willReadFrequently: true });
          ctx.drawImage(img, 0, 0);
          const data = ctx.getImageData(0, 0, info.width, info.height).data;
          const alphaAt = (x, y) => data[(y * info.width + x) * 4 + 3];
          const alphaRatio = (x0, y0, x1, y1, step) => {
            let total = 0, opaque = 0;
            for (let y = y0; y <= y1; y += step) {
              for (let x = x0; x <= x1; x += step) {
                total++;
                if (alphaAt(x, y) > 24) opaque++;
              }
            }
            return total ? opaque / total : 0;
          };
          let detected = null;
          if (is500) {
            if (alphaRatio(0, 0, 10, 10, 2) < 0.01 && alphaRatio(489, 0, 499, 10, 2) < 0.01 &&
                alphaRatio(0, 118, 115, 215, 6) < 0.01 && alphaRatio(385, 118, 499, 215, 6) < 0.01 &&
                alphaRatio(125, 20, 225, 82, 5) > 0.08 && alphaRatio(275, 20, 375, 82, 5) > 0.08 &&
                alphaRatio(155, 100, 345, 192, 6) > 0.18) {
              detected = { mode: 'collarSplit', splitY: 0.3889, slide: 6.4 };
            }
          } else if (is260) {
            let ringTopY = -1;
            for (let y = 6; y <= 36; y++) {
              if (alphaAt(130, y) > 120) { ringTopY = y; break; }
            }
            const probeY = ringTopY >= 0 ? Math.min(44, ringTopY + 4) : -1;
            const narrowRing = ringTopY >= 6 && ringTopY <= 34 && alphaAt(95, probeY) <= 24 && alphaAt(165, probeY) <= 24;
            if (alphaRatio(0, 0, 16, 16, 2) < 0.01 && alphaRatio(243, 0, 259, 16, 2) < 0.01 &&
                alphaRatio(18, 4, 42, 18, 3) < 0.02 && alphaRatio(218, 4, 242, 18, 3) < 0.02 &&
                alphaRatio(60, 56, 200, 118, 6) > 0.40 && narrowRing) {
              const hingeY = Math.round(Math.max(0.10, Math.min(0.30, (ringTopY + 14) / 148)) * 10000) / 10000;
              detected = { mode: 'topRing', hingeY, slide: 5.6 };
            }
          } else if (is58) {
            if (alphaRatio(0, 0, 10, 10, 2) < 0.01 && alphaRatio(47, 0, 57, 10, 2) < 0.01 &&
                alphaRatio(0, 86, 12, 101, 2) < 0.01 && alphaRatio(45, 86, 57, 101, 2) < 0.01 &&
                alphaRatio(23, 12, 35, 88, 4) > 0.65) {
              detected = { mode: 'topRing', hingeY: 0.16, slide: 5.6 };
            }
          }
          if (detected && rawSkin === skin && !d.pendant) {
            d.pendant = detected;
            syncSkin(true);
          }
        } catch (_) {}
      };
      img.src = d.png.startsWith('data:') ? d.png : `data:image/png;base64,${d.png}`;
    });
  }

  function loadSkin(parsed, badgeText, toastText) {
    vectorRequested = false;
    snapshotCurrentSkinForUndo();
    rawSkin = parsed;
    rawSkin.author = Spec.skinAuthor(rawSkin.author);
    if (Spec.photoLayer(rawSkin) && !/^#[0-9a-f]{6}00$/i.test(rawSkin.palette?.body||'')) {
      rawSkin._photoTemplateBody=true;
    }
    if (!rawSkin.regions) rawSkin.regions = [];
    if (!rawSkin.marks) rawSkin.marks = [];
    if (!rawSkin.decorations) rawSkin.decorations = [];
    if (!rawSkin.shape) rawSkin.shape = { build: 'standard' };
    Spec.migrateSkullToHead(rawSkin);
    editingRegionIdx = -1;
    selectedDecoIdx = -1;
    editModeBanner.hidden = true;
    decoBanner.hidden = true;
    if (stageCoatBadge && badgeText) stageCoatBadge.textContent = badgeText;
    resetPreviewEyeOverride();
    resetPixelWorkspace();
    syncSkin();
    syncPhotoSource();
    syncNameTagControlsFromSkin();
    syncDeskSignControlsFromSkin();
    syncEyeOpacityControlsFromSkin();
    commitHistoryNow();
    upgradeLegacyNeckPendants(rawSkin);
    if (toastText) showToast(toastText);
  }

  document.getElementById('import-kurocat-input').addEventListener('change', (e) => {
    const file = e.target.files && e.target.files[0];
    if (!file) return;
    const reader = new FileReader();
    reader.onload = () => {
      try {
        const parsed = JSON.parse(String(reader.result));
        const check = Spec.validateRawSkin(parsed);
        if (!check.ok) {
          showToast('导入失败：' + check.error);
          return;
        }
        loadSkin(parsed, '已导入皮肤', `已载入皮肤「${parsed.name}」`);
      } catch (err) {
        showToast('不是有效的 .kurocat JSON 文件');
      }
    };
    reader.readAsText(file, 'utf-8');
    e.target.value = '';
  });

  // Layered source project export / import (.kurocat-layers.json)
  const btnExportProject = document.getElementById('btn-export-project');
  if (btnExportProject && PixelLayers) {
    btnExportProject.addEventListener('click', () => {
      if (loadingPixelWorkspaces) { showToast('请等图层载入并完成贴图调整。');return; }
      preparePixelWorkspace();
      const proj = PixelLayers.serializeProject(skinForLayerProject());
      const blob = new Blob([JSON.stringify(proj)], { type: 'application/json;charset=utf-8' });
      const safeName = sanitizeFileBaseName(rawSkin.name, 'kurocat-project');
      const url = URL.createObjectURL(blob);
      const a = document.createElement('a');
      a.href = url;
      a.download = `${safeName}.kurocat-layers.json`;
      document.body.appendChild(a);
      a.click();
      a.remove();
      setTimeout(() => URL.revokeObjectURL(url), 60000);
      showToast(`已导出多层原稿 ${safeName}.kurocat-layers.json`);
    });
  }

  const importProjectInput = document.getElementById('import-project-input');
  if (importProjectInput && PixelLayers) {
    importProjectInput.addEventListener('change', (e) => {
      const file = e.target.files && e.target.files[0];
      if (!file) return;
      const reader = new FileReader();
      reader.onload = async () => {
        try {
          const parsed = JSON.parse(String(reader.result));
          if (!parsed || !parsed.parts) {
            showToast('导入失败：这不是有效的 .kurocat-layers.json 多层原稿文件');
            return;
          }
          await restoreLayerProject(parsed);
          syncSkin();
          commitHistoryNow();
          PixelLayers.scheduleSave();
          showToast(`已导入多层原稿「${rawSkin.name || '皮肤工程'}」（保留全部分层与蒙版）`);
        } catch (_) {
          showToast('导入多层原稿失败：文件解析出错');
        }
      };
      reader.readAsText(file, 'utf-8');
      e.target.value = '';
    });
  }

  document.getElementById('btn-snapshot').addEventListener('click', () => {
    try {
      const off = document.createElement('canvas');
      off.width = catCanvas.width || 720;
      off.height = catCanvas.height || 640;
      const octx = off.getContext('2d');
      const activeSkin = penPreviewSkin || resolvedSkin;
      Renderer.drawScene(octx, activeSkin, animState, { kbTheme, eyeTheme, overrideSkinIris, whiteOutline: showWhiteOutline });
      const dataUrl = off.toDataURL('image/png');
      const link = document.createElement('a');
      link.download = `${sanitizeFileBaseName(rawSkin.name, 'kurocat')}-preview.png`;
      link.href = dataUrl;
      document.body.appendChild(link);
      link.click();
      link.remove();
      showToast('已保存当前高清预览图 PNG');
    } catch (_) {
      showToast('当前造型在本地文件模式下受浏览器限制，无法导出截图');
    }
  });

  // --- Tabs (scoped to #drawer-more so #tab-decorations stays active) ---
  document.querySelectorAll('#drawer-more .tab-btn').forEach((btn) => {
    btn.addEventListener('click', () => {
      switchTab(btn.dataset.tab);
    });
  });

  // --- Stage Controls ---
  document.querySelectorAll('.backdrop-pills .chip').forEach((btn) => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('.backdrop-pills .chip').forEach((b) => b.classList.toggle('active', b === btn));
      canvasFrame.className = `canvas-frame bg-${btn.dataset.bg}`;
    });
  });

  document.getElementById('keyboard-theme-select').addEventListener('change', (e) => {
    kbTheme = e.target.value;
    renderTurnCheck();
  });

  document.getElementById('eye-theme-select').addEventListener('change', (e) => {
    const val = e.target.value;
    if (val === 'skin') {
      overrideSkinIris = false;
    } else {
      eyeTheme = val;
      overrideSkinIris = true;
    }
    renderTurnCheck();
    if (window.KuroExplodedStudio && typeof window.KuroExplodedStudio.onSkinSynced === 'function') {
      window.KuroExplodedStudio.onSkinSynced();
    }
  });

  const photoIrisSlider = document.getElementById('photo-iris-transparency');
  const photoPupilSlider = document.getElementById('photo-pupil-transparency');
  const btnPhotoEyesClear = document.getElementById('btn-photo-eyes-clear');
  const btnPhotoEyesReset = document.getElementById('btn-photo-eyes-reset');
  if (photoIrisSlider) {
    photoIrisSlider.addEventListener('input', () => {
      const pct = Spec.clamp(Number(photoIrisSlider.value) || 0, 0, 100);
      setEyeOpacity('irisOpacity', 1 - pct / 100, true);
    });
  }
  if (photoPupilSlider) {
    photoPupilSlider.addEventListener('input', () => {
      const pct = Spec.clamp(Number(photoPupilSlider.value) || 0, 0, 100);
      setEyeOpacity('pupilOpacity', 1 - pct / 100, true);
    });
  }
  if (btnPhotoEyesClear) {
    btnPhotoEyesClear.addEventListener('click', () => {
      setEyeOpacity('irisOpacity', 0);
      setEyeOpacity('pupilOpacity', 0);
      showToast('已将默认眼睛与黑色瞳孔调成 100% 透明');
    });
  }
  if (btnPhotoEyesReset) {
    btnPhotoEyesReset.addEventListener('click', () => {
      setEyeOpacity('irisOpacity', 1);
      setEyeOpacity('pupilOpacity', 1);
      showToast('已恢复默认不透明眼睛与瞳孔');
    });
  }

  function enterRegionEdit() {}
  function exitRegionEdit() {}

  document.getElementById('btn-exit-deco-edit').addEventListener('click', () => {
    selectedDecoIdx = -1;
    decoBanner.hidden = true;
    renderDecorationsUI();
  });

  decoRemoveButton.addEventListener('click', () => {
    removeDecoration(selectedDecoIdx);
    catCanvas.focus({ preventScroll: true });
  });

  function pointInPolygon(pt, poly) {
    let inside = false;
    for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
      const xi = poly[i].x, yi = poly[i].y;
      const xj = poly[j].x, yj = poly[j].y;
      const intersect = ((yi > pt.y) !== (yj > pt.y)) &&
        (pt.x < ((xj - xi) * (pt.y - yi)) / ((yj - yi) || 1e-9) + xi);
      if (intersect) inside = !inside;
    }
    return inside;
  }

  function hitTestRegion(pos) {
    const regs = resolvedSkin.regions || [];
    const T = lastRenderTransforms;
    for (let i = regs.length - 1; i >= 0; i--) {
      if (!rawSkin.regions[i] || !regs[i].flat || regs[i].flat.length < 3) continue;
      const space = regs[i].space;
      const poly = regs[i].flat.map((pt) =>
        Renderer.mapPointToCanvas(pt, space, resolvedSkin, T.seatX, T.seatY, T.headCenter, animState)
      );
      if (pointInPolygon(pos, poly)) return i;
    }
    return -1;
  }

  function isWorkshopVisible() {
    const view = document.getElementById('workshop-view');
    const playModal = document.getElementById('play-modal');
    if (view && view.hidden) return false;
    if (playModal && !playModal.hidden) return false;
    return true;
  }

  function setCatDragClasses(active) {
    canvasFrame.classList.toggle('is-dragging-cat', active);
    if (stageCard) stageCard.classList.toggle('is-dragging-cat', active);
    if (stageColumn) stageColumn.classList.toggle('is-dragging-cat', active);
    catCanvas.classList.toggle('cat-dragging', active);
  }

  function hitTestDecoration(pos, deco) {
    const T = lastRenderTransforms;
    const g = Renderer.getDecorationOverlayGeometry(deco, resolvedSkin, T.seatX, T.seatY, T.headCenter, animState, T.decoAnchors);
    if (g.hidden) return false;
    const dx = pos.x - g.center.x, dy = pos.y - g.center.y;
    const c = Math.cos(-g.rot), s = Math.sin(-g.rot);
    const lx = dx * c - dy * s;
    const ly = dx * s + dy * c;
    return Math.abs(lx) <= g.hw + 4 && Math.abs(ly) <= g.hh + 4;
  }

  // --- Interactive Cat Canvas (Mouse Tracking + Click Typing + Region Handle Dragging) ---
  function getCanvasLogicalPos(evt) {
    const rect = catCanvas.getBoundingClientRect();
    return {
      x: ((evt.clientX - rect.left) / rect.width) * 360,
      y: ((evt.clientY - rect.top) / rect.height) * 320
    };
  }

  catCanvas.addEventListener('contextmenu', (e) => {
    if (!pen && editingRegionIdx < 0 && !draggingDeco) {
      e.preventDefault();
    }
  });

  catCanvas.addEventListener('pointerdown', (e) => {
    const pos = getCanvasLogicalPos(e);
    live.lastActivity = performance.now();
    if (window.KuroExplodedStudio && window.KuroExplodedStudio.handleLiveCanvasPointerDown(pos, lastRenderTransforms, animState)) {
      catCanvas.setPointerCapture(e.pointerId);
      return;
    }
    if (pen) {
      penPointerDown(e, pos);
      return;
    }
    if (editingRegionIdx >= 0 && rawSkin.regions[editingRegionIdx]) {
      const reg = rawSkin.regions[editingRegionIdx];
      const map = (pt) => Renderer.mapPointToCanvas(
        pt, reg.space, resolvedSkin,
        lastRenderTransforms.seatX, lastRenderTransforms.seatY,
        lastRenderTransforms.headCenter, animState
      );
      for (let i = 0; i < reg.anchors.length; i++) {
        const a = reg.anchors[i];
        const pMain = map(a);
        if (Math.hypot(pos.x - pMain.x, pos.y - pMain.y) < 10) {
          draggingHandle = { anchorIdx: i, kind: 'main' };
          catCanvas.setPointerCapture(e.pointerId);
          return;
        }
        const pIn = map({ x: a.inX !== undefined ? a.inX : a.x, y: a.inY !== undefined ? a.inY : a.y });
        if (Math.hypot(pos.x - pIn.x, pos.y - pIn.y) < 8) {
          draggingHandle = { anchorIdx: i, kind: 'in' };
          catCanvas.setPointerCapture(e.pointerId);
          return;
        }
        const pOut = map({ x: a.outX !== undefined ? a.outX : a.x, y: a.outY !== undefined ? a.outY : a.y });
        if (Math.hypot(pos.x - pOut.x, pos.y - pOut.y) < 8) {
          draggingHandle = { anchorIdx: i, kind: 'out' };
          catCanvas.setPointerCapture(e.pointerId);
          return;
        }
      }
      // Clicking another pattern region switches editing to it; clicking empty space confirms & exits editing!
      const hitReg = hitTestRegion(pos);
      if (hitReg >= 0 && hitReg !== editingRegionIdx) {
        enterRegionEdit(hitReg);
      } else if (hitReg < 0) {
        exitRegionEdit();
      }
      return;
    }

    // Decoration direct canvas manipulation (handles + body drag when selected or on Decorations tab)
    const decos = resolvedSkin.decorations || [];
    if (selectedDecoIdx >= 0 && decos[selectedDecoIdx] && rawSkin.decorations[selectedDecoIdx]) {
      const T = lastRenderTransforms;
      const g = Renderer.getDecorationOverlayGeometry(decos[selectedDecoIdx], resolvedSkin, T.seatX, T.seatY, T.headCenter, animState, T.decoAnchors);
      const rawD = rawSkin.decorations[selectedDecoIdx];
      if (!g.hidden && Math.hypot(pos.x - g.rotateHandle.x, pos.y - g.rotateHandle.y) < 10) {
        draggingDeco = {
          mode: 'rotate',
          center: g.center,
          origRot: rawD.rotation || 0,
          startAngle: Math.atan2(pos.y - g.center.y, pos.x - g.center.x)
        };
        catCanvas.setPointerCapture(e.pointerId);
        return;
      }
      if (!g.hidden && Math.hypot(pos.x - g.scaleHandle.x, pos.y - g.scaleHandle.y) < 10) {
        draggingDeco = {
          mode: 'scale',
          center: g.center,
          origScale: rawD.scale || 1,
          startDist: Math.max(8, Math.hypot(pos.x - g.center.x, pos.y - g.center.y))
        };
        catCanvas.setPointerCapture(e.pointerId);
        return;
      }
      if (hitTestDecoration(pos, decos[selectedDecoIdx])) {
        draggingDeco = {
          mode: 'move',
          startPos: pos,
          origOffsetX: rawD.offsetX || 0,
          origOffsetY: rawD.offsetY || 0,
          baseRot: g.baseRot || 0,
          offsetScaleX: g.offsetScaleX || 1,
          offsetScaleY: g.offsetScaleY || 1
        };
        catCanvas.setPointerCapture(e.pointerId);
        return;
      }
      // Clicking outside the selected decoration confirms & exits decoration fine-tuning
      selectedDecoIdx = -1;
      decoBanner.hidden = true;
      renderDecorationsUI();
    }

    const decoTabEl = document.getElementById('tab-decorations');
    const onDecoTab = decoTabEl && decoTabEl.classList.contains('active');
    if (onDecoTab) {
      const T = lastRenderTransforms;
      const layerGroups = [['desk'], ['face', 'headTop'], ['neck'], ['tailTip']];
      for (const group of layerGroups) {
        for (let i = decos.length - 1; i >= 0; i--) {
          if (!group.includes(decos[i].anchor)) continue;
          if (hitTestDecoration(pos, decos[i]) && rawSkin.decorations[i]) {
            selectedDecoIdx = i;
            decoBanner.hidden = false;
            const rawD = rawSkin.decorations[i];
            const g = Renderer.getDecorationOverlayGeometry(decos[i], resolvedSkin, T.seatX, T.seatY, T.headCenter, animState, T.decoAnchors);
            draggingDeco = {
              mode: 'move',
              startPos: pos,
              origOffsetX: rawD.offsetX || 0,
              origOffsetY: rawD.offsetY || 0,
              baseRot: g.baseRot || 0,
              offsetScaleX: g.offsetScaleX || 1,
              offsetScaleY: g.offsetScaleY || 1
            };
            renderDecorationsUI();
            catCanvas.setPointerCapture(e.pointerId);
            return;
          }
        }
      }
    }

    const activeSkinNow = penPreviewSkin || resolvedSkin;
    const zone = Renderer.hitTestCat(pos, activeSkinNow, animState);

    // Right click -> RMB mouse click preview
    if (e.button === 2) {
      Renderer.triggerMouseClick(animState, activeSkinNow, true);
      live.lastMouseClickTime = performance.now();
      return;
    }

    if (zone === 'mouse') {
      Renderer.triggerMouseClick(animState, activeSkinNow, false);
      live.lastMouseClickTime = performance.now();
      return;
    }

    if (zone === 'keyboard') {
      const cap = Renderer.findNearestKeycap(pos, activeSkinNow);
      Renderer.triggerKeyTap(animState, activeSkinNow, cap);
      live.lastKeyTime = performance.now();
      catCanvas.focus({ preventScroll: true });
      return;
    }

    if (zone === 'head' || zone === 'body') {
      live.draggingCat = {
        pointerId: e.pointerId,
        startClientX: e.clientX,
        startClientY: e.clientY,
        lastClientX: e.clientX,
        lastClientY: e.clientY,
        lastTime: performance.now(),
        downTime: performance.now(),
        engaged: false,
        startZone: zone
      };
      catCanvas.setPointerCapture(e.pointerId);
      catCanvas.focus({ preventScroll: true });
      return;
    }

    // Clicking empty background focuses canvas for easy keyboard testing
    catCanvas.focus({ preventScroll: true });
  });

  catCanvas.addEventListener('pointermove', (e) => {
    const pos = getCanvasLogicalPos(e);
    if (window.KuroExplodedStudio && window.KuroExplodedStudio.isSkeletonMode()) {
      const hitSkel = window.KuroExplodedStudio.handleLiveCanvasPointerMove(pos, lastRenderTransforms, animState);
      catCanvas.style.cursor = hitSkel ? 'grab' : 'default';
      return;
    }
    if (pen) {
      penPointerMove(pos);
      return;
    }
    if (draggingHandle && editingRegionIdx >= 0 && rawSkin.regions[editingRegionIdx]) {
      const reg = rawSkin.regions[editingRegionIdx];
      const a = reg.anchors[draggingHandle.anchorIdx];
      const sp = Renderer.mapCanvasToSpace(
        pos, reg.space, resolvedSkin,
        lastRenderTransforms.seatX, lastRenderTransforms.seatY,
        lastRenderTransforms.headCenter, animState
      );
      if (draggingHandle.kind === 'main') {
        const dx = sp.x - a.x, dy = sp.y - a.y;
        a.x = Spec.round2(Spec.clamp(sp.x, -400, 400));
        a.y = Spec.round2(Spec.clamp(sp.y, -400, 400));
        if (a.inX !== undefined) { a.inX = Spec.round2(a.inX + dx); a.inY = Spec.round2(a.inY + dy); }
        if (a.outX !== undefined) { a.outX = Spec.round2(a.outX + dx); a.outY = Spec.round2(a.outY + dy); }
      } else if (draggingHandle.kind === 'in') {
        a.inX = Spec.round2(Spec.clamp(sp.x, -400, 400));
        a.inY = Spec.round2(Spec.clamp(sp.y, -400, 400));
      } else if (draggingHandle.kind === 'out') {
        a.outX = Spec.round2(Spec.clamp(sp.x, -400, 400));
        a.outY = Spec.round2(Spec.clamp(sp.y, -400, 400));
      }
      if (reg._twin) {
        const twin = rawSkin.regions.find((o) => o !== reg && o._twin === reg._twin);
        if (twin) twin.anchors = Spec.mirrorRegion(reg).anchors;
      }
      resolvedSkin = Spec.resolveSkin(rawSkin);
      return;
    }

    if (draggingDeco && selectedDecoIdx >= 0 && rawSkin.decorations[selectedDecoIdx]) {
      const rawD = rawSkin.decorations[selectedDecoIdx];
      if (draggingDeco.mode === 'move') {
        const sdx = pos.x - draggingDeco.startPos.x;
        const sdy = pos.y - draggingDeco.startPos.y;
        const c = Math.cos(-(draggingDeco.baseRot || 0));
        const s = Math.sin(-(draggingDeco.baseRot || 0));
        const ldx = sdx * c - sdy * s;
        const ldy = sdx * s + sdy * c;
        const osx = Math.max(0.2, draggingDeco.offsetScaleX || 1);
        const osy = Math.max(0.2, draggingDeco.offsetScaleY || 1);
        const bounds = Spec.decorationBounds(rawD.anchor);
        rawD.offsetX = Spec.round2(Spec.clamp(draggingDeco.origOffsetX + ldx / osx, bounds.minX, bounds.maxX));
        rawD.offsetY = Spec.round2(Spec.clamp(draggingDeco.origOffsetY + ldy / osy, bounds.minY, bounds.maxY));
      } else if (draggingDeco.mode === 'scale') {
        const curDist = Math.max(4, Math.hypot(pos.x - draggingDeco.center.x, pos.y - draggingDeco.center.y));
        const desk = rawD.anchor === 'desk';
        rawD.scale = Spec.round2(Spec.clamp(draggingDeco.origScale * (curDist / draggingDeco.startDist), desk ? 0.05 : 0.15, desk ? 4 : 3));
      } else if (draggingDeco.mode === 'rotate') {
        const ang = Math.atan2(pos.y - draggingDeco.center.y, pos.x - draggingDeco.center.x);
        let deg = draggingDeco.origRot + ((ang - draggingDeco.startAngle) * 180) / Math.PI;
        while (deg > 180) deg -= 360;
        while (deg < -180) deg += 360;
        rawD.rotation = Math.round(Spec.clamp(deg, -180, 180));
      }
      resolvedSkin = Spec.resolveSkin(rawSkin);
      updateDecoInspectorValues();
      return;
    }

    if (live.draggingCat) {
      const now = performance.now();
      const totalDist = Math.hypot(e.clientX - live.draggingCat.startClientX, e.clientY - live.draggingCat.startClientY);
      if (!live.draggingCat.engaged && totalDist > 5) {
        live.draggingCat.engaged = true;
        setCatDragClasses(true);
      }
      if (live.draggingCat.engaged) {
        const dx = e.clientX - live.draggingCat.lastClientX;
        const dy = e.clientY - live.draggingCat.lastClientY;
        const dtMs = Math.max(8, now - live.draggingCat.lastTime);
        const vx = (dx / dtMs) * 1000;
        const vy = (dy / dtMs) * 1000;
        if (isFloatingPetMode()) {
          if (typeof petLayout.x !== 'number' || typeof petLayout.y !== 'number') {
            const r = stageColumn.getBoundingClientRect();
            petLayout.x = r.left;
            petLayout.y = r.top;
          }
          petLayout.x += dx;
          petLayout.y += dy;
          applyFloatingPetLayout();
        } else {
          live.dragOffsetX = e.clientX - live.draggingCat.startClientX;
          live.dragOffsetY = e.clientY - live.draggingCat.startClientY;
        }
        animState.dragSwingTarget = Spec.clamp(-vx * 0.00052, -0.92, 0.92);
        animState.dragSwingYTarget = Spec.clamp(-vy * 0.00046, -0.78, 0.78);
      }
      live.draggingCat.lastClientX = e.clientX;
      live.draggingCat.lastClientY = e.clientY;
      live.draggingCat.lastTime = now;
      live.lastActivity = now;
      return;
    }

    // Hover interactions inside the canvas (petting head/body, tail brush flick, mini-mouse wiggle, grab cursor)
    if (editingRegionIdx < 0) {
      const activeSkinNow = penPreviewSkin || resolvedSkin;
      const zone = Renderer.hitTestCat(pos, activeSkinNow, animState);
      catCanvas.classList.toggle('cat-grabbable', zone === 'head' || zone === 'body');
      const now = performance.now();
      const moveDist = live.lastClientTime ? Math.hypot(e.clientX - live.lastClientX, e.clientY - live.lastClientY) : 0;
      if (moveDist > 0.8 && moveDist < 65) {
        if (zone === 'head') {
          live.petHead = Math.min(1, live.petHead + moveDist * 0.015);
          live.lastActivity = now;
        } else if (zone === 'body') {
          live.petBody = Math.min(0.9, live.petBody + moveDist * 0.012);
          live.lastActivity = now;
        } else if (zone === 'mouse') {
          animState.mouseOffsetX = Spec.clamp((pos.x - Renderer.MOUSE_BASE.x) * 0.25, -5, 5);
          animState.mouseOffsetY = Spec.clamp((pos.y - Renderer.MOUSE_BASE.y) * 0.25, -4, 4);
        } else if (Renderer.updateTailHover) {
          Renderer.updateTailHover(animState, activeSkinNow, pos);
        }
      }
    } else {
      catCanvas.classList.remove('cat-grabbable');
    }
  });

  function finishCatDrag() {
    const dc = live.draggingCat;
    if (!dc) return;
    live.draggingCat = null;
    if (dc.engaged) {
      if (isFloatingPetMode()) savePetLayout();
    } else {
      if (dc.startZone === 'head') {
        animState.earTwitch = 1.6;
        animState.bodySquash = 0.94;
        live.petHead = Math.min(1, live.petHead + 0.55);
      } else if (dc.startZone === 'body') {
        animState.bodySquash = 0.95;
        live.petBody = Math.min(0.85, live.petBody + 0.5);
      }
    }
  }

  catCanvas.addEventListener('pointerup', () => {
    if (window.KuroExplodedStudio && window.KuroExplodedStudio.handleLiveCanvasPointerUp()) {
      return;
    }
    if (pen) {
      if (pen.mode === 'brushFill' || pen.mode === 'brushStroke') {
        finishFreehandStroke();
        return;
      }
      pen.drag = null;
      updatePenPreview();
      return;
    }
    if (draggingHandle) {
      draggingHandle = null;
      syncSkin(true);
    }
    if (draggingDeco) {
      draggingDeco = null;
      syncSkin(true);
      commitHistoryNow();
    }
    if (live.draggingCat) {
      finishCatDrag();
    }
  });

  catCanvas.addEventListener('pointercancel', () => {
    if (draggingDeco) {
      const d = rawSkin.decorations[selectedDecoIdx];
      if (d) {
        if (draggingDeco.mode === 'move') {
          d.offsetX = draggingDeco.origOffsetX;
          d.offsetY = draggingDeco.origOffsetY;
        } else if (draggingDeco.mode === 'rotate') d.rotation = draggingDeco.origRot;
        else if (draggingDeco.mode === 'scale') d.scale = draggingDeco.origScale;
      }
      draggingDeco = null;
      syncSkin(true);
    }
    if (live.draggingCat) {
      live.draggingCat = null;
    }
  });

  catCanvas.addEventListener('pointerleave', () => {
    catCanvas.classList.remove('cat-grabbable');
    if (pen && !pen.drag) {
      pen.hover = null;
      pen.closeHint = false;
      updatePenPreview();
    }
  });

  // Track cursor across the entire webpage so the cat follows your mouse & detects rapid hunting shakes!
  window.addEventListener('pointermove', (e) => {
    if (!isWorkshopVisible()) return;
    const now = performance.now();
    if (live.lastClientTime > 0) {
      const dtSec = Math.max(0.008, (now - live.lastClientTime) / 1000);
      const speed = Math.hypot(e.clientX - live.lastClientX, e.clientY - live.lastClientY) / dtSec;
      if (speed > 1750 && !live.draggingCat && !pen && editingRegionIdx < 0 && !draggingDeco && live.petHead < 0.25) {
        live.huntEnergy = Math.min(1.0, live.huntEnergy + Math.min(0.35, (speed - 1750) / 3600));
        live.lastActivity = now;
      }
    }
    live.lastClientX = e.clientX;
    live.lastClientY = e.clientY;
    live.lastClientTime = now;

    if (pen || editingRegionIdx >= 0 || draggingDeco || (live.draggingCat && live.draggingCat.engaged)) return;
    const rect = catCanvas.getBoundingClientRect();
    if (rect.width <= 0 || rect.height <= 0) return;
    const lx = ((e.clientX - rect.left) / rect.width) * 360;
    const ly = ((e.clientY - rect.top) / rect.height) * 320;
    pointerTarget.active = true;
    pointerTarget.yaw = Spec.clamp((lx - 184) / 210, -1, 1);
    pointerTarget.pitch = Spec.clamp((ly - 130) / 190, -1, 1);
    pointerTarget.gazeX = Spec.clamp((lx - 184) / 150, -1, 1);
    pointerTarget.gazeY = Spec.clamp((ly - 130) / 150, -1, 1);
    if (lx >= -30 && lx <= 390 && ly >= -30 && ly <= 350) {
      live.lastActivity = now;
    }
  });

  // --- Pen Tool (钢笔画分区) ---
  // 「分割线」: draw an open curve across a part, then click the side to fill (Spec.pickSplitSide turns that
  // side into an ordinary closed region). 「闭合色块」: draw the outline and click the first anchor to close.
  // Click = corner anchor; press and drag = smooth anchor with mirrored handles. The head and tail hold still
  // while the pen is on so anchors land where they are clicked.
  function startPen() {}
  function exitPen() {}
  function renderPenSwatches() {}
  function penPointerDown() {}
  function penPointerMove() {}
  function finishFreehandStroke() {}
  function updatePenPreview() {}

  function isEditableElement(el) {
    if (!el) return false;
    if (el.isContentEditable) return true;
    const tag = el.tagName;
    if (tag === 'TEXTAREA' || tag === 'SELECT') return true;
    if (tag === 'INPUT' && el.type !== 'color' && el.type !== 'range' && el.type !== 'checkbox' && el.type !== 'button') return true;
    return false;
  }

  document.addEventListener('keydown', (e) => {
    const typingInField = isEditableElement(e.target);
    if ((e.ctrlKey || e.metaKey) && !e.altKey && (e.key === 'z' || e.key === 'Z' || e.key === 'y' || e.key === 'Y')) {
      if (typingInField) return;
      e.preventDefault();
      if (e.key === 'y' || e.key === 'Y' || e.shiftKey) redo(); else undo();
      return;
    }
    if (pen && !typingInField) {
      if (e.key === 'Escape') {
        e.preventDefault();
        exitPen();
      } else if (e.key === 'Enter') {
        e.preventDefault();
        finishPen();
      } else if (e.key === 'Backspace' || e.key === 'Delete') {
        e.preventDefault();
        penBack();
      }
      return;
    }
    if (editingRegionIdx >= 0 && !typingInField && (e.key === 'Escape' || e.key === 'Enter')) {
      e.preventDefault();
      exitRegionEdit();
      return;
    }
    // Live keyboard typing preview directly inside the Workshop page!
    if (typingInField || !isWorkshopVisible() || editingRegionIdx >= 0 || draggingDeco) return;
    if ((e.ctrlKey || e.metaKey || e.altKey) && !['ControlLeft', 'ControlRight', 'MetaLeft', 'MetaRight', 'AltLeft', 'AltRight'].includes(e.code)) {
      return;
    }
    if ((e.key === 'Delete' || e.key === 'Backspace') && selectedDecoIdx >= 0 &&
        !e.defaultPrevented && !e.isComposing && !document.querySelector('.modal-backdrop:not([hidden])')) {
      const partSelection = window.KuroExplodedStudio?.getMode() === 'part' && PixelLayers?.getFloatingTransform();
      if (!partSelection) {
        e.preventDefault();
        removeDecoration(selectedDecoIdx);
        return;
      }
    }
    if (document.activeElement === catCanvas && rawSkin.decorations?.[selectedDecoIdx]?.anchor === 'desk') {
      const delta = {ArrowLeft:[-1,0], ArrowRight:[1,0], ArrowUp:[0,-1], ArrowDown:[0,1]}[e.key];
      if (delta && !e.defaultPrevented) {
        e.preventDefault();
        const d = rawSkin.decorations[selectedDecoIdx], bounds = Spec.decorationBounds('desk');
        const step = e.shiftKey ? 8 : 1;
        d.offsetX = Spec.clamp((d.offsetX || 0) + delta[0]*step, bounds.minX, bounds.maxX);
        d.offsetY = Spec.clamp((d.offsetY || 0) + delta[1]*step, bounds.minY, bounds.maxY);
        syncSkin(true);
        return;
      }
    }
    if (document.activeElement === catCanvas && (e.code === 'Space' || e.code.startsWith('Arrow'))) {
      e.preventDefault();
    }
    const now = performance.now();
    live.lastActivity = now;
    live.lastKeyTime = now;
    if (!e.repeat) {
      const activeSkin = penPreviewSkin || resolvedSkin;
      const cap = Renderer.mapKeyboardEventToCap(e);
      pressedKeyCaps.set(e.code, cap);
      Renderer.triggerKeyTap(animState, activeSkin, cap);
    }
  });

  document.addEventListener('keyup', (e) => {
    pressedKeyCaps.delete(e.code);
  });

  window.addEventListener('blur', () => {
    pressedKeyCaps.clear();
    if (live.draggingCat) {
      live.draggingCat = null;
    }
  });

  function triggerRandomKeyTap() {
    const activeSkin = penPreviewSkin || resolvedSkin;
    const isDouniTyping = activeSkin && (activeSkin.typingStyle === 'douni' || activeSkin.renderStyle === 'douni');
    Renderer.triggerKeyTap(animState, activeSkin);
    if (!isDouniTyping) {
      setTimeout(() => {
        if (currentPose !== 'typing') {
          animState.leftPawActive = false;
          animState.rightPawActive = false;
        }
      }, 220);
    }
  }

  // --- Photo Upload, Framing, Eyedropper & Analysis ---
  function framingTip() {
    if (framingStep === 'landmarks') return landmarkSteps[marksToPlace.length];
    if (fittingPhoto()) return '';
    return '选择照片后可调整轮廓';
  }

  function setFramingStep(step) {
    framingStep = step;
    const tip = document.getElementById('photo-overlay-tip');
    tip.textContent = framingTip();
    tip.classList.toggle('prompt', step === 'landmarks');
    photoCanvas.classList.toggle('pick-face', step === 'landmarks');
    document.getElementById('btn-skip-face').hidden = step !== 'landmarks';
    if (step === 'landmarks') {
      invalidateCoat();
      document.getElementById('photo-controls').hidden = true;
      document.getElementById('photo-level').hidden = true;
    }
  }

  function drawPhotoWorkspace() {
    if (!photoImg) return;
    const cw = photoCanvas.width, ch = photoCanvas.height;
    photoCtx.clearRect(0, 0, cw, ch);

    const iw = (photoImg.naturalWidth||photoImg.width), ih = (photoImg.naturalHeight||photoImg.height);
    let scale = Math.min(cw / iw, ch / ih);
    let cx = .5, cy = .5;
    if (fittingPhoto() && focusBounds) {
      const b = focusBounds;
      const fit = Math.min(cw / (iw * Math.max(.02,b.right-b.left) * 1.45),
                           ch / (ih * Math.max(.02,b.bottom-b.top) * 1.45));
      if (fit > scale) {
        scale = Math.min(fit, scale * 8);
        cx = (b.left + b.right) / 2; cy = (b.top + b.bottom) / 2;
      }
    }
    const dw = iw * scale, dh = ih * scale;
    const ox = dw <= cw ? (cw-dw)/2 : Spec.clamp(cw/2-cx*dw,cw-dw,0);
    const oy = dh <= ch ? (ch-dh)/2 : Spec.clamp(ch/2-cy*dh,ch-dh,0);

    photoCtx.fillStyle = '#231E1A';
    photoCtx.fillRect(0, 0, cw, ch);
    photoCtx.drawImage(photoImg, ox, oy, dw, dh);
    fitTools.hidden = !fittingPhoto();
    if (fittingPhoto()) {
      photoCanvas._layout = {ox, oy, dw, dh};
      window.KuroPhotoFit.display(photoCtx,photoGuide,photoCanvas._layout,withBody(),activeGuide);
      document.getElementById('photo-fit-help').textContent = smartMode()&&coverage.value==='chest'
        ? '青色上两点放在两肩，下两点放在胸口可见的下沿。'
        : withBody()
        ? '蓝圈对准双眼，十字对准鼻尖，四个青色点对准肩膀和前爪。'
        : '蓝圈对准双眼，十字对准鼻尖，橙色点贴合耳朵和脸颊。';
      return;
    }

    if (framingStep === 'landmarks') {
      photoCanvas._layout={ox,oy,dw,dh};
      photoCtx.fillStyle='#ffad58';photoCtx.strokeStyle='#32271e';
      for(const p of marksToPlace){photoCtx.beginPath();photoCtx.arc(ox+p.x*dw,oy+p.y*dh,4,0,2*Math.PI);photoCtx.fill();photoCtx.stroke();}
      return;
    }
  }

  const levelSlider = document.getElementById('photo-angle');
  function setLevel(value) {
    levelSlider.value = String(Math.round(value * 2) / 2);
    photoOpts.levelAngle = Number(levelSlider.value);
    document.getElementById('photo-angle-value').textContent = photoOpts.levelAngle + '°';
  }

  function runPhotoAnalysis(silent) {
    if (!fittingPhoto()) return;
    const usePhotoFace = photoOpts.photoRenderMode !== 'vector';
    invalidateCoat();
    // Choosing a vector style or adjusting its handles is a preview choice.
    // Only an explicit Generate may replace the user's existing body.
    if (!usePhotoFace && !vectorRequested) {
      document.getElementById('photo-controls').hidden = false;
      document.getElementById('photo-summary-box').textContent = '点击下方生成按钮，将整只猫替换为毛色插画。';
      return;
    }
    const baseName = photoFilename.replace(/\.[^.]+$/, '').slice(0, 24) || '照片小猫';
    const result = Analyzer.analyzeFittedPhoto(photoImg, photoGuide, fullBodyInput.checked, {
      ...photoOpts, photoRenderMode:usePhotoFace?'photoFace':'vector', name:baseName
    });
    if (usePhotoFace) {
      const previous = Spec.photoLayer(rawSkin);
      const accessories = (rawSkin.decorations || []).filter(d => d !== previous && !d.photoHead);
      if (accessories.length >= 8) {
        showToast('配饰已满，请先取下一件配饰给照片头留出位置。');
        return;
      }
      if (resolvedSkin.renderStyle !== 'standard') {
        showToast('当前特殊造型有独立骨架，请先选择普通猫咪模板。');
        return;
      }
      // A portrait occupies only the face slot. Keep the active layer stack and the
      // original head art so removing the photo also restores the original face.
      rawSkin.formatVersion = 2;
      const portrait=result.spec.decorations[0];
      // Replacing just the face on a re-imported full cat leaves its fur bound.
      if(previous?.photoHead?.coat && rawSkin.partTextures?.body)portrait.photoHead.coat=true;
      // Re-fitting landmarks or re-projecting the same original must not drop the side
      // references. Never attach another animal's samples to a new upload.
      if(lastPortrait && lastPortrait.original===originalPhoto?.img && lastPortrait.png===previous?.png){
        for(const k of ['snout','flat','views','profiles']){
          if(previous.photoHead?.[k]!=null)portrait.photoHead[k]=previous.photoHead[k];
        }
      }
      lastPortrait={source:photoImg,original:originalPhoto?.img,png:portrait.png,project:result.project,angle:photoOpts.levelAngle,
        angles:new Map([[portrait.png,photoOpts.levelAngle]])};
      Renderer.cachePortrait(portrait.png,result.face);
      rawSkin.decorations = [portrait, ...accessories];
      rawSkin._photoTemplateBody = true;
    } else {
      const next = result.spec;
      next.author = rawSkin.author;
      next.decorations = (rawSkin.decorations || []).filter(d => d !== Spec.photoLayer(rawSkin) && !d.photoHead);
      if (previousPhotoMode === 'vector') {
        next.partTextureOptions = {...rawSkin.partTextureOptions};
      }
      snapshotCurrentSkinForUndo();
      rawSkin = next;
      resetPixelWorkspace();
    }
    previousPhotoMode = photoOpts.photoRenderMode;
    editingRegionIdx = -1;
    selectedDecoIdx = -1;
    editModeBanner.hidden = true;
    decoBanner.hidden = true;
    photoEyedropTarget = null;

    const tag = document.getElementById('photo-archetype-tag');
    tag.textContent = result.modeLabel;
    stageCoatBadge.textContent = usePhotoFace ? '照片原貌 · 仅替换猫头' : '毛色插画 · ' + result.modeLabel;
    document.getElementById('photo-summary-box').textContent = result.reason;
    document.getElementById('photo-level').hidden = !usePhotoFace;

    const segImg = document.getElementById('photo-seg-img');
    if (segImg && result.segDataUrl) segImg.src = result.segDataUrl;

    const swatchRow = document.getElementById('photo-swatches');
    swatchRow.innerHTML = result.swatches.map((s) => `
      <div class="swatch-item">
        <div class="swatch-dot" style="background:${s.hex}"></div>
        <span class="swatch-name">${s.label}</span>
        <span class="swatch-hex">${s.hex.slice(0, 7)}</span>
      </div>
    `).join('');

    const vecCtrl = document.getElementById('photo-vector-controls');
    if (vecCtrl) vecCtrl.hidden = usePhotoFace;
    document.getElementById('photo-controls').hidden = false;
    document.getElementById('photo-result-card').hidden=smartMode();
    resetPreviewEyeOverride();
    syncSkin();
    syncEyeOpacityControlsFromSkin();
    commitHistoryNow();
    if(smartMode())showCoatPreview(result.spec.decorations[0]);
    if (!silent) {
      showToast(smartMode()&&pendingCoat ? '猫头已换好，看看身体预览吧' : usePhotoFace ? '已替换猫头，保留身体和配饰' : '已根据照片生成毛色插画');
    }
  }

  function clearLevelPreview(){
    levelDirty=false;
    delete resolvedSkin._levelHead;
    levelThumb.hidden=true;levelImg.hidden=false;
  }
  function levelProjection(commit){
    const head=Spec.photoLayer(rawSkin);
    if(!fittingPhoto()||!head?.photoHead||!lastPortrait?.project||
       lastPortrait.source!==photoImg||lastPortrait.png!==head.png||photoOpts.photoRenderMode==='vector')return null;
    const angle=photoOpts.levelAngle;
    const {face,photoHead,offsetY,scale}=lastPortrait.project(angle,commit?320:208);
    const fit={...head.photoHead,eyes:photoHead.eyes,noseX:photoHead.noseX,noseY:photoHead.noseY};
    return {head,draft:{...head,photoHead:fit,face,scale,offsetY}};
  }
  function previewLevel(){
    levelDirty=false;
    const step=levelProjection(false);
    if(!step)return;
    const {draft}=step;
    // The live layer only exists in the renderer. History, export and the
    // original body stay unchanged until change/pointer release.
    resolvedSkin._levelHead=draft;
    if(!document.getElementById('photo-result-card').hidden){
      levelImg.hidden=true;levelThumb.hidden=false;
      levelThumb.width=draft.face.width;levelThumb.height=draft.face.height;
      levelThumb.getContext('2d').drawImage(draft.face,0,0);
    }
    redrawCoat?.();photoViews.refresh();renderTurnCheck();
  }
  function commitLevel(){
    clearLevelPreview();
    const step=levelProjection(true);
    if(!step)return;
    const {head,draft}=step;
    const data=draft.face.toDataURL('image/png');
    Object.assign(head,{scale:draft.scale,offsetY:draft.offsetY,photoHead:draft.photoHead,png:data.split(',')[1]});
    lastPortrait.png=head.png;lastPortrait.angle=photoOpts.levelAngle;
    lastPortrait.angles.set(head.png,photoOpts.levelAngle);
    if(lastPortrait.angles.size>81)lastPortrait.angles.delete(lastPortrait.angles.keys().next().value);
    Renderer.cachePortrait(head.png,draft.face);
    levelImg.src=data;
    syncSkin(true);commitHistoryNow();
    if(redrawCoat){
      // Reuse the previously sampled body, but draw the new high-res portrait.
      redrawCoat();
    }
  }
  levelSlider.addEventListener('input',()=>{
    setLevel(levelSlider.value);
    // Move any pending autosave out of the drag, including after applying a coat.
    PixelLayers?.scheduleSave();
    levelDirty=true;
  });
  levelSlider.addEventListener('change',commitLevel);
  levelSlider.addEventListener('pointercancel',()=>{
    clearLevelPreview();setLevel(lastPortrait?.angle??0);redrawCoat?.();photoViews.refresh();
  });
  document.getElementById('photo-level-reset').addEventListener('click', () => {
    setLevel(0);
    commitLevel();
  });
  document.getElementById('photo-level-auto').addEventListener('click', () => {
    if (!fittingPhoto()) return;
    const {eyeL, eyeR} = photoGuide;
    const dx = (eyeR.x - eyeL.x) * (photoImg.naturalWidth||photoImg.width);
    const dy = (eyeR.y - eyeL.y) * (photoImg.naturalHeight||photoImg.height);
    if (dx <= 1) return showToast('请先标好左眼和右眼。');
    setLevel(-Math.atan2(dy, dx) * 180 / Math.PI);
    commitLevel();
  });

  // Keep the untouched image separate from the accepted projection. Cancelling
  // a new upload or a re-edit leaves the previous guides, layers and skin intact.
  let originalPhoto=null,decodeRequest=0;
  // Keep the last editable source for undo, but never apply it to another cat.
  function syncPhotoSource(){
    ++decodeRequest;
    const head=Spec.photoLayer(rawSkin);
    const angle=head && lastPortrait?.angles.get(head.png);
    const match=angle!=null && photoGuide && photoOpts.photoRenderMode!=='vector' &&
      lastPortrait.original===originalPhoto?.img;
    clearLevelPreview();
    invalidateCoat();
    activeGuide=null;
    photoEyedropTarget=null;
    photoCanvas.classList.remove('eyedropper');
    document.getElementById('dropzone-empty').hidden=!!match;
    for(const id of ['photo-workspace','photo-controls','photo-level']){
      document.getElementById(id).hidden=!match;
    }
    if(!match){
      photoImg=null;
      setFramingStep('none');
      return;
    }
    photoImg=lastPortrait.source;
    setFramingStep('framed');
    lastPortrait.png=head.png;
    lastPortrait.angle=angle;
    setLevel(angle);
    levelImg.src='data:image/png;base64,'+head.png;
    drawPhotoWorkspace();
    if(smartMode())showCoatPreview(head);
  }
  const alignment=window.KuroPhotoAlign.bind((source,img)=>{
    originalPhoto=source;
    ++photoLoadId;previousPhotoMode='';vectorRequested=false;
    invalidateCoat();clearLevelPreview();estimate=null;coatApplied=null;
    setLevel(0);
    document.getElementById('keep-photo-head').checked=true;
    if(photoEyedropTarget)toggleEyedropper(photoEyedropTarget);
    photoGuide=null;activeGuide=null;focusBounds=null;fullBodyInput.checked=false;
    photoFilename=source.name;photoImg=img;
    document.getElementById('dropzone-empty').hidden=true;
    const workspace=document.getElementById('photo-workspace');
    workspace.hidden=false;
    const found=window.KuroPhotoFit.detect(img);
    if(found){
      const frame=window.KuroPhotoFit.guides(found);
      if(smartMode())window.KuroPhotoBody.refinePortrait(img,frame);
      placePhotoGuide({frame});
    }else{
      marksToPlace=[];
      setFramingStep('landmarks');
      document.getElementById('photo-archetype-tag').textContent='等待定位猫脸';
      document.getElementById('photo-summary-box').textContent='请依次点选两侧耳尖和下巴。合照也可以，只点同一只猫即可。';
      drawPhotoWorkspace();
    }
    workspace.scrollIntoView({block:'start'});
  });
  document.getElementById('photo-realign').onclick=()=>{
    if(!originalPhoto)return;
    ++decodeRequest;
    const {img,name,values}=originalPhoto;
    alignment.open(img,name,values);
  };
  async function handlePhotoFile(file) {
    if(!file||!file.type.startsWith('image/')){
      showToast('请选择 JPG / PNG / WebP 格式的猫咪照片');
      return;
    }
    const ticket=++decodeRequest,img=new Image(),url=URL.createObjectURL(file);
    try{
      img.src=url;await img.decode();
      if(ticket===decodeRequest)alignment.open(img,file.name||'我的猫咪');
    }catch(e){
      if(ticket===decodeRequest)showToast('图片无法读取，请换成 JPG、PNG 或 WebP。');
    }finally{URL.revokeObjectURL(url);}
  }

  document.getElementById('btn-choose-photo').addEventListener('click', (e) => {
    e.stopPropagation();
    photoFileInput.click();
  });
  document.getElementById('dropzone-empty').addEventListener('click', () => photoFileInput.click());
  document.getElementById('btn-change-photo').addEventListener('click', () => photoFileInput.click());
  photoFileInput.addEventListener('change', (e) => {
    if (e.target.files && e.target.files[0]) handlePhotoFile(e.target.files[0]);
    e.target.value = '';
  });

  ['dragenter', 'dragover'].forEach((ev) => {
    photoDropzone.addEventListener(ev, (e) => {
      e.preventDefault();
      photoDropzone.classList.add('dragover');
    });
  });
  ['dragleave', 'drop'].forEach((ev) => {
    photoDropzone.addEventListener(ev, (e) => {
      e.preventDefault();
      photoDropzone.classList.remove('dragover');
    });
  });
  photoDropzone.addEventListener('drop', (e) => {
    const file = e.dataTransfer && e.dataTransfer.files && e.dataTransfer.files[0];
    if (file) handlePhotoFile(file);
  });

  // Adjust landmarks or sample a color on the source photo.
  photoCanvas.addEventListener('pointerdown', (e) => {
    if (!photoImg || !photoCanvas._layout) return;
    const rect = photoCanvas.getBoundingClientRect();
    const cx = ((e.clientX - rect.left) / rect.width) * photoCanvas.width;
    const cy = ((e.clientY - rect.top) / rect.height) * photoCanvas.height;

    if (photoEyedropTarget) {
      const {ox,oy,dw,dh} = photoCanvas._layout;
      if (cx<ox || cy<oy || cx>=ox+dw || cy>=oy+dh) return;
      const swatch = document.createElement('canvas'); swatch.width=swatch.height=1;
      const ctx = swatch.getContext('2d');
      ctx.drawImage(photoImg, Math.floor((cx-ox)/dw*(photoImg.naturalWidth||photoImg.width)), Math.floor((cy-oy)/dh*(photoImg.naturalHeight||photoImg.height)),1,1,0,0,1,1);
      const px = ctx.getImageData(0,0,1,1).data;
      const hex = Spec.rgbToHex(px[0], px[1], px[2]);
      if (photoEyedropTarget === 'iris') {
        rawSkin.palette.iris = hex;
        resetPreviewEyeOverride();
        showToast(`已从照片吸取瞳色 ${hex}`);
      } else {
        rawSkin.palette.body = hex;
        rawSkin.palette.legs = hex;
        rawSkin.palette.earOuter = hex;
        rawSkin.palette.tail = hex;
        showToast(`已从照片吸取主毛色 ${hex}`);
      }
      photoEyedropTarget = null;
      photoCanvas.classList.remove('eyedropper');
      document.getElementById('btn-eyedrop-iris').classList.remove('active');
      document.getElementById('btn-eyedrop-body').classList.remove('active');
      document.getElementById('photo-overlay-tip').textContent = framingTip();
      syncSkin(true);
      return;
    }

    if(framingStep==='landmarks'){
      const L=photoCanvas._layout, p={x:(cx-L.ox)/L.dw,y:(cy-L.oy)/L.dh};
      if(p.x<0||p.x>1||p.y<0||p.y>1)return;
      marksToPlace.push(p);
      if(marksToPlace.length===3){
        const guide=window.KuroPhotoFit.fromLandmarks(...marksToPlace);
        marksToPlace=[];
        if(guide){placePhotoGuide({frame:window.KuroPhotoFit.refineManual(photoImg,guide)});return;}
        showToast('三点太近，请重新点两耳和下巴。');
      }
      document.getElementById('photo-overlay-tip').textContent=framingTip();drawPhotoWorkspace();return;
    }
    if (fittingPhoto()) {
      activeGuide = window.KuroPhotoFit.closest(photoGuide,photoCanvas._layout,cx,cy,withBody());
      if (activeGuide) {
        photoCanvas.setPointerCapture(e.pointerId);
        document.getElementById('photo-overlay-tip').textContent = window.KuroPhotoFit.labels[activeGuide];
      }
      return;
    }
  });

  photoCanvas.addEventListener('pointermove', (e) => {
    if (activeGuide && fittingPhoto()) {
      const r=photoCanvas.getBoundingClientRect(), L=photoCanvas._layout;
      photoGuide[activeGuide]={...photoGuide[activeGuide],
        x:Spec.clamp(((e.clientX-r.left)*photoCanvas.width/r.width-L.ox)/L.dw,0,1),
        y:Spec.clamp(((e.clientY-r.top)*photoCanvas.height/r.height-L.oy)/L.dh,0,1)
      };
      drawPhotoWorkspace();
      return;
    }
  });

  function finishPhotoAdjustment() {
    if (!activeGuide) return;
    activeGuide = null;
    document.getElementById('photo-overlay-tip').textContent = framingTip();
    drawPhotoWorkspace();
    runPhotoAnalysis(true);
  }
  photoCanvas.addEventListener('pointerup', finishPhotoAdjustment);
  photoCanvas.addEventListener('pointercancel', finishPhotoAdjustment);

  document.getElementById('btn-recenter-frame').addEventListener('click', () => {
    if (!photoImg) return;
    marksToPlace=[];
    setFramingStep('landmarks');
    drawPhotoWorkspace();
  });

  document.getElementById('btn-skip-face').addEventListener('click', () => {
    if (!photoImg) return;
    placePhotoGuide({x:.15,y:.12,w:.70,h:.68});
  });

  function toggleEyedropper(mode) {
    photoEyedropTarget = photoEyedropTarget === mode ? null : mode;
    photoCanvas.classList.toggle('eyedropper', Boolean(photoEyedropTarget));
    document.getElementById('btn-eyedrop-iris').classList.toggle('active', photoEyedropTarget === 'iris');
    document.getElementById('btn-eyedrop-body').classList.toggle('active', photoEyedropTarget === 'body');
    const tip = document.getElementById('photo-overlay-tip');
    tip.textContent = photoEyedropTarget
      ? `吸管模式：请在照片上点击要吸取的${photoEyedropTarget === 'iris' ? '眼睛虹膜' : '主毛色'}位置`
      : framingTip();
    tip.classList.toggle('prompt', !photoEyedropTarget && framingStep === 'landmarks');
  }
  document.getElementById('btn-eyedrop-iris').addEventListener('click', () => toggleEyedropper('iris'));
  document.getElementById('btn-eyedrop-body').addEventListener('click', () => toggleEyedropper('body'));

  function updatePhotoMode() {
    const portrait = photoOpts.photoRenderMode !== 'vector';
    invalidateCoat();
    document.getElementById('photo-result-card').hidden=smartMode();
    if(smartMode()&&fittingPhoto()&&!estimate)resetCoverage(true);
    document.querySelectorAll('#photo-render-pills .pill').forEach(b => {
      b.classList.toggle('active', b.dataset.pmode === photoOpts.photoRenderMode);
      b.setAttribute('aria-pressed',String(b.classList.contains('active')));
    });
    document.getElementById('photo-scope').textContent = smartMode()
      ? '自动判断照片范围。只有头像时保留原身体，能看到身体时可预览新毛色。'
      : portrait
      ? '照片原貌只替换猫头，保留当前身体和绘画图层。'
      : '毛色插画会重新生成整只猫，含身体和四肢。';
    document.getElementById('photo-result-title').textContent = portrait ? '照片原貌' : '毛色插画';
    document.getElementById('photo-level').hidden = !portrait || !fittingPhoto();
    document.getElementById('photo-vector-controls').hidden = portrait;
    document.getElementById('photo-eye-opacity-block').hidden = portrait;
    document.getElementById('btn-eyedrop-iris').hidden = portrait;
    document.getElementById('btn-eyedrop-body').hidden = portrait;
    fullBodyInput.closest('label').hidden = portrait;
    if (portrait) { fullBodyInput.checked = false; vectorRequested = false; }
    photoEyedropTarget = null;
    photoCanvas.classList.remove('eyedropper');
    if (!fittingPhoto()) return;
    frameSelection();
    drawPhotoWorkspace();
    if (portrait) runPhotoAnalysis(true);
    else {
      document.getElementById('photo-controls').hidden = false;
      document.getElementById('photo-summary-box').textContent = '点击下方生成按钮，将整只猫替换为毛色插画。';
    }
  }
  document.querySelectorAll('#photo-render-pills .pill').forEach(btn => {
    btn.addEventListener('click', () => {
      photoOpts.photoRenderMode = btn.dataset.pmode;
      updatePhotoMode();
    });
  });
  document.getElementById('btn-switch-photo-face').addEventListener('click', () => {
    photoOpts.photoRenderMode = 'photoFace';
    updatePhotoMode();
  });
  updatePhotoMode();

  document.querySelectorAll('#color-count-pills .pill').forEach((btn) => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('#color-count-pills .pill').forEach((b) => b.classList.toggle('active', b === btn));
      photoOpts.colorCount = parseInt(btn.dataset.k, 10) || 3;
      runPhotoAnalysis(true);
    });
  });

  document.querySelectorAll('#tone-pills .pill').forEach((btn) => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('#tone-pills .pill').forEach((b) => b.classList.toggle('active', b === btn));
      photoOpts.tone = btn.dataset.tone;
      runPhotoAnalysis(true);
    });
  });

  document.querySelectorAll('#tabby-pills .pill').forEach((btn) => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('#tabby-pills .pill').forEach((b) => b.classList.toggle('active', b === btn));
      photoOpts.addTabby = btn.dataset.tabby;
      runPhotoAnalysis(true);
    });
  });

  const smoothSlider = document.getElementById('photo-smoothness');
  smoothSlider.addEventListener('input', () => {
    photoOpts.smoothness = parseFloat(smoothSlider.value);
    document.getElementById('photo-smoothness-val').textContent = photoOpts.smoothness.toFixed(1);
    runPhotoAnalysis(true);
  });

  document.getElementById('photo-opt-colorpoint').addEventListener('change', (e) => {
    photoOpts.softColorpoint = e.target.checked;
    runPhotoAnalysis(true);
  });
  document.getElementById('photo-opt-nose').addEventListener('change', (e) => {
    photoOpts.includeNose = e.target.checked;
    runPhotoAnalysis(true);
  });
  document.getElementById('photo-opt-pads').addEventListener('change', (e) => {
    photoOpts.includePads = e.target.checked;
    runPhotoAnalysis(true);
  });
  document.getElementById('photo-opt-iris').addEventListener('change', (e) => {
    photoOpts.includeIris = e.target.checked;
    runPhotoAnalysis(true);
  });
  document.getElementById('btn-regenerate-photo').addEventListener('click', () => {
    vectorRequested = photoOpts.photoRenderMode === 'vector';
    runPhotoAnalysis(false);
  });

  // The template supplies editable body paint and the articulated limbs.
  // Keep the fitted photo geometry together with its image in one head slot.
  function applyPhotoToBody(body, source, keepHead) {
    const head=Spec.photoLayer(source);
    if(!head)return false;
    const existing=(source.decorations||[]).filter(d=>d!==head&&!d.photoHead);
    const unique=[], append=d=>{
      if(!unique.some(v=>v.anchor===d.anchor&&v.png===d.png))unique.push(deepClone(d));
    };
    if(keepHead){
      const retained=deepClone(head);
      retained.photoHead ||= {version:1,noseX:.5,noseY:.62};
      delete retained.photoHead.coat;
      if(!retained.photoHead.neckFur && /^#[a-f0-9]{6}$/i.test(source.palette?.legs||'') && source.palette?.body==='#00000000'){
        retained.photoHead.neckFur=source.palette.legs;
      }
      append(retained);
      body.formatVersion=2;
      body.name=source.name;
      body._photoTemplateBody=true;
      for(const key of ['marks','regions'])body[key]=(body[key]||[]).filter(r=>!Spec.isPhotoFacePart(r.space));
      for(const key of Object.keys(body.partTextures||{}))if(Spec.isPhotoFacePart(key))delete body.partTextures[key];
      if(body.partGradients)delete body.partGradients.head;
      body.partTextureOptions={...body.partTextureOptions,irisOpacity:0,pupilOpacity:0,hideDefaultNose:true,hideDefaultMouth:true};
    }
    existing.forEach(append);
    (body.decorations||[]).filter(d=>!d.photoHead).forEach(append);
    body.decorations=unique.slice(0,8);
    return true;
  }
  // --- Templates Tab ---
  function loadTemplatesUI() {
    const officialGrid = document.getElementById('official-template-grid');
    const presetGrid = document.getElementById('preset-template-grid');
    officialGrid.innerHTML = '';
    presetGrid.innerHTML = '';

    const kittens = document.getElementById('kitten-template-grid');
    kittens.replaceChildren(...window.KuroKittenPresets.build().map(
      ({spec,tag,papers}) => createTemplateCard(spec, tag, papers)));
    const templates = window.KuroOfflineTemplates || {};
    for (const tpl of Spec.OFFICIAL_TEMPLATES) {
      const specObj = templates[tpl.file] || tpl.fallback;
      officialGrid.appendChild(createTemplateCard(specObj, tpl.tag));
    }

    for (const p of Spec.EXTRA_PRESETS) {
      presetGrid.appendChild(createTemplateCard(deepClone(p.spec), p.tag));
    }

    const demo = templates['./skins/samples/curve-regions-demo.kurocat'];
    if (demo) presetGrid.appendChild(createTemplateCard(demo, '官方曲线示例'));
  }

  function createTemplateCard(specObj, tag, papers) {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'tpl-card';

    const thumbWrap = document.createElement('div');
    thumbWrap.className = 'tpl-thumb';
    const c = document.createElement('canvas');
    c.width = papers ? 450 : 108;
    c.height = papers ? 400 : 96;
    const ctx = c.getContext('2d');
    const st = Renderer.createDefaultState();
    st.time = 0.4;
    const preview=Spec.resolveSkin(specObj);
    if(papers) {
      preview._livePartTextures=papers;
      ctx.translate(c.width/2,c.height/2);
      ctx.scale(1.27,1.27);
      ctx.translate(-c.width/2,-c.height*.54);
    }
    Renderer.drawScene(ctx, preview, st, { kbTheme: 'classicMilk' });
    thumbWrap.appendChild(c);

    const info = document.createElement('div');
    info.className = 'tpl-info';
    const titleEl = document.createElement('strong');
    titleEl.textContent = specObj.name;
    const tagEl = document.createElement('span');
    tagEl.textContent = tag;
    info.appendChild(titleEl);
    info.appendChild(tagEl);

    btn.appendChild(thumbWrap);
    btn.appendChild(info);
    btn.addEventListener('click', () => {
      const nextSpec = { ...deepClone(specObj), author:rawSkin.author };
      // Encode only the chosen template; thumbnails use the live part canvases.
      if (papers) nextSpec.partTextures=Object.fromEntries(Object.entries(papers)
        .map(([key,canvas])=>[key,canvas.toDataURL('image/png').split(',')[1]]));
      const keep=document.getElementById('keep-photo-head').checked;
      if (!applyPhotoToBody(nextSpec,rawSkin,keep) && (!nextSpec.decorations || !nextSpec.decorations.length) && rawSkin.decorations && rawSkin.decorations.length) {
        nextSpec.decorations = deepClone(rawSkin.decorations);
      }
      loadSkin(nextSpec, `模板 · ${specObj.name}`, `已载入模板「${specObj.name}」`);
    });
    return btn;
  }

  // --- Palette Tab ---
  const PALETTE_GROUPS = [
    {
      title: '主体毛色',
      items: [
        ['body', '主毛色 (必填)', true],
        ['bodyShade', '身体渐变底色', false],
        ['belly', '胸腹底色', false],
        ['legs', '四肢颜色', false],
        ['paws', '爪子/白手套', false],
        ['pawPads', '肉垫颜色', false]
      ]
    },
    {
      title: '耳朵与尾巴',
      items: [
        ['earOuter', '耳背毛色', false],
        ['earInner', '内耳肉色', false],
        ['tail', '尾巴毛色', false],
        ['tailTip', '尾尖双色', false],
        ['stripes', '默认条纹色', false]
      ]
    },
    {
      title: '五官与重点色',
      items: [
        ['iris', '双眼默认虹膜色', false],
        ['irisLeft', '左眼虹膜色（异瞳）', false],
        ['irisRight', '右眼虹膜色（异瞳）', false],
        ['pupil', '瞳孔颜色', false],
        ['nose', '小鼻头', false],
        ['mouth', '猫咪 ω 嘴巴', false],
        ['points', '重点色面罩', false],
        ['pointsMid', '重点色过渡', false]
      ]
    },
    {
      title: '线条细节',
      items: [
        ['whiskers', '胡须颜色', false],
        ['crease', '手臂折痕线', false],
        ['outline', '外轮廓柔边', false]
      ]
    }
  ];

  function sameHexRgb(a, b) {
    if (!a || !b) return false;
    return String(a).trim().slice(0, 7).toUpperCase() === String(b).trim().slice(0, 7).toUpperCase();
  }

  function keepEditedPhotoBody() {
    if (resolvedSkin?.hasPhotoHead) rawSkin._photoTemplateBody = true;
  }

  function applyPaletteChange(key, nextHex) {
    if (key === 'iris' || key === 'irisLeft' || key === 'irisRight') {
      resetPreviewEyeOverride();
    }
    keepEditedPhotoBody();
    const prevHex = rawSkin.palette[key] || null;
    if (nextHex) rawSkin.palette[key] = nextHex;
    else delete rawSkin.palette[key];
    if ((key === 'iris' || key === 'irisLeft' || key === 'irisRight') && PixelLayers && usesPixelLayers && typeof PixelLayers.refreshDefaultIrisColor === 'function') {
      PixelLayers.refreshDefaultIrisColor(Spec.resolveSkin(rawSkin), eyeTheme);
    }

    if (key === 'belly') {
      rawSkin.regions = rawSkin.regions || [];
      rawSkin.marks = rawSkin.marks || [];
      const isBellyRegion = (r) => r && r.space === 'body' && (
        r._fromBelly ||
        (r._label && /肚皮|胸腹/.test(r._label)) ||
        (prevHex && sameHexRgb(r.fill, prevHex) && !sameHexRgb(r.fill, rawSkin.palette.body))
      );
      const isBellyMark = (m) => m && m.space === 'body' && m.kind === 'polygon' && (
        m._fromBelly ||
        (prevHex && sameHexRgb(m.color, prevHex) && !sameHexRgb(m.color, rawSkin.palette.body))
      );

      if (nextHex) {
        let updated = false;
        for (const r of rawSkin.regions) {
          if (isBellyRegion(r)) {
            r.fill = nextHex;
            r._fromBelly = true;
            updated = true;
          }
        }
        for (const m of rawSkin.marks) {
          if (isBellyMark(m)) {
            m.color = nextHex;
            m._fromBelly = true;
            updated = true;
          }
        }
        if (!updated && !sameHexRgb(nextHex, rawSkin.palette.body)) {
          const bellyReg = Spec.makePresetRegion('whiteBelly', nextHex);
          bellyReg._label = '胸腹底色';
          bellyReg._fromBelly = true;
          // Insert after any full-width base body coat region, but before side patches/spots
          let insertAt = 0;
          for (let i = 0; i < rawSkin.regions.length; i++) {
            const r = rawSkin.regions[i];
            if (r && r.space === 'body' && r.anchors && r.anchors.length) {
              let minX = Infinity, maxX = -Infinity;
              for (const a of r.anchors) {
                if (a.x < minX) minX = a.x;
                if (a.x > maxX) maxX = a.x;
              }
              if (minX < -25 && maxX > 25 && (maxX - minX) > 80) insertAt = i + 1;
            }
          }
          rawSkin.regions.splice(insertAt, 0, bellyReg);
          if (editingRegionIdx >= insertAt) editingRegionIdx++;
        }
      } else {
        for (let i = rawSkin.regions.length - 1; i >= 0; i--) {
          if (isBellyRegion(rawSkin.regions[i])) {
            rawSkin.regions.splice(i, 1);
            if (editingRegionIdx === i) { editingRegionIdx = -1; editModeBanner.hidden = true; }
            else if (editingRegionIdx > i) editingRegionIdx--;
          }
        }
        for (let i = rawSkin.marks.length - 1; i >= 0; i--) {
          if (isBellyMark(rawSkin.marks[i])) rawSkin.marks.splice(i, 1);
        }
      }
    }

    if (key === 'stripes' && nextHex && prevHex && rawSkin.marks && rawSkin.marks.length) {
      for (const m of rawSkin.marks) {
        if (m && (m._fromStripes || sameHexRgb(m.color, prevHex))) {
          m.color = nextHex;
          m._fromStripes = true;
        }
      }
    }

    syncSkin(true);
  }

  function applyCoatPresetKeepMeta(specObj, shortLabel) {
    if (!specObj) return;
    const nextSpec = { ...deepClone(specObj), author:rawSkin.author };
    const knownAutoNames = new Set(['我的桌面小猫', '纯白素胚小猫', '曲线分区示例 · 胖橘白']);
    for (const t of Spec.OFFICIAL_TEMPLATES) if (t.fallback && t.fallback.name) knownAutoNames.add(t.fallback.name);
    for (const p of Spec.EXTRA_PRESETS) if (p.spec && p.spec.name) knownAutoNames.add(p.spec.name);
    const curName = (rawSkin.name || '').trim();
    if (curName && !knownAutoNames.has(curName)) {
      nextSpec.name = curName;
    }
    if (!applyPhotoToBody(nextSpec,rawSkin,document.getElementById('keep-photo-head').checked) && rawSkin.decorations && rawSkin.decorations.length) {
      nextSpec.decorations = deepClone(rawSkin.decorations);
    }
    const keptNote = nextSpec.decorations && nextSpec.decorations.length ? '（已保留名牌与配饰）' : '';
    loadSkin(nextSpec, `花色 · ${specObj.name}`, `已换上「${shortLabel || specObj.name}」花色${keptNote}`);
  }

  function getQuickCoatPresets() {
    const templates = window.KuroOfflineTemplates || {};
    const findExtra = (id) => {
      const hit = Spec.EXTRA_PRESETS.find((p) => p.id === id);
      return hit ? hit.spec : null;
    };
    const findOfficial = (id) => {
      const hit = Spec.OFFICIAL_TEMPLATES.find((t) => t.id === id);
      return hit ? (templates[hit.file] || hit.fallback) : null;
    };
    return [
      ...Spec.FEATURED_PRESETS.map(({ spec, tag, swatches: [c1, c2] }) => ({
        label: spec.name, tag, c1, c2, spec
      })),
      { label: '瘦高狸花猫', tag: '细纹踏雪', c1: '#6F6554', c2: '#FAF7F0', spec: findExtra('slimLiTabby') },
      { label: '瘦身深金渐层', tag: '铜瞳修长', c1: '#CF8E42', c2: '#5A3519', spec: findExtra('slimGoldenShaded') },
      { label: '瘦身烟灰银渐层', tag: '柠檬金瞳', c1: '#7F8896', c2: '#E7EAF0', spec: findExtra('slimSilverShaded') },
      { label: '瘦高大橘猫', tag: '纯橘修长', c1: '#E9923A', c2: '#FCEBCB', spec: findExtra('slimOrange') },
      { label: '中华狸花猫', tag: '鱼骨虎斑', c1: '#9D886E', c2: '#261E18', spec: findExtra('dragonLi') },
      { label: '琥珀玳瑁猫', tag: '黑金玳瑁', c1: '#241E1C', c2: '#EDA34C', spec: findExtra('tortoiseshell') },
      { label: '招财金渐层', tag: '金渐层', c1: '#E5A14E', c2: '#FFF8EC', spec: findExtra('goldenShaded') },
      { label: '仙气银渐层', tag: '银渐层', c1: '#9BA4B2', c2: '#FFFFFF', spec: findExtra('silverShaded') },
      { label: '孟加拉豹猫', tag: '玫瑰豹纹', c1: '#E39E49', c2: '#8F4114', spec: findExtra('bengal') },
      { label: '正八字蓝白', tag: '蓝白英短', c1: '#74808E', c2: '#FAF9F6', spec: findExtra('blueBicolor') },
      { label: '软萌三花猫', tag: '橘黑三花', c1: '#E08C45', c2: '#2E2724', spec: findExtra('calico') },
      { label: '海双布偶猫', tag: '海豹双色', c1: '#654F42', c2: '#F7F1E7', spec: findExtra('ragdoll') },
      { label: '挖煤暹罗猫', tag: '重点色', c1: '#F6EFE4', c2: '#35261F', spec: findOfficial('siamese') },
      { label: '银虎斑美短', tag: '美短加白', c1: '#C2C5C1', c2: '#363536', spec: findOfficial('shorthair') },
      { label: '燕尾服奶牛', tag: '黑白礼服', c1: '#1F2024', c2: '#FAF7F1', spec: findExtra('tuxedo') },
      { label: '长鑫星耀蓝', tag: '长鑫蓝', c1: '#1E5CC7', c2: '#F5F9FF', spec: findExtra('cxmtStarCat') }
    ].filter((item) => Boolean(item.spec));
  }

  function renderPaletteUI() {
    const root = document.getElementById('palette-editor');
    root.innerHTML = '';

    // Quick complex coat presets right above 主体毛色 (for coats hard to hand-paint)
    const presetBox = document.createElement('div');
    presetBox.className = 'coat-preset-box';
    const headRow = document.createElement('div');
    headRow.className = 'coat-preset-head';
    const hTitle = document.createElement('span');
    hTitle.className = 'palette-group-title';
    hTitle.style.marginBottom = '0';
    hTitle.textContent = '复杂花色一键套用（难手绘品种）';
    const hHint = document.createElement('span');
    hHint.className = 'coat-preset-hint';
    hHint.textContent = '保留名字与配饰';
    headRow.appendChild(hTitle);
    headRow.appendChild(hHint);
    presetBox.appendChild(headRow);

    const pGrid = document.createElement('div');
    pGrid.className = 'coat-preset-grid';
    for (const item of getQuickCoatPresets()) {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'coat-preset-btn';
      const sw = document.createElement('span');
      sw.className = 'coat-swatch-duo';
      sw.style.background = `linear-gradient(135deg, ${item.c1} 50%, ${item.c2} 50%)`;
      const txtWrap = document.createElement('span');
      txtWrap.className = 'coat-preset-text';
      const bName = document.createElement('strong');
      bName.textContent = item.label;
      const bTag = document.createElement('small');
      bTag.textContent = item.tag;
      txtWrap.appendChild(bName);
      txtWrap.appendChild(bTag);
      btn.appendChild(sw);
      btn.appendChild(txtWrap);
      btn.addEventListener('click', () => applyCoatPresetKeepMeta(item.spec, item.label));
      pGrid.appendChild(btn);
    }
    presetBox.appendChild(pGrid);
    root.appendChild(presetBox);

    for (const grp of PALETTE_GROUPS) {
      const box = document.createElement('div');
      box.className = 'palette-group';
      box.innerHTML = `<div class="palette-group-title">${grp.title}</div>`;
      const grid = document.createElement('div');
      grid.className = 'palette-grid';

      for (const [key, label, required] of grp.items) {
        const val = rawSkin.palette[key];
        const active = Boolean(val);
        const cell = document.createElement('div');
        cell.className = 'color-cell' + (active ? '' : ' disabled');

        const left = document.createElement('div');
        left.className = 'color-cell-left';
        if (!required) {
          const chk = document.createElement('input');
          chk.type = 'checkbox';
          chk.checked = active;
          chk.addEventListener('change', () => {
            if (chk.checked) {
              const fallbackMap = {
                belly: '#FAF4EA',
                iris: '#D9B252', nose: '#E58D99', mouth: '#9B7F73', pawPads: '#EAA1A7',
                earInner: '#EBB6B0', tailTip: '#35261F', points: '#35261F', pointsMid: '#6A5041',
                outline: '#B8A69266', bodyShade: '#E8DFD1'
              };
              applyPaletteChange(key, fallbackMap[key] || rawSkin.palette.body || '#FAF5EC');
            } else {
              applyPaletteChange(key, null);
            }
          });
          left.appendChild(chk);
        }
        const lbl = document.createElement('label');
        lbl.textContent = label;
        left.appendChild(lbl);

        const right = document.createElement('div');
        right.className = 'color-cell-right';
        const displayHex = active ? val.slice(0, 7) : '#D8C7B4';

        const picker = document.createElement('input');
        picker.type = 'color';
        picker.value = Spec.isValidHex(displayHex) ? displayHex : '#D8C7B4';
        picker.addEventListener('input', () => {
          const curVal = rawSkin.palette[key];
          const alphaSuffix = curVal && curVal.length === 9 ? curVal.slice(7, 9) : '';
          applyPaletteChange(key, picker.value.toUpperCase() + alphaSuffix);
        });

        const hexIn = document.createElement('input');
        hexIn.type = 'text';
        hexIn.className = 'hex-input';
        hexIn.value = active ? val.toUpperCase() : '';
        hexIn.placeholder = '默认';
        hexIn.addEventListener('change', () => {
          const v = hexIn.value.trim();
          if (!v && !required) {
            applyPaletteChange(key, null);
          } else if (Spec.isValidHex(v)) {
            applyPaletteChange(key, v.toUpperCase());
          } else {
            showToast('颜色必须是 #RRGGBB 或 #RRGGBBAA');
            hexIn.value = active ? val.toUpperCase() : '';
          }
        });

        right.appendChild(picker);
        right.appendChild(hexIn);
        cell.appendChild(left);
        cell.appendChild(right);
        grid.appendChild(cell);
      }

      box.appendChild(grid);
      root.appendChild(box);
    }

    // Eye (iris) & black pupil transparency sliders (0% visible -> 100% completely transparent)
    const eyeAlphaBox = document.createElement('div');
    eyeAlphaBox.className = 'palette-group';
    const irisTrans = Math.round((1 - getEyeOpacity('irisOpacity')) * 100);
    const pupilTrans = Math.round((1 - getEyeOpacity('pupilOpacity')) * 100);
    eyeAlphaBox.innerHTML = `
      <div class="palette-group-title" style="display:flex;align-items:center;justify-content:space-between;gap:8px;">
        <span>眼睛与黑色瞳孔透明度</span>
        <span style="display:flex;gap:6px;">
          <button type="button" class="mini-btn" id="btn-pal-eyes-clear">一键全透明</button>
          <button type="button" class="mini-btn" id="btn-pal-eyes-reset">恢复默认</button>
        </span>
      </div>
      <div class="slider-row" style="margin-bottom:6px;">
        <label for="pal-iris-transparency">眼睛（虹膜）透明度</label>
        <input type="range" id="pal-iris-transparency" min="0" max="100" step="1" value="${irisTrans}" />
        <span class="slider-val" id="pal-iris-transparency-val">${irisTrans >= 100 ? '100%（全透明）' : `${irisTrans}%`}</span>
      </div>
      <div class="slider-row" style="margin-bottom:4px;">
        <label for="pal-pupil-transparency">黑色瞳孔透明度</label>
        <input type="range" id="pal-pupil-transparency" min="0" max="100" step="1" value="${pupilTrans}" />
        <span class="slider-val" id="pal-pupil-transparency-val">${pupilTrans >= 100 ? '100%（全透明）' : `${pupilTrans}%`}</span>
      </div>
      <div class="muted-note" style="font-size:11.5px;">0% = 正常显示，100% = 完全透明（照片或手绘自带眼睛时可调透明）</div>
    `;
    root.appendChild(eyeAlphaBox);

    const palIrisIn = eyeAlphaBox.querySelector('#pal-iris-transparency');
    const palPupilIn = eyeAlphaBox.querySelector('#pal-pupil-transparency');
    const btnPalClear = eyeAlphaBox.querySelector('#btn-pal-eyes-clear');
    const btnPalReset = eyeAlphaBox.querySelector('#btn-pal-eyes-reset');
    if (palIrisIn) {
      palIrisIn.addEventListener('input', () => {
        setEyeOpacity('irisOpacity', 1 - Spec.clamp(Number(palIrisIn.value) || 0, 0, 100) / 100, true);
      });
    }
    if (palPupilIn) {
      palPupilIn.addEventListener('input', () => {
        setEyeOpacity('pupilOpacity', 1 - Spec.clamp(Number(palPupilIn.value) || 0, 0, 100) / 100, true);
      });
    }
    if (btnPalClear) {
      btnPalClear.addEventListener('click', () => {
        setEyeOpacity('irisOpacity', 0);
        setEyeOpacity('pupilOpacity', 0);
      });
    }
    if (btnPalReset) {
      btnPalReset.addEventListener('click', () => {
        setEyeOpacity('irisOpacity', 1);
        setEyeOpacity('pupilOpacity', 1);
      });
    }
  }

  // --- Shape Tab ---
  const shapeGroups = [
    ['身体与头部', {bodyWidth:'身体宽度', headScale:'头部大小', cheekFullness:'腮帮饱满度', neckWidth:'脖子宽度'}],
    ['耳朵', {earSize:'耳朵大小', earBaseWidth:'耳根宽度', earPointiness:'耳尖尖度', earSpacing:'双耳间距'}],
    ['前爪', {armSpacing:'前爪间距', armRootY:'肩部高度', armLength:'前臂长度'}],
    ['后腿与坐姿', {hindLegRootX:'后腿左右', hindLegRootY:'后腿上下', hindLegWidth:'后腿宽度', hindLegReach:'后腿伸展', pawStagger:'后爪错落度'}],
    ['尾巴', {tailLength:'尾巴长度', tailThickness:'尾巴粗细', tailRootY:'尾根高度'}]
  ];

  function renderShapeUI() {
    const sh = resolvedSkin.shape;
    const photo = resolvedSkin.hasPhotoHead;
    document.querySelectorAll('#build-segmented .seg-btn').forEach(b => {
      b.classList.toggle('active', b.dataset.build === sh.build);
    });
    document.getElementById('surface-segmented').closest('.control-block').hidden = !!photo;
    document.querySelectorAll('#surface-segmented .seg-btn').forEach(b => {
      b.classList.toggle('active', b.dataset.surface === resolvedSkin.headSurface);
    });

    const container = document.getElementById('shape-sliders');
    container.replaceChildren();
    for (const [group, fields] of shapeGroups) {
      if (photo && group === '耳朵') continue;
      const heading = document.createElement('h3');
      heading.className = 'shape-group';
      heading.textContent = group;
      container.appendChild(heading);
      for (const [key, label] of Object.entries(fields)) {
        const [lo, hi] = Spec.SHAPE_RANGES[key];
        const val = sh[key];
        const pixels = lo < 0;
        const row = document.createElement('div');
        row.className = 'slider-row';
        row.innerHTML = `<label for="shape-${key}">${label}</label>
          <input id="shape-${key}" type="range" step="${pixels ? 1 : .01}" />
          <output class="slider-val" for="shape-${key}"></output>`;
        const input = row.querySelector('input');
        const value = row.querySelector('output');
        // A previously imported shape may use a wider desktop range.
        input.min = Math.min(val,lo);
        input.max = Math.max(val,hi);
        input.value = val;
        const format = v => pixels ? v + ' px' : v.toFixed(2);
        value.textContent = format(val);
        input.addEventListener('input', () => {
          keepEditedPhotoBody();
          rawSkin.shape ||= {build:'standard'};
          rawSkin.shape[key] = input.valueAsNumber;
          value.textContent = format(input.valueAsNumber);
          syncSkin(true, {fastPaint:true});
        });
        input.addEventListener('change', () => {
          syncSkin(true, {keepShapeControls:true});
          commitHistoryNow();
        });
        container.appendChild(row);
      }
    }
  }

  document.querySelectorAll('#build-segmented .seg-btn').forEach((btn) => {
    btn.addEventListener('click', () => {
      rawSkin.shape = rawSkin.shape || {};
      keepEditedPhotoBody();
      rawSkin.shape.build = btn.dataset.build;
      syncSkin(true);
      commitHistoryNow();
    });
  });

  document.querySelectorAll('#surface-segmented .seg-btn').forEach((btn) => {
    btn.addEventListener('click', () => {
      rawSkin.headSurface = btn.dataset.surface;
      syncSkin(true);
      commitHistoryNow();
    });
  });

  document.getElementById('btn-reset-shape').addEventListener('click', () => {
    keepEditedPhotoBody();
    rawSkin.shape = { build: 'standard' };
    if (!resolvedSkin.hasPhotoHead) rawSkin.headSurface = 'dome';
    syncSkin(true);
    commitHistoryNow();
    showToast('已恢复默认体型');
  });

  // --- Regions & Marks Tab ---
  const SPACE_NAMES = {
    head: '脸部 head', skull: '头壳 skull · 不随转头', body: '身体 body',
    tail: '尾巴 tail', leftEar: '左耳', rightEar: '右耳',
    leftArm: '左胳膊', rightArm: '右胳膊'
  };

  function makeSkullFixButton(migrate) {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'mini-btn';
    btn.textContent = '改为随转头';
    btn.title = '头壳花纹转头时不动，眼睛会滑出花纹；改成跟着转头（正脸外观不变）';
    btn.addEventListener('click', () => {
      migrate();
      syncSkin(true);
      showToast('已改为随转头，可以晃晃鼠标看看');
    });
    return btn;
  }

  function renderRegionsAndMarksUI() {}

  const btnCopyJson = document.getElementById('btn-copy-json');
  if (btnCopyJson) {
    const copyViaTextarea = (txt) => {
      try {
        const ta = document.createElement('textarea');
        ta.value = txt;
        ta.setAttribute('readonly', '');
        ta.style.position = 'fixed';
        ta.style.top = '0';
        ta.style.left = '-9999px';
        document.body.appendChild(ta);
        ta.focus();
        ta.select();
        ta.setSelectionRange(0, txt.length);
        const ok = document.execCommand('copy');
        ta.remove();
        return !!ok;
      } catch (_) {
        return false;
      }
    };
    btnCopyJson.addEventListener('click', async () => {
      const txt = (document.getElementById('json-preview') || {}).textContent || '';
      const preferSyncFallback = !window.isSecureContext || location.protocol === 'file:' ||
        !navigator.clipboard || typeof navigator.clipboard.writeText !== 'function';
      if (preferSyncFallback) {
        if (copyViaTextarea(txt)) {
          showToast('已复制 .kurocat JSON 到剪贴板');
          return;
        }
      }
      if (navigator.clipboard && typeof navigator.clipboard.writeText === 'function') {
        try {
          await navigator.clipboard.writeText(txt);
          showToast('已复制 .kurocat JSON 到剪贴板');
          return;
        } catch (_) {}
      }
      if (!preferSyncFallback && copyViaTextarea(txt)) {
        showToast('已复制 .kurocat JSON 到剪贴板');
        return;
      }
      showToast('复制失败，请手动选中复制');
    });
  }

  // --- Accessories & Custom Sticker Upload Tab (配饰装扮) ---
  function selectDecoration(idx) {
    if (pen) exitPen();
    editingRegionIdx = -1;
    editModeBanner.hidden = true;
    selectedDecoIdx = idx;
    decoBanner.hidden = selectedDecoIdx < 0;
    renderDecorationsUI();
  }

  function removeDecoration(idx) {
    const decos = rawSkin.decorations;
    if (!decos[idx]) return;
    commitHistoryNow();
    decos.splice(idx, 1);
    if (selectedDecoIdx === idx) {
      selectedDecoIdx = -1;
      draggingDeco = null;
      decoRemoveButton.hidden = true;
    } else if (selectedDecoIdx > idx) {
      selectedDecoIdx--;
    }
    syncSkin(true);
    commitHistoryNow();
  }

  function positionDecorationRemoveButton() {
    const deco = resolvedSkin.decorations?.[selectedDecoIdx];
    if (!deco || decoBanner.hidden) {
      decoRemoveButton.hidden = true;
      return;
    }
    const T = lastRenderTransforms;
    const geometry = Renderer.getDecorationOverlayGeometry(deco, resolvedSkin, T.seatX, T.seatY, T.headCenter, animState, T.decoAnchors);
    decoRemoveButton.hidden = geometry.hidden;
    if (geometry.hidden) return;
    let topRight = geometry.corners[1];
    if (deco.anchor === 'desk') {
      // Keep delete accessible without stealing clicks on the centre or the scale handle.
      const margin = 12 * 360 / Math.max(1, catCanvas.clientWidth);
      const { x, y } = geometry.center;
      const corners = geometry.corners;
      topRight = [corners[1],corners[0],corners[3]].find(pt =>
        pt.x >= margin && pt.x <= 360 - margin && pt.y >= margin && pt.y <= 320 - margin &&
        Math.hypot(pt.x-x, pt.y-y) >= margin * 1.35) ||
        {x: x + (x < 180 ? 1 : -1) * margin * 1.6, y: y + (y < 160 ? 1 : -1) * margin * 1.6};
    }
    decoRemoveButton.style.setProperty('--deco-remove-x', `${topRight.x / 360 * 100}%`);
    decoRemoveButton.style.setProperty('--deco-remove-y', `${topRight.y / 320 * 100}%`);
  }

  function updateDecoInspectorValues() {
    const inspector = document.getElementById('deco-inspector');
    if (!inspector) return;
    const decos = rawSkin.decorations || [];
    if (selectedDecoIdx < 0 || !decos[selectedDecoIdx]) {
      inspector.hidden = true;
      decoBanner.hidden = true;
      return;
    }
    const d = decos[selectedDecoIdx];
    inspector.hidden = false;
    decoBanner.hidden = false;
    document.getElementById('deco-inspector-title').textContent = `微调：${d._label || `配饰 #${selectedDecoIdx + 1}`}`;
    document.querySelectorAll('#deco-anchor-pills .pill').forEach((b) => {
      b.classList.toggle('active', b.dataset.anchor === d.anchor);
    });
    const ox = Math.round(d.offsetX || 0);
    const oy = Math.round(d.offsetY || 0);
    const sc = typeof d.scale === 'number' ? d.scale : 1;
    const rot = Math.round(d.rotation || 0);
    const bounds = Spec.decorationBounds(d.anchor);
    for (const axis of ['X', 'Y']) {
      const slider = document.getElementById('deco-offset-' + axis.toLowerCase());
      slider.min = bounds['min'+axis];
      slider.max = bounds['max'+axis];
    }
    document.getElementById('deco-offset-x').value = ox;
    document.getElementById('deco-offset-x-val').textContent = ox;
    document.getElementById('deco-offset-y').value = oy;
    document.getElementById('deco-offset-y-val').textContent = oy;
    const scaleControl = document.getElementById('deco-scale');
    scaleControl.min = d.anchor === 'desk' ? '0.05' : '0.15';
    scaleControl.max = d.anchor === 'desk' ? '4' : '3';
    scaleControl.step = d.anchor === 'desk' ? '0.01' : '0.02';
    scaleControl.value = sc;
    document.getElementById('deco-scale-val').textContent = sc.toFixed(2);
    document.getElementById('deco-rotation').value = rot;
    document.getElementById('deco-rotation-val').textContent = `${rot}°`;
  }

  const nameTagState = {
    text: '二狗',
    subtitle: 'CXMT',
    style: 'collar',
    tagShape: 'pill',
    theme: 'cxmtBlue',
    strapScale: 1.0
  };
  let lastNameTagShapeSig = '';

  function currentNameTagBuildInput(cfg) {
    const base = cfg || nameTagState;
    return Object.assign({}, base, { shape: resolvedSkin && resolvedSkin.shape });
  }

  function refitWornNameTagToShape() {
    if (!DecoLib || typeof DecoLib.renderNameTagDecoration !== 'function') return;
    const decos = rawSkin.decorations;
    if (!decos || !decos.length || !resolvedSkin || !resolvedSkin.shape) return;
    const sh = resolvedSkin.shape;
    const sig = `${sh.build}|${sh.cheekFullness}|${sh.neckWidth}|${sh.bodyWidth}|${sh.headScale}`;
    if (sig === lastNameTagShapeSig) return;
    lastNameTagShapeSig = sig;
    for (const d of decos) {
      if (d && d._customNameTag && d._nameTagConfig && d._nameTagConfig.style !== 'tag') {
        const built = DecoLib.renderNameTagDecoration(Object.assign({}, d._nameTagConfig, { shape: sh }));
        d.png = built.png;
        if (built.pendant) d.pendant = built.pendant;
      }
    }
    updateNameTagPreview();
  }

  function syncNameTagControlsFromSkin() {
    const decos = rawSkin.decorations || [];
    const worn = decos.find((d) => d && d._customNameTag && d._nameTagConfig);
    if (!worn) return;
    const cfg = worn._nameTagConfig;
    nameTagState.text = typeof cfg.text === 'string' ? cfg.text.slice(0, 10) : nameTagState.text;
    nameTagState.subtitle = typeof cfg.subtitle === 'string' ? cfg.subtitle.slice(0, 12) : '';
    if (cfg.style) nameTagState.style = cfg.style;
    if (cfg.tagShape) nameTagState.tagShape = cfg.tagShape;
    if (cfg.theme) nameTagState.theme = cfg.theme;
    if (typeof cfg.strapScale === 'number' && isFinite(cfg.strapScale)) nameTagState.strapScale = cfg.strapScale;

    const textInput = document.getElementById('nametag-text');
    const subInput = document.getElementById('nametag-subtitle');
    const subBlock = document.getElementById('nametag-subtitle-block');
    const tagShapeBlock = document.getElementById('nametag-tagshape-block');
    const strapBlock = document.getElementById('nametag-strap-block');
    const strapRange = document.getElementById('nametag-strap-scale');
    const strapVal = document.getElementById('nametag-strap-scale-val');
    if (textInput) textInput.value = nameTagState.text;
    if (subInput) subInput.value = nameTagState.subtitle;
    if (subBlock) subBlock.hidden = nameTagState.style !== 'badge';
    if (tagShapeBlock) tagShapeBlock.hidden = nameTagState.style !== 'tag';
    if (strapBlock) strapBlock.hidden = nameTagState.style === 'tag';
    if (strapRange) strapRange.value = String(nameTagState.strapScale);
    if (strapVal) strapVal.textContent = `${Math.round(nameTagState.strapScale * 100)}%`;
    document.querySelectorAll('#nametag-style-pills .pill').forEach((b) => {
      b.classList.toggle('active', b.dataset.ntStyle === nameTagState.style);
    });
    document.querySelectorAll('#nametag-tagshape-pills .pill').forEach((b) => {
      b.classList.toggle('active', b.dataset.ntShape === nameTagState.tagShape);
    });
    document.querySelectorAll('#nametag-theme-dots .nametag-theme-btn').forEach((b) => {
      const on = b.dataset.ntTheme === nameTagState.theme;
      b.classList.toggle('active', on);
      b.setAttribute('aria-pressed', on ? 'true' : 'false');
    });
    updateNameTagPreview();
  }

  function syncNameTagApplyButton() {
    const btn = document.getElementById('btn-apply-nametag');
    if (!btn) return;
    const decos = rawSkin.decorations || [];
    const worn = decos.find((d) => d._customNameTag);
    btn.textContent = worn ? '更新名牌项圈' : '佩戴名牌项圈';
  }

  const deskSignState = {
    text: '调试中',
    header: 'CXMT · FAB',
    font: 'sans',
    theme: 'cxmtBlue',
    dot: 'green'
  };

  function syncDeskSignControlsFromSkin() {
    const decos = rawSkin.decorations || [];
    const worn = decos.find((d) => d && d._customDeskSign && d._deskSignConfig);
    if (!worn) return;
    const cfg = worn._deskSignConfig;
    deskSignState.text = typeof cfg.text === 'string' ? cfg.text.slice(0, 12) : deskSignState.text;
    deskSignState.header = typeof cfg.header === 'string' ? cfg.header.slice(0, 14) : '';
    if (cfg.font) deskSignState.font = cfg.font;
    if (cfg.theme) deskSignState.theme = cfg.theme;
    if (cfg.dot) deskSignState.dot = cfg.dot;

    const textInput = document.getElementById('desksign-text');
    const headerInput = document.getElementById('desksign-header');
    if (textInput) textInput.value = deskSignState.text;
    if (headerInput) headerInput.value = deskSignState.header;
    document.querySelectorAll('#desksign-font-pills .pill').forEach((b) => {
      b.classList.toggle('active', b.dataset.dsFont === deskSignState.font);
    });
    document.querySelectorAll('#desksign-theme-dots .nametag-theme-btn').forEach((b) => {
      const on = b.dataset.dsTheme === deskSignState.theme;
      b.classList.toggle('active', on);
      b.setAttribute('aria-pressed', on ? 'true' : 'false');
    });
    document.querySelectorAll('#desksign-dot-pills .pill').forEach((b) => {
      b.classList.toggle('active', b.dataset.dsDot === deskSignState.dot);
    });
    updateDeskSignPreview();
  }

  const clockEditors = [...document.querySelectorAll('.desk-clock-editor')];
  for (const box of clockEditors) {
    box.innerHTML = `
      <div class="shift-choice">
        <label>下班时间 <input type="time" step="60" aria-label="下班时间" required></label>
        <button class="mini-btn" type="button" data-shift="17:30">17:30</button>
        <button class="mini-btn" type="button" data-shift="20:30">20:30</button>
      </div>
      <span class="clock-hint" data-no-i18n></span>`;
    const input = box.querySelector('input');
    function setShift(value) {
      const d = rawSkin.decorations[selectedDecoIdx];
      if (d?.countdown !== 'offwork') return;
      if (!value || DecoLib.offworkTime(value) !== value || d.offworkTime === value) {
        input.value = d.offworkTime;
        return;
      }
      commitHistoryNow();
      d.offworkTime = value;
      d.png = DecoLib.currentCard(d.countdown, value).png;
      syncSkin(true);
      commitHistoryNow();
    }
    input.addEventListener('change', () => setShift(input.value));
    input.addEventListener('blur', () => { if (!input.value) syncClockEditor(); });
    for (const b of box.querySelectorAll('[data-shift]')) b.onclick = () => setShift(b.dataset.shift);
  }
  function syncClockEditor(tick = false) {
    const d = rawSkin.decorations?.[selectedDecoIdx];
    const shift = d?.countdown === 'offwork', holiday = d?.countdown === 'holiday';
    const en = window.KuroI18n.lang === 'en';
    for (const box of clockEditors) {
      box.hidden = !shift && !holiday;
      if (box.hidden) continue;
      box.querySelector('.shift-choice').hidden = !shift;
      const hint = box.querySelector('.clock-hint');
      if (shift) {
        const target = DecoLib.offworkTime(d.offworkTime);
        const input = box.querySelector('input');
        if (!tick || input !== document.activeElement) input.value = target;
        for (const b of box.querySelectorAll('[data-shift]'))
          b.setAttribute('aria-pressed', String(b.dataset.shift === target));
        hint.textContent = en ? 'Local time · saved with this skin' : '按本机时间，每天重算，随皮肤保存';
      } else {
        const info = window.DeskHoliday.next();
        const names = {'元旦':"New Year",'春节':'Spring Festival','清明':'Qingming','五一':'Labour Day','端午':'Dragon Boat','中秋':'Mid-Autumn','国庆':'National Day','双节':'Mid-Autumn & National Day'};
        const range = info.start.slice(5).replace('-', '/') + (info.end===info.start?'':' – '+info.end.slice(5).replace('-', '/'));
        hint.textContent = en
          ? (info.estimated ? 'Estimated · ' : '') + names[info.name] + '  ' + range + ' · Counts to the first day off in China'
          : (info.estimated ? '预计' : '') + info.name + '假期  ' + range + '  ·  从连休第一天算起，补班日除外';
      }
    }
  }
  window.addEventListener('kurocat:langchange', () => syncClockEditor());

  // Snapshot images stay in the edit history. Refresh only visible faces, never
  // rebuild the gallery, change focus or mark a draft as edited when time passes.
  let cardDay = DecoLib.chinaDay(), cardMinute = DecoLib.clockMinute(), cardTimer;
  function refreshClocks() {
    clearTimeout(cardTimer);
    const day = DecoLib.chinaDay(), minute = DecoLib.clockMinute();
    if (cardDay !== day || minute !== cardMinute) {
      cardDay = day; cardMinute = minute;
      for (const d of resolvedSkin.decorations || []) {
        const card = DecoLib.currentCard(d.countdown, d.offworkTime);
        if (card) d.png = card.png;
      }
      Renderer.preloadDecorations(resolvedSkin.decorations);
      for (const img of document.querySelectorAll('img[data-countdown]')) {
        const kind = img.dataset.countdown;
        const d = img.dataset.clockIndex == null
          ? rawSkin.decorations.find(item => item.countdown === kind)
          : rawSkin.decorations[img.dataset.clockIndex];
        const card = DecoLib.currentCard(kind, d?.offworkTime);
        if (card && img.src !== card.dataUrl) img.src = card.dataUrl;
      }
      syncClockEditor(true);
    }
    if (!document.hidden) cardTimer = setTimeout(refreshClocks, 60050 - Date.now()%60000);
  }
  document.addEventListener('visibilitychange', refreshClocks);
  window.addEventListener('pageshow', refreshClocks);
  window.addEventListener('focus', refreshClocks);
  refreshClocks();

  function renderDecorationsUI() {
    const decos = rawSkin.decorations || (rawSkin.decorations = []);
    const countEl = document.getElementById('decos-count');
    if (countEl) countEl.textContent = `${decos.length} / 8`;
    const dockCountEl = document.getElementById('deco-dock-count');
    if (dockCountEl) dockCountEl.textContent = String(decos.length);
    const decoDrawerBtn = document.getElementById('btn-open-deco-drawer');
    if (decoDrawerBtn) decoDrawerBtn.classList.toggle('active', decos.length > 0);

    const firstAccessory = resolvedSkin.hasPhotoHead ? 1 : 0;
    const activeList = document.getElementById('decos-active-list');
    if (activeList) {
      activeList.innerHTML = '';
      if (decos.length === 0) {
        activeList.innerHTML = '<div class="layer-empty">小猫还没戴配饰：在下方装扮库点选，或上传自己的透明 PNG / 贴纸</div>';
      } else {
        decos.forEach((d, idx) => {
          const item = document.createElement('div');
          item.className = 'layer-item' + (idx === selectedDecoIdx ? ' editing' : '');

          const meta = document.createElement('div');
          meta.className = 'layer-meta';
          const thumb = document.createElement('div');
          thumb.className = 'deco-item-thumb';
          const img = document.createElement('img');
          const png = DecoLib.currentCard(d.countdown, d.offworkTime)?.png || d.png;
          img.src = png.startsWith('data:') ? png : `data:image/png;base64,${png}`;
          if (d.countdown) {
            img.dataset.countdown = d.countdown;
            img.dataset.clockIndex = String(idx);
          }
          img.alt = d._label || '配饰';
          thumb.appendChild(img);

          const anchorName = (DecoLib.ANCHOR_META[d.anchor] && DecoLib.ANCHOR_META[d.anchor].label) || d.anchor;
          const txt = document.createElement('div');
          const titleDiv = document.createElement('div');
          titleDiv.className = 'layer-title';
          titleDiv.textContent = d._label || `配饰 #${idx + 1}`;
          const subDiv = document.createElement('div');
          subDiv.className = 'layer-sub';
          subDiv.textContent = `${anchorName} · 缩放 ${(d.scale || 1).toFixed(2)}x`;
          txt.appendChild(titleDiv);
          txt.appendChild(subDiv);
          meta.appendChild(thumb);
          meta.appendChild(txt);

          const acts = document.createElement('div');
          acts.className = 'layer-actions';

          if (idx > firstAccessory) {
            const upBtn = document.createElement('button');
            upBtn.type = 'button';
            upBtn.className = 'mini-btn';
            upBtn.textContent = '↑';
            upBtn.title = '往底层移';
            upBtn.addEventListener('click', () => {
              const tmp = decos[idx - 1];
              decos[idx - 1] = decos[idx];
              decos[idx] = tmp;
              if (selectedDecoIdx === idx) selectedDecoIdx = idx - 1;
              else if (selectedDecoIdx === idx - 1) selectedDecoIdx = idx;
              syncSkin(true);
            });
            acts.appendChild(upBtn);
          }

          if (idx >= firstAccessory && idx < decos.length - 1) {
            const downBtn = document.createElement('button');
            downBtn.type = 'button';
            downBtn.className = 'mini-btn';
            downBtn.textContent = '↓';
            downBtn.title = '往顶层移';
            downBtn.addEventListener('click', () => {
              const tmp = decos[idx + 1];
              decos[idx + 1] = decos[idx];
              decos[idx] = tmp;
              if (selectedDecoIdx === idx) selectedDecoIdx = idx + 1;
              else if (selectedDecoIdx === idx + 1) selectedDecoIdx = idx;
              syncSkin(true);
            });
            acts.appendChild(downBtn);
          }

          if (d._customNameTag || d._customDeskSign) {
            const customEditBtn = document.createElement('button');
            customEditBtn.type = 'button';
            customEditBtn.className = 'mini-btn';
            customEditBtn.textContent = '编辑';
            customEditBtn.addEventListener('click', () => {
              if (d._customDeskSign) { selectDecoration(idx); DeskProps.openSign(); return; }
              const targetCard = document.getElementById('nametag-maker-card');
              const targetInput = document.getElementById('nametag-text');
              if (targetCard) targetCard.scrollIntoView({ behavior: 'smooth', block: 'nearest' });
              if (targetInput) setTimeout(() => { targetInput.focus(); targetInput.select(); }, 80);
            });
            acts.appendChild(customEditBtn);
          }

          const editBtn = document.createElement('button');
          editBtn.type = 'button';
          editBtn.className = 'mini-btn' + (idx === selectedDecoIdx ? ' active' : '');
          editBtn.textContent = idx === selectedDecoIdx ? '微调中' : '微调';
          editBtn.addEventListener('click', () => selectDecoration(selectedDecoIdx === idx ? -1 : idx));
          acts.appendChild(editBtn);

          const delBtn = document.createElement('button');
          delBtn.type = 'button';
          delBtn.className = 'mini-btn danger';
          delBtn.textContent = d.anchor === 'desk' ? '移除' : '摘下';
          delBtn.addEventListener('click', () => removeDecoration(idx));
          acts.appendChild(delBtn);

          item.appendChild(meta);
          item.appendChild(acts);
          activeList.appendChild(item);
        });
      }
    }

    updateDecoInspectorValues();
    syncClockEditor();

    // Built-in Wardrobe Gallery
    const gallery = document.getElementById('deco-gallery');
    if (gallery && DecoLib) {
      const builtins = DeskProps.catalog();
      const filtered = decoFilterCat === 'all'
        ? builtins
        : (decoFilterCat === 'cxmt'
          ? builtins.filter((b) => b.cxmt)
          : builtins.filter((b) => b.category === decoFilterCat));
      gallery.innerHTML = '';

      if ((decoFilterCat === 'all' || decoFilterCat === 'neck' || decoFilterCat === 'cxmt') && typeof DecoLib.renderNameTagDecoration === 'function') {
        const wornTag = decos.find((d) => d._customNameTag);
        const previewData = wornTag
          ? (wornTag.png.startsWith('data:') ? wornTag.png : `data:image/png;base64,${wornTag.png}`)
          : DecoLib.renderNameTagDecoration(currentNameTagBuildInput()).dataUrl;
        const ntCard = document.createElement('button');
        ntCard.type = 'button';
        ntCard.className = 'deco-card deco-card-custom' + (wornTag ? ' worn' : '');
        const ntThumb = document.createElement('div');
        ntThumb.className = 'deco-card-thumb';
        const ntImg = document.createElement('img');
        ntImg.src = previewData;
        ntImg.alt = '定制名牌项圈';
        ntThumb.appendChild(ntImg);
        const ntName = document.createElement('span');
        ntName.className = 'deco-card-name';
        ntName.textContent = '定制名牌项圈';
        const ntTag = document.createElement('span');
        ntTag.className = 'deco-card-tag';
        ntTag.textContent = wornTag ? '✓ 编辑名字' : '自定义文字';
        ntCard.appendChild(ntThumb);
        ntCard.appendChild(ntName);
        ntCard.appendChild(ntTag);
        ntCard.addEventListener('click', () => {
          if (window.KuroExplodedStudio && typeof window.KuroExplodedStudio.openDrawer === 'function') {
            window.KuroExplodedStudio.openDrawer('accessories');
          }
          const cardEl = document.getElementById('nametag-maker-card');
          if (cardEl) cardEl.scrollIntoView({ behavior: 'smooth', block: 'nearest' });
          const inp = document.getElementById('nametag-text');
          if (inp) setTimeout(() => { inp.focus(); inp.select(); }, 80);
        });
        gallery.appendChild(ntCard);
      }

      if (['all','desk','cxmt'].includes(decoFilterCat)) {
        const sign = decos.find(d => d._customDeskSign);
        gallery.appendChild(DeskProps.customCard('custom-sign', '定制长鑫工位牌',
          sign ? '✓ 编辑工位牌' : '自定义文字', sign?.png || DecoLib.renderDeskSignDecoration(deskSignState).png,
          !!sign, () => {
            if (sign) selectDecoration(decos.indexOf(sign));
            DeskProps.openSign();
          }));
      }
      if (decoFilterCat === 'desk') {
        gallery.appendChild(DeskProps.customCard('upload', '自定义摆件', '选择图片', null, false, () => {
          document.getElementById('deco-upload-anchor').value = 'desk';
          document.getElementById('deco-file-input').click();
        }));
      }
      for (const b of filtered) {
        const wornIdx = DeskProps.find(decos, b);
        const desk = b.anchor === 'desk';
        const adjustable = b.countdown === 'offwork' || b.countdown === 'holiday';
        const card = document.createElement('button');
        card.type = 'button';
        card.className = 'deco-card' + (wornIdx >= 0 ? ' worn' : '');
        const aLabel = (DecoLib.ANCHOR_META[b.anchor] && DecoLib.ANCHOR_META[b.anchor].short) || b.anchor;
        if (desk) card.dataset.prop = b.id;
        const dataUrl = b.countdown ? DecoLib.currentCard(b.countdown, decos[wornIdx]?.offworkTime).dataUrl : b.dataUrl;
        const badge = wornIdx < 0 ? aLabel : !desk ? '✓ 已佩戴' : adjustable ? '✓ 微调' : '✓ 已摆放';
        card.title = b.name;
        card.innerHTML = `
          <div class="deco-card-thumb"><img src="${dataUrl}" alt="" /></div>
          <span class="deco-card-name">${b.name}</span>
          <span class="deco-card-tag">${badge}</span>
        `;
        if (b.countdown) card.querySelector('img').dataset.countdown = b.countdown;
        card.addEventListener('click', () => {
          if (wornIdx >= 0) {
            if (adjustable) {
              selectDecoration(wornIdx);
              catCanvas.focus({preventScroll:true});
              return;
            }
            removeDecoration(wornIdx);
            showToast(desk ? `已移除「${b.name}」` : `已摘下「${b.name}」`);
            return;
          }
          if (decos.length >= 8) {
            showToast('最多同时佩戴 8 件配饰，请先摘下一件');
            return;
          }
          commitHistoryNow();
          decos.push(DeskProps.place({
            _label: b.name,
            _builtinId: b.id,
            countdown: b.countdown,
            _defaultPos: { anchor: b.anchor, offsetX: b.offsetX, offsetY: b.offsetY, scale: b.scale, rotation: b.rotation },
            pendant: b.pendant ? Object.assign({}, b.pendant) : undefined,
            png: b.png,
            anchor: b.anchor,
            offsetX: b.offsetX,
            offsetY: b.offsetY,
            scale: b.scale,
            rotation: b.rotation
          }, decos));
          selectedDecoIdx = decos.length - 1;
          editingRegionIdx = -1;
          editModeBanner.hidden = true;
          if (pen) exitPen();
          syncSkin(true);
          commitHistoryNow();
          if (desk) catCanvas.focus({preventScroll:true});
          showToast(desk ? `已摆放「${b.name}」，可直接拖动微调` : `已佩戴「${b.name}」，可直接在小猫身上拖动微调`);
        });
        gallery.appendChild(card);
      }
    }
    syncNameTagApplyButton();
    document.getElementById('btn-apply-desksign').textContent =
      decos.some(d => d._customDeskSign) ? '更新工位牌' : '摆放工位牌';
  }

  // Decoration inspector controls
  document.querySelectorAll('#deco-anchor-pills .pill').forEach((btn) => {
    btn.addEventListener('click', () => {
      if (selectedDecoIdx < 0 || !rawSkin.decorations[selectedDecoIdx]) return;
      const d = rawSkin.decorations[selectedDecoIdx];
      d.anchor = btn.dataset.anchor;
      d.offsetX = d.anchor === 'desk' ? 104 : 0;
      d.offsetY = d.anchor === 'headTop' ? -10 : (d.anchor === 'face' ? -4 : (d.anchor === 'desk' ? -12 : 0));
      syncSkin(true);
    });
  });

  function bindDecoSlider(id, prop, valId, suffix, isFloat) {
    const el = document.getElementById(id);
    if (!el) return;
    el.addEventListener('input', () => {
      if (selectedDecoIdx < 0 || !rawSkin.decorations[selectedDecoIdx]) return;
      const v = isFloat ? parseFloat(el.value) : parseInt(el.value, 10);
      rawSkin.decorations[selectedDecoIdx][prop] = v;
      document.getElementById(valId).textContent = (isFloat ? v.toFixed(2) : v) + (suffix || '');
      resolvedSkin = Spec.resolveSkin(rawSkin);
    });
    el.addEventListener('change', () => { syncSkin(true); commitHistoryNow(); });
  }
  bindDecoSlider('deco-offset-x', 'offsetX', 'deco-offset-x-val', '', false);
  bindDecoSlider('deco-offset-y', 'offsetY', 'deco-offset-y-val', '', false);
  bindDecoSlider('deco-scale', 'scale', 'deco-scale-val', '', true);
  bindDecoSlider('deco-rotation', 'rotation', 'deco-rotation-val', '°', false);

  document.getElementById('btn-deco-center').addEventListener('click', () => {
    if (selectedDecoIdx < 0 || !rawSkin.decorations[selectedDecoIdx]) return;
    rawSkin.decorations[selectedDecoIdx].offsetX = 0;
    syncSkin(true);
  });

  document.getElementById('btn-deco-reset').addEventListener('click', () => {
    if (selectedDecoIdx < 0 || !rawSkin.decorations[selectedDecoIdx]) return;
    const d = rawSkin.decorations[selectedDecoIdx];
    const def = d._defaultPos || { anchor: d.anchor, offsetX: 0, offsetY: 0, scale: 1, rotation: 0 };
    d.anchor = def.anchor;
    d.offsetX = def.offsetX;
    d.offsetY = def.offsetY;
    d.scale = def.scale;
    d.rotation = def.rotation;
    syncSkin(true);
    showToast('已重置配饰位置');
  });

  document.getElementById('btn-clear-decos').addEventListener('click', () => {
    const face = Spec.photoLayer(rawSkin);
    const keep = d => d === face || d.anchor === 'desk';
    if (!rawSkin.decorations?.some(d => !keep(d))) return;
    commitHistoryNow();
    rawSkin.decorations = rawSkin.decorations.filter(keep);
    selectedDecoIdx = -1;
    decoBanner.hidden = true;
    syncSkin(true);
    commitHistoryNow();
    showToast('已摘下穿戴配饰');
  });

  document.querySelectorAll('#deco-category-pills .pill').forEach((btn) => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('#deco-category-pills .pill').forEach((b) => b.classList.toggle('active', b === btn));
      decoFilterCat = btn.dataset.cat;
      const upload = document.getElementById('deco-upload-anchor');
      if (decoFilterCat === 'desk') upload.value = 'desk';
      else if (upload.value === 'desk') upload.value = 'headTop';
      renderDecorationsUI();
      document.getElementById('deco-gallery').scrollLeft = 0;
    });
  });

  // Custom Sticker Upload Dropzone
  const decoUploadZone = document.getElementById('deco-upload-zone');
  const decoFileInput = document.getElementById('deco-file-input');

  async function handleDecorationUpload(file) {
    rawSkin.decorations = rawSkin.decorations || [];
    if (rawSkin.decorations.length >= 8) {
      showToast('最多同时佩戴 8 件配饰，请先摘下一件');
      return;
    }
    const anchor = document.getElementById('deco-upload-anchor').value || 'headTop';
    const removeBg = document.getElementById('deco-upload-remove-bg').checked;
    try {
      const deco = await DecoLib.processUploadedFile(file, { anchor, removeBg });
      deco._defaultPos = { anchor: deco.anchor, offsetX: deco.offsetX, offsetY: deco.offsetY, scale: deco.scale, rotation: deco.rotation };
      if (rawSkin.decorations.length >= 8) return showToast('最多同时佩戴 8 件配饰，请先摘下一件');
      commitHistoryNow();
      rawSkin.decorations.push(DeskProps.place(deco, rawSkin.decorations));
      selectedDecoIdx = rawSkin.decorations.length - 1;
      editingRegionIdx = -1;
      editModeBanner.hidden = true;
      if (pen) exitPen();
      syncSkin(true);
      commitHistoryNow();
      showToast(anchor === 'desk' ? `已摆放「${deco._label}」，拖动可调位置与大小` : `已上传并佩戴「${deco._label}」，拖动可调位置与大小`);
    } catch (err) {
      showToast(err.message || '上传配饰失败');
    }
  }

  document.getElementById('btn-upload-deco').addEventListener('click', (e) => {
    e.stopPropagation();
    decoFileInput.click();
  });
  decoUploadZone.addEventListener('click', () => decoFileInput.click());
  decoFileInput.addEventListener('change', (e) => {
    if (e.target.files && e.target.files[0]) handleDecorationUpload(e.target.files[0]);
    e.target.value = '';
  });
  ['dragenter', 'dragover'].forEach((ev) => {
    decoUploadZone.addEventListener(ev, (e) => {
      e.preventDefault();
      decoUploadZone.classList.add('dragover');
    });
  });
  ['dragleave', 'drop'].forEach((ev) => {
    decoUploadZone.addEventListener(ev, (e) => {
      e.preventDefault();
      decoUploadZone.classList.remove('dragover');
    });
  });
  decoUploadZone.addEventListener('drop', (e) => {
    const file = e.dataTransfer && e.dataTransfer.files && e.dataTransfer.files[0];
    if (file) handleDecorationUpload(file);
  });

  // --- Custom Name-Tag Collar / Badge Maker ---
  function updateNameTagPreview() {
    const img = document.getElementById('nametag-preview-img');
    if (!img || !DecoLib || typeof DecoLib.renderNameTagDecoration !== 'function') return;
    const built = DecoLib.renderNameTagDecoration(currentNameTagBuildInput());
    img.src = built.dataUrl;
  }

  function applyNameTagDecoration(silentToast) {
    if (!DecoLib || typeof DecoLib.renderNameTagDecoration !== 'function') return;
    rawSkin.decorations = rawSkin.decorations || [];
    const decos = rawSkin.decorations;
    const built = DecoLib.renderNameTagDecoration(currentNameTagBuildInput());
    const defaultPos = {
      anchor: built.anchor,
      offsetX: built.offsetX,
      offsetY: built.offsetY,
      scale: built.scale,
      rotation: built.rotation
    };
    const existingIdx = decos.findIndex((d) => d._customNameTag);
    if (existingIdx >= 0) {
      const prev = decos[existingIdx];
      const prevIsTag = prev._nameTagConfig && prev._nameTagConfig.style === 'tag';
      const nextIsTag = built._nameTagConfig.style === 'tag';
      prev._label = built._label;
      prev._nameTagConfig = built._nameTagConfig;
      prev._defaultPos = defaultPos;
      prev.pendant = built.pendant;
      prev.png = built.png;
      if (prevIsTag !== nextIsTag) {
        prev.offsetY = built.offsetY;
        prev.scale = built.scale;
      }
      selectedDecoIdx = existingIdx;
      editingRegionIdx = -1;
      editModeBanner.hidden = true;
      if (pen) exitPen();
      syncSkin(true);
      if (!silentToast) showToast(`已更新「${built._label}」`);
      return;
    }
    if (decos.length >= 8) {
      showToast('最多同时佩戴 8 件配饰，请先摘下一件');
      return;
    }
    decos.push({
      _label: built._label,
      _customNameTag: true,
      _nameTagConfig: built._nameTagConfig,
      _defaultPos: defaultPos,
      pendant: built.pendant,
      png: built.png,
      anchor: built.anchor,
      offsetX: built.offsetX,
      offsetY: built.offsetY,
      scale: built.scale,
      rotation: built.rotation
    });
    selectedDecoIdx = decos.length - 1;
    editingRegionIdx = -1;
    editModeBanner.hidden = true;
    if (pen) exitPen();
    syncSkin(true);
    showToast(`已佩戴「${built._label}」，可直接在小猫身上拖动微调`);
  }

  (function initNameTagMaker() {
    if (!DecoLib || !DecoLib.NAMETAG_THEMES) return;
    const textInput = document.getElementById('nametag-text');
    const subBlock = document.getElementById('nametag-subtitle-block');
    const subInput = document.getElementById('nametag-subtitle');
    const subChips = document.querySelectorAll('#nametag-sub-chips [data-nt-sub]');
    const tagShapeBlock = document.getElementById('nametag-tagshape-block');
    const tagShapePills = document.querySelectorAll('#nametag-tagshape-pills .pill');
    const strapBlock = document.getElementById('nametag-strap-block');
    const strapRange = document.getElementById('nametag-strap-scale');
    const strapVal = document.getElementById('nametag-strap-scale-val');
    const stylePills = document.querySelectorAll('#nametag-style-pills .pill');
    const themeWrap = document.getElementById('nametag-theme-dots');
    const applyBtn = document.getElementById('btn-apply-nametag');
    const syncNameBtn = document.getElementById('btn-sync-skin-name');

    const syncSubtitleVisibility = () => {
      if (subBlock) subBlock.hidden = nameTagState.style !== 'badge';
      if (tagShapeBlock) tagShapeBlock.hidden = nameTagState.style !== 'tag';
      if (strapBlock) strapBlock.hidden = nameTagState.style === 'tag';
    };

    const liveRefreshWornNameTag = () => {
      updateNameTagPreview();
      if ((rawSkin.decorations || []).some((d) => d._customNameTag)) {
        applyNameTagDecoration(true);
      }
    };

    tagShapePills.forEach((btn) => {
      btn.addEventListener('click', () => {
        nameTagState.tagShape = btn.dataset.ntShape || 'pill';
        tagShapePills.forEach((b) => b.classList.toggle('active', b === btn));
        liveRefreshWornNameTag();
      });
    });

    if (strapRange) {
      strapRange.addEventListener('input', () => {
        const v = parseFloat(strapRange.value) || 1.0;
        nameTagState.strapScale = v;
        if (strapVal) strapVal.textContent = `${Math.round(v * 100)}%`;
        updateNameTagPreview();
        if ((rawSkin.decorations || []).some((d) => d._customNameTag)) {
          applyNameTagDecoration(true);
        }
      });
    }

    if (themeWrap) {
      themeWrap.innerHTML = '';
      DecoLib.NAMETAG_THEMES.forEach((t) => {
        const b = document.createElement('button');
        b.type = 'button';
        b.className = 'nametag-theme-btn' + (t.id === nameTagState.theme ? ' active' : '');
        b.dataset.ntTheme = t.id;
        b.setAttribute('aria-pressed', t.id === nameTagState.theme ? 'true' : 'false');
        const dot = document.createElement('span');
        dot.className = 'nametag-theme-swatch';
        dot.style.background = t.strap;
        const lbl = document.createElement('span');
        lbl.textContent = t.label;
        b.appendChild(dot);
        b.appendChild(lbl);
        b.addEventListener('click', () => {
          nameTagState.theme = t.id;
          themeWrap.querySelectorAll('.nametag-theme-btn').forEach((el) => {
            const on = el === b;
            el.classList.toggle('active', on);
            el.setAttribute('aria-pressed', on ? 'true' : 'false');
          });
          liveRefreshWornNameTag();
        });
        themeWrap.appendChild(b);
      });
    }

    if (textInput) {
      textInput.addEventListener('input', () => {
        nameTagState.text = textInput.value.slice(0, 10);
        updateNameTagPreview();
      });
      textInput.addEventListener('keydown', (e) => {
        if (e.key === 'Enter') {
          e.preventDefault();
          applyNameTagDecoration();
        }
      });
    }

    if (subInput) {
      subInput.addEventListener('input', () => {
        nameTagState.subtitle = subInput.value.slice(0, 12);
        updateNameTagPreview();
      });
      subInput.addEventListener('keydown', (e) => {
        if (e.key === 'Enter') {
          e.preventDefault();
          applyNameTagDecoration();
        }
      });
    }

    subChips.forEach((chip) => {
      chip.addEventListener('click', () => {
        const val = chip.dataset.ntSub || '';
        nameTagState.subtitle = val;
        if (subInput) subInput.value = val;
        updateNameTagPreview();
      });
    });

    stylePills.forEach((btn) => {
      btn.addEventListener('click', () => {
        nameTagState.style = btn.dataset.ntStyle || 'collar';
        stylePills.forEach((b) => b.classList.toggle('active', b === btn));
        syncSubtitleVisibility();
        liveRefreshWornNameTag();
      });
    });

    if (applyBtn) applyBtn.addEventListener('click', () => applyNameTagDecoration(false));
    if (syncNameBtn && textInput) {
      syncNameBtn.addEventListener('click', () => {
        const candidate = (rawSkin.name || '').trim().slice(0, 10);
        if (!candidate) return;
        textInput.value = candidate;
        nameTagState.text = candidate;
        updateNameTagPreview();
      });
    }

    syncSubtitleVisibility();
    updateNameTagPreview();
  })();

  // --- Custom CXMT Desk Sign Maker (摆件 · 桌面固定) ---
  function updateDeskSignPreview() {
    const design = DecoLib.renderDeskSignDecoration(deskSignState);
    document.getElementById('desksign-preview-img').src = design.dataUrl;
    return design;
  }

  function applyDeskSignDecoration(live = false) {
    const design = updateDeskSignPreview();
    const items = rawSkin.decorations;
    const index = items.findIndex(d => d._customDeskSign);
    if (index < 0 && live) return;
    if (index < 0 && items.length >= 8) return showToast('最多同时佩戴 8 件配饰，请先摘下一件');
    const {anchor,offsetX,offsetY,scale,rotation,png,_label,_deskSignConfig} = design;
    const defaults = {anchor,offsetX,offsetY,scale,rotation};
    const fields = {_customDeskSign:true, _deskSignConfig, _label, _defaultPos:defaults, png};
    if (!live) commitHistoryNow();
    if (index < 0) items.push(DeskProps.place({...defaults, ...fields}, items));
    else Object.assign(items[index], fields);
    selectedDecoIdx = index < 0 ? items.length - 1 : index;
    editingRegionIdx = -1;
    editModeBanner.hidden = true;
    if (pen) exitPen();
    syncSkin(true);
    if (!live) {
      commitHistoryNow();
      showToast(index < 0 ? `已摆放「${_label}」` : `已更新「${_label}」`);
    }
  }

  (function initDeskSignMaker() {
    if (!DecoLib || !DecoLib.DESKSIGN_THEMES) return;
    const textInput = document.getElementById('desksign-text');
    const textChips = document.querySelectorAll('#desksign-text-chips [data-ds-text]');
    const headerInput = document.getElementById('desksign-header');
    const headerChips = document.querySelectorAll('#desksign-header-chips [data-ds-header]');
    const fontPills = document.querySelectorAll('#desksign-font-pills .pill');
    const themeWrap = document.getElementById('desksign-theme-dots');
    const dotPills = document.querySelectorAll('#desksign-dot-pills .pill');
    const liveRefresh = () => applyDeskSignDecoration(true);
    for (const input of [textInput, headerInput]) {
      input.addEventListener('keydown', e => {
        if (e.key !== 'Enter' || e.isComposing || e.keyCode === 229) return;
        e.preventDefault();
        applyDeskSignDecoration();
      });
    }
    document.getElementById('btn-apply-desksign').addEventListener('click', () => applyDeskSignDecoration());
    updateDeskSignPreview();
    if (themeWrap) {
      themeWrap.innerHTML = '';
      DecoLib.DESKSIGN_THEMES.forEach((t) => {
        const b = document.createElement('button');
        b.type = 'button';
        b.className = 'nametag-theme-btn' + (t.id === deskSignState.theme ? ' active' : '');
        b.dataset.dsTheme = t.id;
        b.setAttribute('aria-pressed', t.id === deskSignState.theme ? 'true' : 'false');
        const dot = document.createElement('span');
        dot.className = 'nametag-theme-swatch';
        dot.style.background = t.id === 'geekDark' ? t.card : t.header;
        const lbl = document.createElement('span');
        lbl.textContent = t.label;
        b.appendChild(dot);
        b.appendChild(lbl);
        b.addEventListener('click', () => {
          deskSignState.theme = t.id;
          themeWrap.querySelectorAll('.nametag-theme-btn').forEach((el) => {
            const on = el === b;
            el.classList.toggle('active', on);
            el.setAttribute('aria-pressed', on ? 'true' : 'false');
          });
          liveRefresh();
        });
        themeWrap.appendChild(b);
      });
    }

    if (textInput) {
      textInput.addEventListener('input', () => {
        deskSignState.text = textInput.value.slice(0, 12);
        liveRefresh();
      });
    }

    textChips.forEach((chip) => {
      chip.addEventListener('click', () => {
        const val = chip.dataset.dsText || '';
        deskSignState.text = val;
        if (textInput) textInput.value = val;
        liveRefresh();
      });
    });

    if (headerInput) {
      headerInput.addEventListener('input', () => {
        deskSignState.header = headerInput.value.slice(0, 14);
        liveRefresh();
      });
    }

    headerChips.forEach((chip) => {
      chip.addEventListener('click', () => {
        const val = chip.dataset.dsHeader || '';
        deskSignState.header = val;
        if (headerInput) headerInput.value = val;
        liveRefresh();
      });
    });

    fontPills.forEach((btn) => {
      btn.addEventListener('click', () => {
        deskSignState.font = btn.dataset.dsFont || 'sans';
        fontPills.forEach((b) => b.classList.toggle('active', b === btn));
        liveRefresh();
      });
    });

    dotPills.forEach((btn) => {
      btn.addEventListener('click', () => {
        deskSignState.dot = btn.dataset.dsDot || 'green';
        dotPills.forEach((b) => b.classList.toggle('active', b === btn));
        liveRefresh();
      });
    });


  })();

  // --- 60fps Interactive Animation Loop ---
  let lastTs = performance.now();
  function lerp(a, b, k) {
    return a + (b - a) * k;
  }

  let editorParked = false;
  window.addEventListener('cat:resume-editor', () => {
    if (editorParked) { editorParked = false; requestAnimationFrame(tick); }
  });
  function tick(ts) {
    if (window.CatStudio?.paused) { editorParked = true; return; }
    const dt = Math.min(0.05, (ts - lastTs) / 1000);
    lastTs = ts;
    animState.time += dt;

    const nowMs = performance.now();
    // Auto-engage scruff drag if pointer held steadily on the cat for > 150ms
    if (live.draggingCat && !live.draggingCat.engaged && nowMs - live.draggingCat.downTime > 150) {
      live.draggingCat.engaged = true;
      setCatDragClasses(true);
    }

    const isDraggingNow = !!(live.draggingCat && live.draggingCat.engaged) || currentPose === 'drag';
    const isEditingNow = editingRegionIdx >= 0 || !!pen || !!draggingDeco;

    // Smoothly apply / spring-return the page-level drag translation of the cat canvas (in hero mode only; floating mode repositions .stage-column directly)
    if (!isFloatingPetMode() && live.draggingCat && live.draggingCat.engaged) {
      catCanvas.style.transform = `translate3d(${live.dragOffsetX.toFixed(1)}px, ${live.dragOffsetY.toFixed(1)}px, 0)`;
    } else if (!isFloatingPetMode() && (Math.abs(live.dragOffsetX) > 0.4 || Math.abs(live.dragOffsetY) > 0.4)) {
      const springK = Math.min(1, dt * 13);
      live.dragOffsetX = lerp(live.dragOffsetX, 0, springK);
      live.dragOffsetY = lerp(live.dragOffsetY, 0, springK);
      catCanvas.style.transform = `translate3d(${live.dragOffsetX.toFixed(1)}px, ${live.dragOffsetY.toFixed(1)}px, 0)`;
    } else if (catCanvas.style.transform) {
      live.dragOffsetX = 0;
      live.dragOffsetY = 0;
      catCanvas.style.transform = '';
      setCatDragClasses(false);
    }
    if (isFloatingPetMode() && !(live.draggingCat && live.draggingCat.engaged)) {
      setCatDragClasses(false);
    }

    // Decay live petting & hunting energy
    live.petHead = Math.max(0, live.petHead - dt * 0.55);
    live.petBody = Math.max(0, live.petBody - dt * 0.55);
    live.huntEnergy = Math.max(0, live.huntEnergy - dt * 0.85);

    if(levelDirty)previewLevel();
    const activeSkinForTick = penPreviewSkin || resolvedSkin;
    const isDouniTick = activeSkinForTick && (activeSkinForTick.renderStyle === 'douni' || activeSkinForTick.typingStyle === 'douni');

    // Keep held physical keys glowing & update paws
    const heldCaps = Array.from(pressedKeyCaps.values());
    for (const cap of heldCaps) {
      animState.keyGlow[cap.id] = 1.0;
    }

    // Decay released key glow
    for (const k of Object.keys(animState.keyGlow)) {
      const stillHeld = heldCaps.some((c) => c.id === k);
      if (!stillHeld) {
        animState.keyGlow[k] = Math.max(0, animState.keyGlow[k] - dt * 3.8);
        if (animState.keyGlow[k] <= 0.01) delete animState.keyGlow[k];
      }
    }

    // Tail wag speed responds to live hunting excitement
    const liveHunting = live.huntEnergy > 0.25 || currentPose === 'hunt';
    if (!isEditingNow) animState.tailPhase += dt * (liveHunting ? 5.2 : 2.2);

    // Idle sleepiness after 18s without input (wakes immediately on any key/mouse activity)
    const idleSec = (nowMs - live.lastActivity) / 1000;
    const isLiveSleeping = !isEditingNow && !isDraggingNow && heldCaps.length === 0 && idleSec > 18;

    // Natural blinking when awake & not pet-closed
    if (!isLiveSleeping && live.petHead < 0.35 && currentPose !== 'petHead' && currentPose !== 'sleep') {
      if (animState.time >= nextBlinkAt) {
        const elapsed = animState.time - nextBlinkAt;
        if (elapsed < 0.08) animState.blinkProgress = elapsed / 0.08;
        else if (elapsed < 0.17) animState.blinkProgress = 1 - (elapsed - 0.08) / 0.09;
        else {
          animState.blinkProgress = 0;
          nextBlinkAt = animState.time + 2.6 + Math.random() * 2.8;
        }
      }
    } else {
      animState.blinkProgress = lerp(animState.blinkProgress, 0, dt * 10);
    }

    // Live pose targets
    let tYaw = pointerTarget.active ? pointerTarget.yaw : Math.sin(animState.time * 0.7) * 0.12;
    let tPitch = pointerTarget.active ? pointerTarget.pitch : 0;
    let tGazeX = pointerTarget.active ? pointerTarget.gazeX : Math.sin(animState.time * 0.7) * 0.15;
    let tGazeY = pointerTarget.active ? pointerTarget.gazeY : 0;
    let tHunt = 0, tPetH = 0, tPetB = 0, tSleep = 0, tEarFold = 0, tHind = 0, tSquash = 1, tHeadY = 0;

    let effectivePose = 'idle';
    animState.tailTypingTarget = 0;
    if (isEditingNow) {
      tYaw = 0; tPitch = 0; tGazeX = 0; tGazeY = 0;
    } else if (isDraggingNow) {
      effectivePose = 'drag';
      tYaw = 0; tPitch = 0;
      animState.leftPawActive = false;
      animState.rightPawActive = false;
    } else if (currentPose !== 'idle') {
      effectivePose = currentPose;
      if (currentPose === 'hunt') { tHunt = 1; tSquash = 0.90; tHeadY = 8; tEarFold = 0.45; }
      else if (currentPose === 'petHead') {
        tPetH = 1; tEarFold = 0.78; tSquash = 0.95; tHeadY = 3;
        animState.leftPawActive = false; animState.rightPawActive = false;
      } else if (currentPose === 'petBody') {
        tPetB = 0.85; tEarFold = 0.45; tSquash = 0.96;
      } else if (currentPose === 'sleep') {
        tSleep = 1; tPitch = 0.35; tHeadY = 6; tEarFold = 0.32;
        animState.leftPawActive = false; animState.rightPawActive = false;
      } else if (currentPose === 'dizzy') {
        tYaw = 0; tPitch = 0; tEarFold = 0.36;
        animState.leftPawActive = false; animState.rightPawActive = false;
      } else if (currentPose === 'hindFoot') {
        // 3-key hind foot kick + 4-key tail typing combo demo (uncrossed for clear leg visibility!)
        tHind = 1;
        animState.hindFoot = Renderer.screenQuadPoint(0.76, 0.58);
        if (!isDouniTick) {
          animState.leftPaw = Renderer.screenQuadPoint(0.24, 0.54);
          animState.rightPaw = Renderer.screenQuadPoint(0.48, 0.42);
          animState.leftPawActive = true;
          animState.rightPawActive = true;
          animState.tailTypingTarget = 1;
          animState.tailTipGoal = Renderer.screenQuadPoint(0.90, 0.34);
          animState.keyGlow['2_3'] = 0.9;
          animState.keyGlow['1_6'] = 0.9;
          animState.keyGlow['2_10'] = 0.9;
          animState.keyGlow['1_12'] = 0.9;
        }
      } else if (currentPose === 'typing') {
        typingTimer += dt;
        if (typingTimer > (isDouniTick ? 0.17 : 0.22)) { typingTimer = 0; triggerRandomKeyTap(); }
        tPitch = 0.28;
      } else if (currentPose === 'anger') {
        typingTimer += dt;
        if (typingTimer > 0.12) { typingTimer = 0; triggerRandomKeyTap(); }
        tPitch = 0.26;
        tSquash = 0.95;
        tEarFold = 0.26;
      } else if (currentPose === 'tablet') {
        tYaw = -0.22;
        tPitch = 0.22;
        animState.rightPawActive = false;
      }
    } else {
      // Full live interactive mode!
      const recentKey = heldCaps.length > 0 || (nowMs - live.lastKeyTime < 220);
      const recentMouse = nowMs - live.lastMouseClickTime < 340;
      if (recentKey) {
        effectivePose = 'typing';
        tPitch = Math.max(tPitch, 0.22);
        tSquash = 0.97;
      }
      if (!recentKey && !recentMouse) {
        animState.leftPawActive = false;
        animState.rightPawActive = false;
      } else if (recentMouse && !recentKey) {
        animState.rightPawActive = false;
      }
      // 3+ simultaneous keys -> 3rd hind foot kick easter egg!
      if (heldCaps.length >= 3 && !isDouniTick) {
        const thirdCap = heldCaps[2];
        const su = 1 - (thirdCap.xUnits + thirdCap.widthUnits * 0.5);
        const sv = 1 - (thirdCap.row + 0.5) / 5;
        animState.hindFoot = Renderer.screenQuadPoint(su, sv);
        tHind = 1;
      }
      // 4+ simultaneous keys -> tail sweeps forward to press the 4th key!
      if (heldCaps.length >= 4 && !isDouniTick) {
        const fourthCap = heldCaps[3];
        const su4 = 1 - (fourthCap.xUnits + fourthCap.widthUnits * 0.5);
        const sv4 = 1 - (fourthCap.row + 0.5) / 5;
        animState.tailTipGoal = Renderer.screenQuadPoint(su4, sv4);
        animState.tailTypingTarget = 1;
      }
      // Petting
      if (live.petHead > 0.08) {
        tPetH = live.petHead;
        tEarFold = Math.max(tEarFold, live.petHead * 0.78);
        tSquash = Math.min(tSquash, 1 - live.petHead * 0.05);
        tHeadY = Math.max(tHeadY, live.petHead * 3);
      }
      if (live.petBody > 0.08) {
        tPetB = live.petBody;
        tEarFold = Math.max(tEarFold, live.petBody * 0.45);
        tSquash = Math.min(tSquash, 1 - live.petBody * 0.04);
      }
      // Hunting boba eyes on rapid mouse shake
      if (live.huntEnergy > 0.12 && live.petHead < 0.25) {
        tHunt = live.huntEnergy;
        tSquash = Math.min(tSquash, 1 - live.huntEnergy * 0.10);
        tHeadY = Math.max(tHeadY, live.huntEnergy * 7);
        tEarFold = Math.max(tEarFold, live.huntEnergy * 0.45);
      }
      // Natural idle nap
      if (isLiveSleeping) {
        tSleep = Math.min(1, (idleSec - 18) / 3.0);
        tPitch = 0.35 * tSleep;
        tHeadY = 6 * tSleep;
        tEarFold = 0.32 * tSleep;
      }
    }

    const k = Math.min(1, dt * 9);
    animState.headYaw = lerp(animState.headYaw, tYaw, k);
    animState.headPitch = lerp(animState.headPitch, tPitch, k);
    animState.headTilt = lerp(animState.headTilt, tYaw * 0.06, k);
    animState.bodyTilt = lerp(animState.bodyTilt, tYaw * 0.04, k);
    animState.eyeGazeX = lerp(animState.eyeGazeX, tGazeX, k);
    animState.eyeGazeY = lerp(animState.eyeGazeY, tGazeY, k);
    animState.huntIntensity = lerp(animState.huntIntensity, tHunt, k);
    animState.petHead = lerp(animState.petHead, tPetH, k);
    animState.petBody = lerp(animState.petBody, tPetB, k);
    animState.sleepiness = lerp(animState.sleepiness, tSleep, k);
    animState.earFold = lerp(animState.earFold, tEarFold, k);
    animState.earTwitch = lerp(animState.earTwitch, 0, dt * 7);
    animState.bodySquash = lerp(animState.bodySquash, tSquash, k);
    animState.headOffsetY = lerp(animState.headOffsetY, tHeadY, k);
    animState.hindFootActive = lerp(animState.hindFootActive, tHind, k);
    animState.mouseOffsetX = lerp(animState.mouseOffsetX, 0, dt * 4);
    animState.mouseOffsetY = lerp(animState.mouseOffsetY, 0, dt * 4);

    const freezeForRegion = editingRegionIdx >= 0 || !!pen;
    Renderer.stepPhysicsExtras(animState, activeSkinForTick, freezeForRegion ? 'idle' : (effectivePose === 'idle' && currentPose !== 'idle' ? currentPose : effectivePose), dt);

    if (!animState.leftPawActive) {
      animState.leftPaw.x = lerp(animState.leftPaw.x, Renderer.LEFT_PAW_REST.x, k);
      animState.leftPaw.y = lerp(animState.leftPaw.y, Renderer.LEFT_PAW_REST.y, k);
    }
    if (!animState.rightPawActive) {
      animState.rightPaw.x = lerp(animState.rightPaw.x, Renderer.RIGHT_PAW_REST.x, k);
      animState.rightPaw.y = lerp(animState.rightPaw.y, Renderer.RIGHT_PAW_REST.y, k);
    }

    lastRenderTransforms = Renderer.drawScene(catCtx, penPreviewSkin || resolvedSkin, animState, {
      kbTheme,
      eyeTheme,
      overrideSkinIris,
      whiteOutline: showWhiteOutline,
      editRegion: editingRegionIdx >= 0 ? rawSkin.regions[editingRegionIdx] : null,
      editDecorationIndex: selectedDecoIdx,
      skeletonOverlay: window.KuroExplodedStudio ? window.KuroExplodedStudio.getSkeletonOverlayState() : null,
      pen: pen ? {
        space: pen.space,
        anchors: pen.anchors,
        stage: pen.stage,
        hover: pen.stage === 'draw' && !pen.drag ? pen.hover : null,
        closeHint: pen.closeHint,
        ends: pen.ends,
        mirror: pen.mirror,
        freehand: pen.freehand && pen.freehand.length ? pen.freehand : null,
        freehandClosed: pen.mode === 'brushFill'
      } : null
    });

    positionDecorationRemoveButton();
    requestAnimationFrame(tick);
  }

  function switchTab(target) {
    const scope = document.getElementById('drawer-more') || document;
    scope.querySelectorAll('.tab-btn').forEach((b) => b.classList.toggle('active', b.dataset.tab === target));
    scope.querySelectorAll('.tab-panel').forEach((p) => p.classList.toggle('active', p.id === `tab-${target}`));
  }

  // Shared between the preview and the local drawing tools.
  window.KuroWorkshopAPI = {
    getRawSkin: () => rawSkin,
    getResolvedSkin: () => resolvedSkin,
    applyPaletteChange,
    getExportObject: () => buildExportObjectWithPreview(),
    getExportJson: () => JSON.stringify(buildExportObjectWithPreview(), null, 2),
    loadExternalSkin: (specObj, badgeText) => {
      const check = Spec.validateRawSkin(specObj);
      if (!check.ok) {
        showToast('载入失败：' + check.error);
        return false;
      }
      loadSkin(deepClone(specObj), badgeText || `皮肤 · ${specObj.name}`, `已在工坊打开「${specObj.name}」`);
      return true;
    },
    enableVectorEditing: () => {
      if (!usesPixelLayers) return true;
      showToast('当前原稿含透明纸贴图，请打开模板或色块皮肤后使用兼容画笔。');
      return false;
    },
    preparePixelWorkspace,
    isPixelEditing: () => usesPixelLayers,
    switchTab,
    showToast,
    commitHistoryNow,
    syncSkin: (pushHist, syncOpts) => syncSkin(pushHist, syncOpts),
    refreshFloatingPet: applyFloatingPetLayout,
    undo: () => { undo(); },
    redo: () => { redo(); },
    exportSkin: () => { const b = document.getElementById('btn-export'); if (b) b.click(); },
    getEyeTheme: () => eyeTheme,
    getOverrideSkinIris: () => overrideSkinIris,
    setEyeOpacity,
    getEyeOpacity,
    setPose: (p) => { setWorkshopPose(p || 'idle'); },
    getKeyboardThemeId: () => kbTheme
  };

  function setWorkshopPose(pose) {
    currentPose = pose || 'idle';
    live.lastActivity = performance.now();
    if (currentPose === 'idle') {
      animState._dizzyTimer = 0;
      animState._fastMouseDuration = 0;
    }
    const bar = document.getElementById('stage-pose-bar');
    if (bar) {
      bar.querySelectorAll('.pose-pill[data-pose]').forEach((btn) => {
        btn.classList.toggle('active', btn.dataset.pose === currentPose);
      });
    }
  }

  const btnWhiteOutline = document.getElementById('btn-toggle-white-outline');
  if (btnWhiteOutline) {
    btnWhiteOutline.addEventListener('click', () => {
      showWhiteOutline = !showWhiteOutline;
      btnWhiteOutline.classList.toggle('active', showWhiteOutline);
      renderTurnCheck();
    });
  }

  // 转头检查: left turn / front / right turn side by side at the desktop pet's full yaw (headYaw ±1),
  // so patterns that don't follow the head (e.g. legacy 头壳) show up without wiggling the mouse.
  // (syncSkin calls renderTurnCheck, possibly before this point runs, so it looks everything up itself.)
  function renderTurnCheck() {
    const modal = document.getElementById('turn-check-modal');
    const turnCheck = document.getElementById('turn-check');
    if (!modal || modal.hidden || !turnCheck) return;
    if (!renderTurnCheck.scratch) {
      renderTurnCheck.scratch = document.createElement('canvas');
      renderTurnCheck.scratch.width = 720;
      renderTurnCheck.scratch.height = 640;
    }
    const turnScratch = renderTurnCheck.scratch;
    const skin = penPreviewSkin || resolvedSkin;
    const sctx = turnScratch.getContext('2d');
    turnCheck.querySelectorAll('canvas').forEach((cv, i) => {
      const yaw = [-1, 0, 1][i];
      const st = Renderer.createDefaultState();
      st.headYaw = yaw;
      st.eyeGazeX = yaw;
      Renderer.drawScene(sctx, skin, st, { kbTheme, eyeTheme, overrideSkinIris, whiteOutline: showWhiteOutline });
      const c = cv.getContext('2d');
      c.clearRect(0, 0, cv.width, cv.height);
      c.drawImage(turnScratch, 168, 12, 400, 400, 0, 0, cv.width, cv.height);
    });
  }

  const turnCheckModal = document.getElementById('turn-check-modal');
  const openTurnCheckModal = () => {
    if (!turnCheckModal) return;
    turnCheckModal.hidden = false;
    renderTurnCheck();
  };
  const closeTurnCheckModal = () => {
    if (turnCheckModal) turnCheckModal.hidden = true;
  };
  const btnTurnCheck = document.getElementById('btn-turn-check');
  const btnTurnCheckHero = document.getElementById('btn-turn-check-hero');
  const btnCloseTurnCheck = document.getElementById('btn-close-turn-check');
  if (btnTurnCheck) btnTurnCheck.addEventListener('click', openTurnCheckModal);
  if (btnTurnCheckHero) btnTurnCheckHero.addEventListener('click', openTurnCheckModal);
  if (btnCloseTurnCheck) btnCloseTurnCheck.addEventListener('click', closeTurnCheckModal);
  if (turnCheckModal) {
    turnCheckModal.addEventListener('click', (e) => { if (e.target === turnCheckModal) closeTurnCheckModal(); });
  }

  // In-page MIT License modal (prevents extensionless ./LICENSE download on Windows file://)
  const licenseModal = document.getElementById('license-modal');
  const btnCloseLicense = document.getElementById('btn-close-license');
  const openLicenseModal = (e) => {
    if (e) e.preventDefault();
    if (licenseModal) licenseModal.hidden = false;
    const creditPop = document.getElementById('credit-popover');
    const creditBtn = document.getElementById('btn-open-credit');
    if (creditPop) creditPop.hidden = true;
    if (creditBtn) creditBtn.setAttribute('aria-expanded', 'false');
  };
  const closeLicenseModal = () => {
    if (licenseModal) licenseModal.hidden = true;
  };
  document.querySelectorAll('[data-open-license]').forEach((el) => {
    el.addEventListener('click', openLicenseModal);
  });
  if (btnCloseLicense) btnCloseLicense.addEventListener('click', closeLicenseModal);
  if (licenseModal) {
    licenseModal.addEventListener('click', (e) => { if (e.target === licenseModal) closeLicenseModal(); });
  }
  document.addEventListener('keydown', (e) => {
    if (e.key === 'Escape') {
      if (licenseModal && !licenseModal.hidden) closeLicenseModal();
      if (turnCheckModal && !turnCheckModal.hidden) closeTurnCheckModal();
    }
  });

  // Floating desktop pet toolbar, resize handle, settings popover, and minimize bubble
  (() => {
    const resizeBtn = document.getElementById('btn-pet-resize');
    const settingsBtn = document.getElementById('btn-pet-settings');
    const settingsPop = document.getElementById('floating-pet-settings');
    const minBtn = document.getElementById('btn-pet-minimize');
    const bubble = document.getElementById('floating-pet-bubble');
    const smallerBtn = document.getElementById('btn-pet-smaller');
    const largerBtn = document.getElementById('btn-pet-larger');
    const resetPosBtn = document.getElementById('btn-pet-reset-pos');

    if (settingsBtn && settingsPop) {
      settingsBtn.addEventListener('click', (e) => {
        e.stopPropagation();
        settingsPop.hidden = !settingsPop.hidden;
        settingsBtn.classList.toggle('active', !settingsPop.hidden);
        settingsBtn.setAttribute('aria-expanded', String(!settingsPop.hidden));
        if (stageColumn) stageColumn.classList.toggle('is-floating-active', !settingsPop.hidden);
      });
      document.addEventListener('click', (e) => {
        if (!settingsPop.hidden && !settingsPop.contains(e.target) && e.target !== settingsBtn) {
          settingsPop.hidden = true;
          settingsBtn.classList.remove('active');
          settingsBtn.setAttribute('aria-expanded', 'false');
          if (stageColumn) stageColumn.classList.remove('is-floating-active');
        }
      });
      document.addEventListener('keydown', (e) => {
        if (e.key === 'Escape' && !settingsPop.hidden) {
          settingsPop.hidden = true;
          settingsBtn.classList.remove('active');
          settingsBtn.setAttribute('aria-expanded', 'false');
          if (stageColumn) stageColumn.classList.remove('is-floating-active');
        }
      });
    }

    if (minBtn) {
      minBtn.addEventListener('click', () => {
        petLayout.minimized = true;
        if (settingsPop) settingsPop.hidden = true;
        applyFloatingPetLayout();
        savePetLayout();
      });
    }
    if (bubble) {
      bubble.addEventListener('click', () => {
        petLayout.minimized = false;
        applyFloatingPetLayout();
        savePetLayout();
      });
    }
    if (smallerBtn) {
      smallerBtn.addEventListener('click', () => {
        petLayout.width = Spec.clamp(petLayout.width - 28, 136, 480);
        applyFloatingPetLayout();
        savePetLayout();
      });
    }
    if (largerBtn) {
      largerBtn.addEventListener('click', () => {
        petLayout.width = Spec.clamp(petLayout.width + 28, 136, 480);
        applyFloatingPetLayout();
        savePetLayout();
      });
    }
    if (resetPosBtn) {
      resetPosBtn.addEventListener('click', () => {
        petLayout = defaultPetLayout();
        applyFloatingPetLayout();
        savePetLayout();
      });
    }

    if (resizeBtn) {
      let resizing = null;
      resizeBtn.addEventListener('pointerdown', (e) => {
        e.preventDefault();
        e.stopPropagation();
        const r = stageColumn.getBoundingClientRect();
        resizing = { pointerId: e.pointerId, startX: e.clientX, startY: e.clientY, startW: r.width };
        try { resizeBtn.setPointerCapture(e.pointerId); } catch (_) {}
        stageColumn.classList.add('is-floating-active');
      });
      resizeBtn.addEventListener('pointermove', (e) => {
        if (!resizing || e.pointerId !== resizing.pointerId) return;
        const delta = Math.max(e.clientX - resizing.startX, (e.clientY - resizing.startY) * (360 / 320));
        petLayout.width = Spec.clamp(resizing.startW + delta, 136, 480);
        applyFloatingPetLayout();
      });
      const finishResize = (e) => {
        if (!resizing || e.pointerId !== resizing.pointerId) return;
        resizing = null;
        stageColumn.classList.remove('is-floating-active');
        savePetLayout();
      };
      resizeBtn.addEventListener('pointerup', finishResize);
      resizeBtn.addEventListener('pointercancel', finishResize);
    }

    if (stageColumn) {
      stageColumn.addEventListener('wheel', (e) => {
        if (!isFloatingPetMode() || !(e.ctrlKey || e.altKey)) return;
        e.preventDefault();
        petLayout.width = Spec.clamp(petLayout.width + (e.deltaY < 0 ? 18 : -18), 136, 480);
        applyFloatingPetLayout();
        savePetLayout();
      }, { passive: false });
      window.addEventListener('resize', () => {
        if (isFloatingPetMode()) applyFloatingPetLayout();
      });
    }
  })();

  // Boot: restore the local draft, and distinguish vector drafts from edited pixel layers.
  if (PixelLayers) {
    PixelLayers.setRawSkinGetter(skinForLayerProject);
    PixelLayers.onChange((kind) => {
      if(kind==='undoToVector')usesPixelLayers=false;
      if(kind==='redoToCoat')usesPixelLayers=true;
      if(['undo','redo','undoToVector','redoToCoat'].includes(kind) && smartMode() && fittingPhoto()){
        coatApplied=null;
        if(pendingCoat && !coatCard.hidden) {
          coatButton.hidden=false;
          coatNote.textContent='预览只在确认后替换身体花纹。';
          document.getElementById('photo-body-title').textContent='身体预览';
        }
      }
      if (!loadingPixelWorkspaces && ['paint', 'layers', 'commit', 'options'].includes(kind)) {
        keepEditedPhotoBody();
        usesPixelLayers = true;
        history.redo.length = 0;
      }
      updateHistoryButtons();
    });
    preparePixelWorkspace();
    PixelLayers.loadFromIndexedDB().then(async (savedProj) => {
      if (savedProj && savedProj.parts) {
        await restoreLayerProject(savedProj);
        syncSkin();
        commitHistoryNow();
      }
    });
  }
  syncSkin();
  commitHistoryNow();
  updateHistoryButtons();
  loadTemplatesUI();
  window.CatEditorReady = true;
  requestAnimationFrame(tick);
})();
