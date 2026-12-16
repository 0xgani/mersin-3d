# Mersin · Coastal Explorer

[**Explore Mersin in 3D**](https://0xgani.github.io/mersin-3d/)

Fly along the waterfront, step inside Forum Mersin or cross the water to Kızkalesi. Open **Places** to jump to a landmark, then drag to look around. Switch to **Evening** to watch the lights come on.

![Afternoon on Mersin Sahil in the browser](preview.jpg)

The C++20 engine runs in WebAssembly and draws the city with WebGL 2. The browser loads the maps and textures from the same site. A recent browser with hardware acceleration and gzip decompression streams is recommended.

## Explore

- **Places** opens the city viewpoints. Kızkalesi loads its own 95 KiB map only on the first visit. **Back to city** returns to the previous city viewpoint. Switching regions rebuilds local vehicles and pedestrians. Time of day and wave strength stay selected.
- **Seafront Apartments** starts at balcony height along Adnan Menderes Bulvarı. Fly up to see the solar collectors on the roofs or choose **Night** to see the apartment lights.
- **Forum Mersin** overlooks the cinema and bridge. **Forum Street** starts between the outdoor arcades, **Forum Square** looks back from the Boyner end and **Forum Atrium** opens inside the enclosed mall. Fly through the entrance under the barrel vault at ground level or follow the bridge at about 8 m.
- **Sayapark** overlooks the corner tower and both façades. Choose **Sayapark Yeni Meydan** for the shaded square or **Sayapark Gallery**, **Sayapark Atrium** and **Sayapark Food Court** for the interior. From the boulevard, fly straight through the entrance below the Sayapark sign at about 3 m. From the square, enter below Tavuk Dünyası and turn right at the first cross passage. Climb through the atrium to visit the upper levels.
- **Morning**, **Afternoon**, **Evening** and **Night** blend between sun positions, atmospheric colours, skies and artificial lighting.
- **Sea state** changes wave strength. Try **High waves** and **Go to water level** near the sailing yacht or at Kızkalesi. The low camera follows the swell until you climb away.
- Select the compass to face north. The height display reads metres above mean sea level in the model.
- On phones, the **Graphics** button in the top-right bar switches between **Standard** (lightest default), **High** (sharper resolution, MSAA, 2048 shadows and water reflections) and **Full** (desktop detail), with automatic fallback to **Standard** if a higher level fails to open.

| Action | Controls |
| --- | --- |
| Look around | Drag with the mouse or a finger |
| Fly and strafe | WASD, arrow keys or the touch stick |
| Climb and descend | E and Q, or + and − on touch screens |
| Move faster | Hold Shift |
| Fly in or out | Mouse wheel or pinch |
| Reset this viewpoint | R |
| Hide or show the interface | H |
| Close a panel or restore the interface | Escape |

## Build

Install the Emscripten SDK, CMake 3.24 or later, Python 3.11 or later and ImageMagick 7. Activate Emscripten in your shell or place the SDK in `build/emsdk`. CMake looks for GLM 1.0 and can download a hash-checked copy of GLM 1.0.1. Run from the repository root.

```sh
python -m venv .venv
source .venv/bin/activate
python -m pip install numpy scipy pillow fonttools brotli
tools/build.sh
python -m http.server 8173 --bind 127.0.0.1 --directory build/site
```

Open [the local explorer](http://127.0.0.1:8173/). The complete site is in `build/site`. [The packer](tools/pack.py) reads the bundled extracts, packs coordinates in decimetres, builds distance-to-shore fields and resizes material textures. It creates two independently compressed maps. Shared artwork, fonts and shaders are reused across regions.

## Tests

Native checks require a C++20 compiler and zlib development files. Build the web assets first. The browser tests use Chromium with a real WebGL context, a temporary loopback server and a touch-emulated viewport. Set `CHROMIUM` to the browser executable if it is outside PATH.

```sh
cmake -S . -B build/check -DCMAKE_BUILD_TYPE=Release
cmake --build build/check --parallel 6
ctest --test-dir build/check --output-on-failure
python -m pip install playwright
python tests/browser.py
```

The native suite checks road coverage and terrain clearance, the Forum roof, Soli stonework, inverse wave sampling, buoyancy stability, camera collision and sliding, moving car separation and continuity for 150 simulated seconds, map loading, mesh indices and finite animation transforms. The apartment checks cover both footprint windings, clearance between buildings and collision after reloading a tile. Browser checks exercise the destinations, lighting, water controls, camera, map requests and return trips. A WebGL test checks overlapping road and paving strips at equal heights and one centimetre apart in the main and reflected views. The browser tests save screenshots in `build/previews`.

## GitHub Pages

The source lives on `main`. GitHub Pages serves the root of `gh-pages`. After testing and pushing a source commit to `main`, run the following from the activated build environment.

```sh
tools/publish.sh
```

The script builds in a fresh directory, copies only the runtime files and attribution notices, then pushes the result to `gh-pages` on `origin`. It preserves previous deployments and skips unchanged builds. On a fork, select the root of that branch under **Settings → Pages** after the first deployment.

To run the desktop and touch checks against the hosted site, use the full project URL with its trailing slash.

```sh
SITE_URL=https://0xgani.github.io/mersin-3d/ python tests/browser.py
```

## Engine and coverage

- [Rendering](engine/graphics.cpp) uses tiled geometry, frustum and distance culling, a sun shadow map, a reflected scene pass, textured materials and atmospheric scattering approximations. The main and reflection passes use logarithmic depth for the scene and sea. Overlapping horizontal road, roof and paving surfaces share a ray–plane depth calculation to keep equal-height ties stable. The renderer adapts the pixel count to frame time. The [camera](engine/main.cpp) flies inside the two mapped areas. [Collision queries](engine/collision.cpp) sweep its motion against large static faces. Small details and moving actors can still clip.
- [The sea](engine/ocean.hpp) uses ten directional Gerstner components with gravity-wave dispersion at a reference depth of 32 m. [The vertex shader](engine/sea.vert) displaces a 199,712-triangle grid horizontally and vertically. Surface compression drives foam. Waves attenuate near land and in the marina. A fixed 60 Hz simulation inverts the displacement at four probes per boat and integrates damped heave, roll and pitch. Boat tracks disturb the displaced water. This is an approximation without measured local bathymetry, tides or a fluid solver for breaking surf.
- [Traffic and pedestrians](engine/actors.cpp) use eight continuous road circuits, acceleration, braking, spacing and articulated walk cycles. Traffic is concentrated along selected roads. Local turnarounds and routes are authored, with no citywide signal or crash simulation.
- [The city](engine/land.cpp) uses [47,814 building outlines, 5,934 road and path records and the shoreline](public/maps/README.txt). Kızkalesi includes the island and part of the adjacent mainland. The countryside between the two areas is omitted. OpenStreetMap, satellite-derived footprints, Sentinel-2 colour and regional elevation data come from different dates. Unknown heights, façade details, vegetation, street widths and some building positions are estimated. Detail varies by neighbourhood.

## Size and benchmarks

### Download size (`build/site`)

The entire live site is **5.82 MiB** (`5.9 MiB` on disk via `du -sh`, `6.10 MB` decimal) and ships as static files with no third-party runtime assets:

| Asset group | Size | Notes |
| --- | ---: | --- |
| WebAssembly engine (`mersin.wasm` + `mersin.mjs`) | 777 KiB | `mersin.wasm` is **735 KiB** (`753 KB`) |
| Map bundles (`mersin.bin.gz` + `kizkalesi.bin.gz`) | 1.91 MiB | `mersin.bin.gz` is 1.82 MiB; Kızkalesi (95 KiB) loads on demand |
| Skies and PBR textures (8 WebP files) | 2.94 MiB | Decoded by the browser before WebGL upload |
| Web UI, subset fonts and notices | 220 KiB | HTML, CSS, JS, subset Inter, Instrument Serif and licenses |
| **Total live site** | **5.82 MiB** | Initial mainland load is 5.71 MiB |

### Runtime GPU and memory benchmarks

Runtime GPU and WebAssembly memory is much larger than the **5.82 MiB** download size: the WebAssembly engine procedurally expands compact 2D map footprints into millions of 3D triangles in WebGL buffers and decodes compressed WebP skies and textures into uncompressed RGBA and depth GPU memory.

Desktop browsers and tablets always run at full quality. Phones default to **Standard** quality so mobile browsers stay within tight unified-memory limits, and offer **High** and **Full** options in the phone-only **Graphics** menu.

Measured on the Mersin mainland (`Mersin Sahil` default view) in GPU-accelerated Chromium (`1366×768` at DPR 1 for desktop; `390×844` at DPR 3 for phone):

| Profile | Canvas | MSAA | GPU VBO/IBO | Est. GPU Textures + FBOs | Peak WASM Heap | Draws / Triangles per Frame |
| --- | --- | --- | ---: | ---: | ---: | --- |
| **Desktop** | `1366×768` (1.05 MP) | On | 398.8 MB | 154.7 MB | 240.6 MB | 629 / 9.94M |
| **Phone · Standard** *(default)* | `504×1091` (0.55 MP) | Off | 103.7 MB | 26.9 MB | 96.7 MB | 147 / 0.91M |
| **Phone · High** *(optional)* | `760×1645` (1.25 MP) | On | 106.8 MB | 99.2 MB | 96.7 MB | 362 / 2.04M |
| **Phone · Full** *(optional)* | `1032×2233` (2.30 MP) | On | 398.8 MB | 157.2 MB | 240.6 MB | 495 / 9.21M |

*GPU VBO/IBO, WASM heap, draw calls and triangle counts are measured directly in Chromium; texture + FBO totals cover RGBA/depth mipmaps, the shadow map and the reflection target (excluding the browser's main swapchain/MSAA canvas buffers). On phones, WebP images are decoded one at a time instead of in parallel to avoid a ~95 MB startup spike.*

## Landmark references

These photographs and maps informed the models. The interactive app does not include the photographs.

- [Seafront Apartments](engine/apartments.cpp) draws on [Yenişehir’s waterfront](https://mlgp4climate.com/uploads/mlgp-member-logos/materials/yeni%C5%9Fehir%20municipality%20projects/yeni%C5%9Fehir%201.jpg), [Mezitli’s apartment blocks](https://tolerance-homes.com/storage/images/pages/sWyBTztM7DvJO3scmzWe1LxUIpResioCyqpuH5Lc.jpg) and [the buildings by Soli beach](https://beachsearcher.ru/images/beaches/792203256/TR203256.jpg). Large coastal footprints with unknown heights get taller estimates. Façade colours, balcony layouts, glass enclosures, awnings and rooftop solar water heaters are procedural estimates. Nearby tiles load 3D details and camera collision surfaces. Distant buildings use simpler façades.
- [Mersin Marina](https://commons.wikimedia.org/wiki/File:Mersin_yeni%C5%9Fehir_Marina.jpg). The docks follow mapped pier lines.
- [Mersin Sahil](https://www.mersinportal.com/mersin-sahilleri-normale-dondu) and Adnan Menderes Bulvarı. The skyline view looks toward Muğdat Camii, Mertim and the foothills.
- [Mertim](https://www.wowturkey.com/konu/mersin-akdeniz-mertim-mersin-ticaret-merkezi.1098/). See the [mapped footprint](https://www.openstreetmap.org/way/211496814). The model has 52 storeys, a 167 m façade and a 176.8 m antenna tip. The division between façade and equipment is an estimate. [Height reference, p. 161](https://yanginsempozyumu.org/wp-content/uploads/2022/12/yangin2022-1.pdf#page=161)
- [Forum Mersin](engine/forum.cpp) follows four mapped outlines. The [Mersin Film Office gallery](https://www.mersinsinemaofisi.com/en/forum-mersin-avm/) shows both sides of the bridge, the folded cinema roof, outdoor street and atrium. [Union Investment’s reverse view](https://cdn.dam.union-investment.de/2400/563383_Forum-Mersin_Mersin_WE3016_2_CW_Liegenschaftsseite_2400x1350.jpg) locates the sign tower and fountain. [MM Proje](https://mmproje.com.tr/projelerimiz/forum-mersin-avm) and [Sigma](https://www.sigmamuhendislik.com.tr/projeler/forum-avm) show the vaults, balconies and storefronts. The [renovated food court](https://www.ardex.com.tr/wp-content/uploads/2024/05/ForumMersinAvmYenilemeProjesi-5_1200_800-1024x683.webp) informed the lighting and seating. The model combines photos from different dates. Heights, rear elevations, tenant locations and the interior layout are estimates. Shops are window displays and lifts and escalators are static.
- [Sayapark](engine/sayapark.cpp) uses the [mapped site](https://www.openstreetmap.org/way/394345197) and [Sayapark’s aerial and courtyard photos](https://www.sayapark.tr/hakk%C4%B1m%C4%B1zda) to place the stepped mall, corner tower and 2025 Yeni Meydan extension. [Aydınlatma Portalı](https://aydinlatma.org/sayapark-avm-dis-cephe-mimari-aydinlatma-tasarimi.html) gives the 33 m tower height. [AIMTECH](https://aimtech.com.tr/saya-park-led-aydinlatma-projesi/) shows the night lighting. The [wowTURKEY photo thread](https://www.wowturkey.com/konu/mersin-sayapark-avm.777/), [Türkiye Routes gallery](https://www.turkiyeroutes.com/shopping/sayapark-shopping-center) and [tenant directory](https://www.sayapark.tr/markalar) informed the façades, gallery lighting, shop signs and food court. The rear elevations, roof equipment, interior geometry and tenant positions are estimates. The three above-ground shopping levels have display windows and static escalators. The basement and individual shop interiors are omitted.
- [Kızkalesi](https://fotopanorama360.com/kizkalesi-erdemli-mersin/). The [perimeter](https://www.openstreetmap.org/way/557210886) and [inner wall](https://www.openstreetmap.org/way/557210887) anchor the stonework and towers.
- [Muğdat Camii](https://www.mersinsinemaofisi.com/tr/yenisehir-mugdat-camii/), looking past the six minarets toward the sea.
- [Soli Pompeiopolis](https://www.aa.com.tr/tr/pg/foto-galeri/1800-yillik-sutunlar-yeniden-ayakta) along the approximate axis of the [archaeological site](https://www.openstreetmap.org/way/869828272).

## Sources and credits

- Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). The derived map database is included under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Additional [Microsoft Global ML Building Footprints](https://github.com/microsoft/GlobalMLBuildingFootprints) are supplied under [CDLA Permissive 2.0](public/maps/CDLA-Permissive-2.0.txt).
- Contains modified Copernicus Sentinel data (2024). [Sentinel-2A scene 36SXF, 25 August 2024](https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/S2A_36SXF_20240825_0_L2A), [Copernicus DEM GLO-30](https://copernicus-dem-30m.s3.amazonaws.com/readme.html) with its [attribution notice](public/maps/COP-DEM-notice.txt), and [European Commission JRC GHS-BUILT-H R2023A](https://human-settlement.emergency.copernicus.eu/ghs_buH2023.php).
- [Poly Haven](https://polyhaven.com/license) supplies CC0 skies, PBR textures and [Jacaranda](https://polyhaven.com/a/jacaranda_tree) leaf data. The sky maps use [Qwantani Sunset](https://polyhaven.com/a/qwantani_sunset_puresky), [Qwantani Dusk 2](https://polyhaven.com/a/qwantani_dusk_2_puresky) and [Kloofendal 38d Partly Cloudy](https://polyhaven.com/a/kloofendal_38d_partly_cloudy_puresky).
- Instrument Serif and Inter are bundled under the SIL Open Font License. The web build includes a Latin and Turkish subset of Inter.
