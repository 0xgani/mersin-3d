import {
  boot, load, phone, qualityTier, qualityRecovered,
  confirmBoot, fallbackQuality, setQualityTier, takeResume,
} from './bridge.mjs';

const $ = id => document.getElementById(id);
const world = $('world');
const presets = [...$('daylight').children];
const locations = [
  ['Mersin Sahil', 'Yenişehir'], ['Mersin Marina', 'Yenişehir'],
  ['Mersin Skyline', 'Yenişehir'], ['Mertim', 'Akdeniz'],
  ['Forum Mersin', 'Yenişehir'], ['Sayapark', 'Akkent'],
  ['Muğdat Camii', 'Yenişehir'], ['Soli Pompeiopolis', 'Mezitli'],
  ['Open Sea', 'Mediterranean'], ['Kızkalesi', 'Erdemli'],
  ['Kızkalesi from above', 'Erdemli'], ['Forum Street', 'Yenişehir'],
  ['Castle waters', 'Kızkalesi'], ['Forum Atrium', 'Yenişehir'], ['Forum Square', 'Yenişehir'],
  ['Sayapark Yeni Meydan', 'Akkent'], ['Sayapark Gallery', 'Akkent'],
  ['Sayapark Atrium', 'Akkent'], ['Sayapark Food Court', 'Akkent'],
  ['Seafront Apartments', 'Yenişehir']
];
const island = id => id === 9 || id === 10 || id === 12;
let engine, place = 0, mainland = 0, dayPreset = 1, busy = true, heading = 0, arrival;
let focusButton, stableFrames = 0;
function close() {
  if (!focusButton) return;
  $(focusButton.getAttribute('aria-controls')).hidden = true;
  focusButton.setAttribute('aria-expanded', 'false');
  focusButton = null;
}
for (const button of document.querySelectorAll('[aria-controls]')) {
  button.onclick = () => {
    const opening = focusButton !== button;
    close();
    if (opening) {
      focusButton = button;
      button.setAttribute('aria-expanded', 'true');
      const panel = $(button.getAttribute('aria-controls'));
      panel.hidden = false;
      panel.scrollTop = 0;
    }
  };
}
document.addEventListener('pointerdown', e => {
  if (!e.target.closest('.panel, [aria-controls]')) close();
});

function updateLocation(id) {
  place = id;
  arrival = null;
  if (!island(id)) mainland = id;
  $('back').hidden = !island(id);
  $('title').textContent = locations[id][0];
  $('district').textContent = locations[id][1];
  $('district').lang = id === 8 ? 'en' : 'tr';
  for (const b of $('places').querySelectorAll('button'))
    b.setAttribute('aria-current', String(+b.dataset.id === id));
  $('island').querySelector('small').textContent = island(id) ? 'Erdemli' : 'Teleport';
}
function error(message) {
  busy = true;
  $('loading').hidden = false;
  $('retry').hidden = false;
  $('progress').hidden = true;
  $('status').textContent = message;
}
$('retry').onclick = () => location.reload();
world.addEventListener('webglcontextlost', () => {
  if (fallbackQuality())
    error('Graphics context lost at this quality level. Reload to open in Standard quality.');
  else
    error('Graphics context lost. Reload to restart the explorer.');
});
async function visit(id) {
  if (busy) return;
  close();
  resetInput();
  busy = true;
  if (island(id) !== island(place)) {
    $('status').textContent = island(id) ? 'Crossing to Kızkalesi…' : 'Returning to Mersin…';
    $('loading').hidden = false;
    await new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve)));
    try {
      await load(engine, island(id), id);
    } catch (err) {
      console.error(err);
      error('Could not load this area. Check your connection and reload.');
      return;
    }
  } else engine._visit(id);
  updateLocation(id);
  busy = false;
  $('loading').hidden = true;
  world.focus();
}
for (const id of [0, 19, 1, 2, 8, 3, 4, 11, 13, 14, 5, 15, 16, 17, 18, 6, 7, 9, 10]) {
  const b = document.createElement('button');
  b.dataset.id = id;
  if (island(id)) b.innerHTML = '<svg><use href="#castle"/></svg>';
  b.append(locations[id][0]);
  const district = document.createElement('small');
  district.textContent = locations[id][1];
  b.append(district);
  b.onclick = () => visit(id);
  $(island(id) ? 'island' : 'destinations').append(b);
}
$('back').onclick = () => visit(mainland);
$('reset').onclick = () => visit(place);
$('waterline').onclick = () => visit(island(place) ? 12 : 8);
$('compass').onclick = () => engine._turn(-heading * Math.PI / 180, 0);
presets.forEach((button, i) => button.onclick = () => {
  dayPreset = i;
  engine._day(i);
  presets.forEach(b => b.setAttribute('aria-pressed', String(b === button)));
});
$('swell').oninput = () => {
  const value = +$('swell').value;
  engine._swell(value / 100);
  $('level').textContent = value < 55 ? 'Calm' : value < 85 ? 'Gentle' :
    value < 120 ? 'Rolling' : value < 145 ? 'Rough' : 'High waves';
};
for (const button of document.querySelectorAll('[data-level]')) button.onclick = () => {
  $('swell').value = button.dataset.level;
  $('swell').oninput();
};
$('screen').hidden = !document.fullscreenEnabled;
if (phone) {
  $('quality-btn').hidden = false;
  $('quality-note').hidden = !qualityRecovered;
  for (const button of $('tiers').querySelectorAll('button')) {
    const t = +button.dataset.tier;
    button.setAttribute('aria-pressed', String(t === qualityTier));
    button.onclick = () => {
      if (t === qualityTier) close();
      else setQualityTier(t, {place, day: dayPreset, swell: +$('swell').value});
    };
  }
}
$('screen').onclick = () => document.fullscreenElement ? document.exitFullscreen() :
  document.documentElement.requestFullscreen();
document.onfullscreenchange = () => {
  const full = document.fullscreenElement;
  $('screen').title = full ? 'Exit fullscreen' : 'Enter fullscreen';
  $('screen').setAttribute('aria-label', $('screen').title);
  $('screen').querySelector('use').setAttribute('href', full ? '#shrink' : '#expand');
};

// Browsers supply pointer, keyboard and touch events. Camera motion and
// the simulation advance together on the C++ side of the boundary.
const pressed = new Set(), points = new Map();
let stickX = 0, stickY = 0, vertical = 0;
function resetInput() {
  points.clear();
  pressed.clear();
  $('stick').firstChild.style.transform = '';
  stickX = stickY = vertical = 0;
}
window.addEventListener('blur', resetInput);
document.addEventListener('visibilitychange', resetInput);
document.addEventListener('keydown', event => {
  if (!engine || busy || event.metaKey || event.ctrlKey || event.altKey) return;
  if (event.code === 'Escape') {
    focusButton?.focus();
    close();
    $('hud').hidden = false;
    return;
  }
  if (event.target.tagName === 'INPUT' && event.code.startsWith('Arrow')) return;
  if (!event.repeat && event.code === 'KeyR') return visit(place);
  if (!event.repeat && event.code === 'KeyH') {
    close();
    $('hud').hidden = !$('hud').hidden;
    world.focus();
  }
  if (event.code.startsWith('Arrow')) event.preventDefault();
  pressed.add(event.code);
});
document.addEventListener('keyup', e => pressed.delete(e.code));
world.addEventListener('wheel', e => {
  e.preventDefault();
  if (!busy) engine._zoom(Math.max(-3, Math.min(3, -e.deltaY * (e.deltaMode ? .34 : .012))));
}, {passive:false});
world.onpointerdown = e => {
  if (busy) return;
  world.setPointerCapture(e.pointerId);
  points.set(e.pointerId, e);
};
world.onpointermove = e => {
  const old = points.get(e.pointerId);
  if (!old) return;
  points.set(e.pointerId, e);
  if (points.size === 1) {
    const sensitivity = 1.9 / Math.max(innerHeight, 480);
    engine._turn((e.clientX - old.clientX) * sensitivity, (e.clientY - old.clientY) * sensitivity);
  } else if (points.size === 2) {
    const other = [...points.values()].find(p => p.pointerId !== e.pointerId);
    const span = p => Math.hypot(p.clientX - other.clientX, p.clientY - other.clientY);
    engine._zoom((span(e) - span(old)) * .06);
  }
};
world.onlostpointercapture = e => points.delete(e.pointerId);
$('stick').onpointerdown = e => {
  $('stick').setPointerCapture(e.pointerId);
  steer(e);
};
function steer(e) {
  const stick = $('stick'), box = stick.getBoundingClientRect();
  const x = e.clientX - box.x - box.width / 2, y = e.clientY - box.y - box.height / 2;
  const scale = Math.max(27, Math.hypot(x, y));
  stickX = x / scale;
  stickY = -y / scale;
  stick.firstChild.style.transform = 'translate(' + stickX * 25 + 'px,' + -stickY * 25 + 'px)';
}
$('stick').onpointermove = e => {
  if ($('stick').hasPointerCapture(e.pointerId)) steer(e);
};
$('stick').onlostpointercapture = () => {
  stickX = stickY = 0;
  $('stick').firstChild.style.transform = '';
};
for (const button of $('lift').children) {
  button.onpointerdown = e => {
    button.setPointerCapture(e.pointerId);
    vertical = button === $('lift').firstChild ? 1 : -1;
  };
  button.onlostpointercapture = () => { vertical = 0; };
}

const key = (code, alt) => Number(pressed.has(code) || pressed.has(alt));
let last, samples = 0, total = 0, quality = 1;
function frame(now) {
  const dt = last ? (now - last) * .001 : 0;
  last = now;
  if (!busy) {
    if (dt > 0 && dt < 1) {
      total += dt;
      if (++samples === 45) {
        if (total > 1.75) quality = Math.max(.55, quality - .15);
        else if (total < .92) quality = Math.min(1, quality + .05);
        total = samples = 0;
      }
    }
    const maxPixels = qualityTier === 2 ? 550000 : qualityTier === 1 ? 1250000 : 2304000;
    const maxDpr = qualityTier === 2 ? Math.min(devicePixelRatio, 1.35)
      : qualityTier === 1 ? Math.min(devicePixelRatio, 2) : devicePixelRatio;
    const scale = quality * Math.min(maxDpr, Math.sqrt(maxPixels / (innerWidth * innerHeight)));
    const w = Math.max(1, Math.round(innerWidth * scale)), h = Math.max(1, Math.round(innerHeight * scale));
    if (world.width !== w || world.height !== h) {
      world.width = w;
      world.height = h;
    }
    engine._moveCamera(stickX + key('KeyD','ArrowRight') - key('KeyA','ArrowLeft'),
      vertical + key('KeyE') - key('KeyQ'), stickY + key('KeyW','ArrowUp') - key('KeyS','ArrowDown'),
      key('ShiftLeft','ShiftRight'));
    const ptr = engine._frame(dt, w, h) / 4;
    if (stableFrames < 2 && ++stableFrames === 2) confirmBoot();
    const state = engine.HEAPF32;
    const x = state[ptr], y = state[ptr+1], z = state[ptr+2];
    if (heading !== state[ptr+3]) {
      heading = state[ptr+3];
      $('dial').setAttribute('transform', 'rotate(' + -heading + ')');
    }
    const altitude = Math.round(y) + ' m';
    if ($('altitude').textContent !== altitude) $('altitude').textContent = altitude;
    if (!arrival) arrival = [x,z];
    const far = Math.hypot(x - arrival[0], z - arrival[1]) > (island(place) ? 300 : 450);
    const title = far ? (island(place) ? 'Kızkalesi' : 'Mersin') : locations[place][0];
    if (title !== $('title').textContent) {
      $('title').textContent = title;
      $('district').textContent = far ? 'Türkiye' : locations[place][1];
    }
  }
  requestAnimationFrame(frame);
}
const resume = phone ? takeResume() : null;
const startPlace = resume && Number.isInteger(resume.place) && resume.place >= 0 && resume.place < locations.length
  ? resume.place : 0;
try {
  engine = await boot(world, {island: island(startPlace), place: startPlace});
  updateLocation(startPlace);
  if (resume) {
    if (Number.isInteger(resume.day) && resume.day >= 0 && resume.day < presets.length) {
      dayPreset = resume.day;
      engine._day(dayPreset);
      presets.forEach((b, i) => b.setAttribute('aria-pressed', String(i === dayPreset)));
    }
    if (typeof resume.swell === 'number' && resume.swell >= 25 && resume.swell <= 165) {
      $('swell').value = resume.swell;
      $('swell').oninput();
    }
  }
  busy = false;
  $('hud').hidden = false;
  frame(performance.now());
  $('loading').hidden = true;
} catch (err) {
  console.error(err);
  if (fallbackQuality())
    error('Could not open at this graphics level. Reload to open in Standard quality.');
  else
    error(err instanceof Error ? err.message : 'Unable to start the renderer. This explorer requires WebGL 2 and WebAssembly.');
}
