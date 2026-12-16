import createEngine from './mersin.mjs';

async function request(file) {
  const response = await fetch(file);
  if (!response.ok) throw new Error('Unable to load ' + file);
  return response;
}

const maps = new Map();
async function fetchMap(name) {
  // Host may already have applied Content-Encoding gzip.
  const bytes = new Uint8Array(await (await request(name + '.bin.gz')).arrayBuffer());
  if (bytes[0] !== 31 || bytes[1] !== 139) return bytes;
  const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
  return new Uint8Array(await new Response(stream).arrayBuffer());
}

export async function load(engine, island, index) {
  const name = island ? 'kizkalesi' : 'mersin';
  if (!maps.has(name)) maps.set(name, await fetchMap(name));
  const bytes = maps.get(name);
  const pointer = engine._malloc(bytes.length);
  try {
    engine.HEAPU8.set(bytes, pointer);
    engine._region(pointer, bytes.length, index);
  } finally {
    engine._free(pointer);
  }
}

export async function boot(canvas) {
  const assets = {};
  const images = ['day', 'gold', 'dusk', 'Diffuse', 'nor_gl', 'arm', 'terrain', 'jacaranda'];
  const [engine] = await Promise.all([
    createEngine({canvas, assets}),
    fetchMap('mersin').then(bytes => maps.set('mersin', bytes)),
    document.fonts.load('600 14px Inter'),
    ...images.map(async name => {
      const data = await (await request(name + '.webp')).blob();
      assets[name] = await createImageBitmap(data, {colorSpaceConversion:'none', premultiplyAlpha:'none'});
    }),
  ]);
  engine._initEngine();
  for (const image of Object.values(assets)) image.close();
  await load(engine, false, 0);
  return engine;
}
