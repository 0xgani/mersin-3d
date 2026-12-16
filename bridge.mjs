import createEngine from './mersin.mjs';

export const phone = (matchMedia('(pointer: coarse)').matches &&
    Math.min(innerWidth, innerHeight, screen.width || Infinity, screen.height || Infinity) <= 520)
  || /iPhone|iPod|Android.*Mobile|Windows Phone/i.test(navigator.userAgent);

const QUALITY_KEY = 'mersin-quality', BOOT_KEY = 'mersin-booting', RESUME_KEY = 'mersin-resume';
const TIERS = ['full', 'high', 'standard'];

function readStore(store, key) {
  try { return store.getItem(key); } catch { return null; }
}
function writeStore(store, key, value) {
  try {
    if (value == null) store.removeItem(key);
    else store.setItem(key, value);
  } catch {}
}

let tier = 0;
export let qualityRecovered = false;
if (phone) {
  const saved = TIERS.indexOf(readStore(localStorage, QUALITY_KEY));
  tier = saved >= 0 ? saved : 2;
  // If a higher quality level crashed the tab before finishing boot, revert safely.
  if (tier < 2 && readStore(localStorage, BOOT_KEY)) {
    tier = 2;
    qualityRecovered = true;
    writeStore(localStorage, QUALITY_KEY, TIERS[tier]);
    writeStore(localStorage, BOOT_KEY, null);
  }
}
export const qualityTier = tier;

export function confirmBoot() {
  if (phone) writeStore(localStorage, BOOT_KEY, null);
}
export function fallbackQuality() {
  if (!phone || qualityTier === 2) return false;
  writeStore(localStorage, QUALITY_KEY, 'standard');
  writeStore(localStorage, BOOT_KEY, null);
  return true;
}
export function setQualityTier(next, resume) {
  if (!phone || next === qualityTier || next < 0 || next > 2) return;
  writeStore(localStorage, QUALITY_KEY, TIERS[next]);
  writeStore(localStorage, BOOT_KEY, null);
  if (resume) writeStore(sessionStorage, RESUME_KEY, JSON.stringify(resume));
  location.reload();
}
export function takeResume() {
  const raw = readStore(sessionStorage, RESUME_KEY);
  if (!raw) return null;
  writeStore(sessionStorage, RESUME_KEY, null);
  try { return JSON.parse(raw); } catch { return null; }
}

async function request(file) {
  const response = await fetch(file);
  if (!response.ok) throw new Error('Unable to load ' + file);
  return response;
}

const maps = new Map();
async function unpackMap(bytes) {
  // Host may already have applied Content-Encoding gzip.
  if (bytes[0] !== 31 || bytes[1] !== 139) return bytes;
  const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
  return new Uint8Array(await new Response(stream).arrayBuffer());
}
async function fetchMap(name) {
  const bytes = new Uint8Array(await (await request(name + '.bin.gz')).arrayBuffer());
  return phone ? bytes : unpackMap(bytes);
}

export async function load(engine, island, index) {
  const name = island ? 'kizkalesi' : 'mersin';
  if (!maps.has(name)) maps.set(name, await fetchMap(name));
  const bytes = phone ? await unpackMap(maps.get(name)) : maps.get(name);
  const pointer = engine._malloc(bytes.length);
  try {
    engine.HEAPU8.set(bytes, pointer);
    engine._region(pointer, bytes.length, index, qualityTier > 0 ? 1 : 0);
  } finally {
    engine._free(pointer);
  }
}

export async function boot(canvas, start = {island: false, place: 0}) {
  if (phone && qualityTier < 2) writeStore(localStorage, BOOT_KEY, String(qualityTier));
  const assets = {};
  const images = ['day', 'gold', 'dusk', 'Diffuse', 'nor_gl', 'arm', 'terrain', 'jacaranda'];
  const blobs = new Array(images.length);
  const firstMap = start.island ? 'kizkalesi' : 'mersin';
  const [engine] = await Promise.all([
    createEngine({canvas, assets}),
    fetchMap(firstMap).then(bytes => maps.set(firstMap, bytes)),
    document.fonts.load('600 14px Inter'),
    ...images.map(async (name, i) => {
      const data = await (await request(name + '.webp')).blob();
      if (phone) blobs[i] = data;
      else assets[name] = await createImageBitmap(data, {colorSpaceConversion:'none', premultiplyAlpha:'none'});
    }),
  ]);
  engine._initEngine(qualityTier, phone ? 1 : 0);
  if (phone) {
    for (let i = 0; i < images.length; i++) {
      const name = images[i];
      const bitmap = await createImageBitmap(blobs[i], {colorSpaceConversion:'none', premultiplyAlpha:'none'});
      blobs[i] = null;
      assets[name] = bitmap;
      engine._uploadTexture(i);
      bitmap.close();
      delete assets[name];
    }
  } else {
    for (const image of Object.values(assets)) image.close();
  }
  await load(engine, start.island, start.place);
  return engine;
}
