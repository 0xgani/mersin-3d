# AGENTS.md

Instructions for coding agents working on **Mersin · Coastal Explorer** (`mersin-3d`), especially when the user asks to **add a new place** (viewpoint, landmark, or interior).

## Architecture at a glance

- **Engine (`engine/`)**: C++20 compiled to WebAssembly (`mersin.mjs` + `mersin.wasm`) with WebGL 2 rendering, procedural city/landmark geometry, swept-triangle camera collision, ocean simulation, and traffic/pedestrian animation.
- **Web UI (`web/`)**: Vanilla HTML/CSS/ES modules (`index.html`, `style.css`, `interface.mjs`, `bridge.mjs`).
- **Map & asset pipeline (`tools/`)**:
  - `tools/maps.py` & `tools/region.py`: Offline GIS preprocessing into `public/maps/*.json` and rasters.
  - `tools/pack.py`: Packs `public/maps/` + `public/pbr/` into `build/packed/{mersin,kizkalesi}.bin.gz` and texture atlases.
  - `tools/build.sh`: Builds WASM, repacks assets if inputs changed, subsets `Inter.ttf`, and assembles `build/site/`.
- **Tests (`tests/`)**: Native C++ suite (`tests/check.cpp`, run via `ctest`) and Chromium Playwright suite (`tests/browser.py` + `tests/depth.js`, saving previews in `build/previews/`).

---

## Deciding what kind of place to add

When the user asks to add a place, classify it first:

1. **Viewpoint only** (an interesting angle on already-modeled city/waterfront/landmark geometry, like `Seafront Apartments` or `Mersin Skyline`): skip Steps 2–3 and follow Steps 1 and 4–8.
2. **Custom 3D landmark inside mainland Mersin** (most requests, like `Mertim`, `Forum Mersin`, `Sayapark`, `Muğdat Camii`, `Soli Pompeiopolis`): follow Steps 1–8 in full.
3. **Site outside current OSM coverage or a separate region**: see the coverage note in Step 1.

---

## Coordinate system & world conventions

- **Projection (mainland `sahil.json`)**: Origin is Mersin Marina at `(lng = 34.57, lat = 36.77)`.
  - `mx = 111320 * cos(radians(36.77))` (≈ `89165.41` m/deg east)
  - `mz = 110980` m/deg north–south
  - `x = (lon - 34.57) * mx` (**+X = East**)
  - `z = (36.77 - lat) * mz` (**+Z = South**, **-Z = North**)
  - **+Y = Up** (metres above mean sea level).
- **Ground & layering elevations** (inside the flat mapped city area):
  - Mainland slab top: `y = 1.0f`
  - Parks (`Grass`): `1.018f`
  - Footpaths (`Paving`): `1.036f`; cycleways: `1.049f`
  - Road sidewalks (`Paving`): `1.054f`
  - Road asphalt (`Road`): `1.08f` (lane markings `1.09f`, `1.095f`)
  - Landmark plazas / ground floors: typically `1.06f–1.16f` (`1.15f` at Forum, `1.16f` at Sayapark)
- **Camera bounds & clearance (`engine/main.cpp`)**:
  - Mainland horizontal clamp: `x ∈ [-4210, 7720]`, `z ∈ [-6050, 4520]` (approx. lon `34.523..34.657`, lat `36.729..36.825`).
  - Minimum camera elevation: `region.ground(xz(eye)) + 1.76f` (`2.76f` on flat city ground).
  - Collision padding around solid triangles: `0.58f` m (`engine/collision.cpp`).
- **Colors**: `Color` (`uint32_t`) uses standard **`0xRRGGBB`** hex literals (the vertex shader swizzles little-endian bytes to RGB automatically).

---

## Step-by-step workflow for adding a new place

### Step 1: Study the real place from multiple angles & inspect map data

1. **Gather and visually inspect multi-angle references of the real place**:
   - Do **not** model from text descriptions or a single photo alone. Download public reference photos into `references/<place>/` (gitignored so reference images stay local and are never committed or shipped in the app) and **actually view each image** before designing geometry.
   - Aim to see the real place from all key angles:
     - **Aerial / satellite / top-down view**: footprint, roof geometry, courtyards, plazas, terraces, and exact orientation relative to surrounding streets and coastline.
     - **Front / primary street-level and corner 3/4 views**: massing, storey proportions, façade rhythms, materials/colours, canopies, entrances, and signage.
     - **Side and rear elevations** (where available): stepped massing, secondary façades, service/loading edges, and how it meets neighbouring blocks.
     - **Courtyard, promenade, or interior views** (for plazas or walk-in spaces): ceilings/skylights, columns, railings, escalators, seating, greenery, and shopfronts.
     - **Evening / night views**: architectural lighting, illuminated signs, LED accents, and warm interior/plaza spillover.
   - Record the real-world coordinates, OpenStreetMap way ID(s), footprint dimensions, bearing, storey count/height, real tenants/signage (if applicable), and the public reference URLs to cite in `README.md` (noting any unseen sides or interiors that are estimated).
2. **Inspect `public/maps/sahil.json`** around the projected `(x, z)` before writing code:
   ```sh
   python3 -c '
   import json, math
   d = json.loads(open("public/maps/sahil.json").read())
   lng, lat = d["origin"]
   mx, mz = 111320 * math.cos(math.radians(lat)), 110980
   tx, tz = (TARGET_LON - lng) * mx, (lat - TARGET_LAT) * mz
   print("target:", round(tx, 2), round(tz, 2))
   for pts, tris, h, osm_id in d["buildings"]:
       cx = sum(p[0] for p in pts) / len(pts)
       cz = sum(p[1] for p in pts) / len(pts)
       if math.hypot(cx - tx, cz - tz) < 200:
           print(f"id={osm_id} h={h} n={len(pts)} center=({cx:.1f},{cz:.1f})")
   '
   ```
   Check for:
   - Existing OSM building way IDs (`osm_id > 0`) and Microsoft ML satellite footprints (`osm_id == 0`) overlapping the site.
   - Nearby roads, shoreline, parks, and active traffic circuits in `engine/traffic.hpp`.
3. **If the site is outside current coverage**:
   - **Still near Mersin**: Add a bounding box to `tools/region.py` (and include its key in the processing loop), regenerate `public/maps/sahil.json`, update building/road counts in `public/maps/README.txt` and `README.md`, and widen mainland camera bounds in `engine/main.cpp` (`lower` / `upper`) if outside `X ∈ [-4210, 7720], Z ∈ [-6050, 4520]`.
   - **Far outside Mersin (a brand-new teleport region like Kızkalesi)**: Note that `Ocean::island`, `Data::load`, `tools/pack.py`, `web/bridge.mjs`, `web/interface.mjs`, `CMakeLists.txt`, and `tests/browser.py` currently assume a 2-region boolean (`mersin` vs `kizkalesi`). Generalize that boolean to a region identifier across those files if a third standalone map bundle is required.

### Step 2: Suppress overlapping auto-generated buildings (`engine/land.cpp`)

If you are building custom 3D geometry at the site, suppress generic procedural buildings in `customBuilding(unsigned id, vec2 q)` in `engine/land.cpp`:

- Match the site's OSM way ID(s) (`id == ...`).
- **Also** add a spatial check (box, rotated local box, or radius around `<name>Origin`) to suppress satellite-derived Microsoft ML outlines (`id == 0`) or small unmapped sheds inside the landmark footprint.
- Keep the exclusion area tight so surrounding neighbourhood apartments remain intact (`tests/check.cpp` asserts `> 10,000` apartment balcony stacks across Mersin).
- **Tip**: Suppressed buildings remain in `data.buildings` (only `b.height = -1` is set), so your landmark builder can still read an exact OSM polygon from `data.buildings` by `b.id` without changing the binary `.bin.gz` schema.

### Step 3: Build the 3D landmark (`engine/`)

1. **Declarations (`engine/world.hpp`)**:
   - Add `constexpr vec2 <name>Origin(x, z);` alongside `towerOrigin`, `forumOrigin`, `sayaOrigin`, `ruinsOrigin`, `mosqueOrigin`.
   - If the landmark is rotated and has multiple viewpoints or collision checks, also define `<name>Yaw` and `<name>Point(vec3 p)` (see `sayaYaw` / `sayaPoint`) so the model, `Camera::place`, and `tests/check.cpp` share one local frame.
   - Declare `void <name>();` on `struct World`.
2. **Implementation file**:
   - **Compact landmarks** (~100–250 lines, like `tower`, `mosque`, `ruins`): add `void World::<name>()` in `engine/places.cpp`.
   - **Large or walk-in landmarks** (300+ lines, like `forum.cpp`, `sayapark.cpp`): create `engine/<name>.cpp` and add it to `add_library(city ...)` in `CMakeLists.txt`.
3. **Register in `World::build()` (`engine/mesh.cpp`)**:
   - Append `make(<name>Origin, radius, reach, &World::<name>);` at the end of the mainland (`else`) branch.
   - `make` applies `at(tr(xyz(center)), ...)` and calls `flush(center, radius, reach)`, so inside `World::<name>()`, `(0, y, 0)` is at `<name>Origin` with world elevation `y` (ground = `1.0f`).
   - **Culling sphere (`engine/graphics.cpp:visible`)**: Frustum culling tests a sphere centered at `xyz(center, 35)` with radius `radius`; distance culling hides the batch beyond `reach + radius`. Set `radius` large enough to cover the entire horizontal extent and height relative to `y = 35` (and `< 30000` so shadows render). Set `reach` based on landmark prominence (e.g., `1300–2500` for medium landmarks, `8500–14000` for skyline landmarks).
4. **Geometry helpers (`engine/world.hpp`, `engine/mesh.cpp`)**:
   - Transforms: `at(mat4, fn)`, `tr(vec3)`, `rot(angle, axis = {0,1,0})`, `pose(vec3, yaw)`, `size3(vec3)`, `along(vec2 a, vec2 b, [&](float len){ ... })` (`along` centers at the midpoint with local `+X` along `a -> b` and `+Z` along `perp(b - a)`).
   - Primitives: `face`, `box`, `rod`, `tube`, `oval`, `slab`, `sign`, `palm`, `tree`, `person`, `car`, `move`.
   - **Signs (`sign(label, center, w, h, color)`)**:
     - Faces local `+Z`; offset slightly in front of its backing board (e.g., `+0.08` m) to avoid z-fighting.
     - Rendered via 2D canvas into a `512×96` `GL_TEXTURE_2D_ARRAY` (`Inter` font). Keep total unique sign strings across the region under 256 (WebGL 2 minimum array layer limit) and reuse existing brand names where natural.
     - Supported Unicode subset (`tools/build.sh`): `U+0000-024F, U+2000-206F, U+20AC, U+2212` (covers ASCII, Turkish `İ ı Ş ş Ğ ğ Ç ç Ö ö Ü ü`, curly apostrophe `’`, `€`, `−`).
   - **Pedestrians (`person(pos, yaw, speed, scale)`)**: With `speed > 0`, walks `±3.56 m` along its local `±Z` axis (`yaw`). Ensure the full `±3.6 m` path is unobstructed and out of vehicle lanes. Each pedestrian uses ~10 animation bones (max `65535` bones total).
5. **Materials & shaders (`engine/world.hpp`, `engine/scene.vert`, `engine/scene.frag`)**:
   - PBR textured (`1..7`): `Rock`, `Paving` (world XZ UVs when horizontal), `Stone`, `Brick`, `Plaster`, `Bark`, `Gravel`, plus `Limestone (37)`.
   - Architectural / emissive: `Flat`, `Glass` (reflective + random lit panes at night), `Metal`, `Tile`, `Roof`, `Marble` (glossy interior floor), `Pane` (3D parallax shopfront interior on vertical walls; aligns best with `5.03 m` storey height), `Skylight`, `Light` (always-on warm fixture), `Glow` (emits at evening/night), `Letter` (signs), `Grass`, `Road`, `Leaf`, `Branch` (Jacaranda alpha-cutout leaves with wind sway), `Trunk`, `Cloth`, `Paint`, `CarGlass`.
   - **Preventing z-fighting**: Horizontal (`abs(normal.y) == 1`) static faces using `Paving`, `Road`, `Grass`, `Tile`, `Roof`, or `Marble` participate in analytic `planeY` depth (`engine/scene.vert`, `engine/sky.glsl`). Still give stacked horizontal slabs clean vertical separation (1–3 cm).
   - **Local interior / night lighting (`engine/scene.frag`)**: Enclosed interiors receive shadows from the sun map and will look very dark without either skylights + `Light` fixtures or a local indirect bounce block in `engine/scene.frag` (see the Sayapark and Forum blocks in `engine/scene.frag` for the exact pattern).
6. **Hard constraints & gotchas (enforced by `tests/check.cpp`)**:
   - **NEVER emit custom `Material::Road` faces at exact `y = 1.08f`**! `tests/check.cpp` counts vertices with `v.m == Road && abs(v.p.y - 1.08f) < 1e-5f && v.uv == vec2(0)` and requires the total to equal mapped road segments. Use a slightly different elevation (e.g., `1.099f` or `1.18f`, as in `engine/sayapark.cpp`) or `Paving`/`Tile`.
   - **NEVER place static geometry at `y ∈ (1.21, 2.88)` inside any traffic lane** (`inTraffic(xz(p), -0.10f)` in `engine/traffic.hpp`). `ctest` fails on any lane conflict (`blocked > 0`).
   - **Collision & fly-in portals (`engine/collision.cpp`)**: Every static triangle (excluding `Ground`, `Leaf`, `Branch`, `Letter`) with `max_y >= 1.8f` and area `>= 1.0 m²` (`|cross(ab, ac)|² >= 4`) is a solid barrier with `0.58 m` camera padding. Leave unobstructed openings (`>= 2.5–3 m` wide and tall above `y = 2.76f`) for walk-in/fly-in entrances and corridors, while keeping outer walls and roofs made of triangles `>= 1.0 m²` so the camera cannot clip through them.
   - **Moving boats**: The ocean shader supports at most 2 boat wakes (`tracks[4]` in `engine/graphics.cpp`) and `tests/check.cpp` asserts `w.wakes.size() == (island ? 2 : 1)`. Prefer moored/static boats unless intentionally updating both.
   - **Compiler warnings**: Both native and WASM builds use `-Wall -Wextra`. Fix all warnings.

### Step 4: Add camera viewpoint(s) (`engine/main.cpp`)

In `Camera::place(int index, float t)` (`engine/main.cpp`):

- **ALWAYS append** new `{base, origin, aim}` entries to the **end** of `views[]`.
- **NEVER renumber or insert before existing indices**: `index == 2` (narrow FOV), `index == 8` / `12` (waterline & `sailCourse`), `index == 9, 10, 12` (island), and `tests/browser.py` rely on existing index values.
- `eye = view.origin + xyz(view.base)`, aiming toward `view.aim + xyz(view.base)`.
- Keep `origin.y >= ground + 1.76f` (`>= 2.76f` on flat city ground) and keep the starting `eye` at least `0.6 m` away from any collision surface (walls, ceilings, floors, columns) so the camera does not clip or spawn trapped.

### Step 5: Wire the place into the web UI (`web/interface.mjs`)

1. **Append** `['Place Name', 'District']` to `locations` at the **exact same 0-based index** as `views[]` in `engine/main.cpp`.
   - Use proper Turkish spelling and diacritics for Mersin place and district names (e.g., `Yenişehir`, `Mezitli`, `Akdeniz`, `Toroslar`, `Akkent`, `Erdemli`, `Tarsus`).
   - `$('district').lang` is set to `'tr'` for all indices except `8` (`Open Sea` / `Mediterranean`). Only touch that check if adding another English-labeled district.
2. **Add the index(es) to the Places menu order** in the `for (const id of [...])` loop in `web/interface.mjs`.
   - Place the landmark in a sensible geographic/editorial spot among the mainland items, grouping any sub-viewpoints immediately after their parent landmark (like Forum `4, 11, 13, 14` and Sayapark `5, 15, 16, 17, 18`), and keep Kızkalesi (`9, 10`) at the end.
3. If adding an island viewpoint (uncommon), also add its index to `const island = id => ...`.

### Step 6: Add tests (`tests/check.cpp` and `tests/browser.py`)

1. **Native test (`tests/check.cpp`)**:
   - Inside `checkMap(...)` under `if (!island)`:
     - Verify the landmark's exterior/roof collision blocks flying through (see Mertim, Forum, and Sayapark checks).
     - If the landmark has a fly-in interior or passage, trace the full flight path using `w.slide(...)` and assert each waypoint is reached (`< 0.02f` error) and the roof stays solid overhead.
2. **Browser test (`tests/browser.py`)**:
   - Add the new mainland place ID(s) to the desktop teleport loop (`for i in [...]`), keeping `8` (`Open Sea`) as the final element before the Sea State checks.
   - If night lighting is a highlight of the landmark, also capture a night preview (following the `sayapark-night` pattern).

### Step 7: Update documentation (`README.md`)

- Under `## Explore`: add a short bullet describing the new place, any sub-viewpoints, and how to fly inside if it has an interior.
- Under `## Landmark references`: link the OSM way(s) and photo/reference sources that informed the model, and briefly note which aspects (heights, rear elevations, interiors, tenants) are estimates.
- Update `public/maps/README.txt` only if `public/maps/` extracts or counts changed.

### Step 8: Format, build, test, and visually verify

1. **Format edited C++ files** (style defined in `.clang-format`: LLVM, 108 cols, 4-space indent, `SortIncludes: Never`):
   ```sh
   clang-format -i engine/<edited>.cpp engine/world.hpp engine/main.cpp tests/check.cpp
   ```
2. **Build the web explorer and run native + browser tests** from the repository root:
   ```sh
   source .venv/bin/activate
   tools/build.sh
   cmake -S . -B build/check -DCMAKE_BUILD_TYPE=Release
   cmake --build build/check --parallel 6
   ctest --test-dir build/check --output-on-failure
   python tests/browser.py
   ```
   (`tools/build.sh` must run before `ctest` whenever map files change so `build/site/{mersin,kizkalesi}.bin.gz` are up to date.)
3. **Visually inspect the rendered place from multiple angles** (not just the default viewpoint):
   - Open and inspect `build/previews/place-<id>.jpg` (and any night shot) generated by `tests/browser.py`.
   - Also inspect the custom landmark from **other angles** (e.g., via a quick Playwright check against `build/site/` or flying around with WASD/E/Q/drag) — at minimum: front/primary approach, side/reverse and rear elevations, a high aerial/3/4 roof overview, close-ups of entrances and signs, any walk-in interior spaces, and **Evening**/**Night** lighting.
   - Compare those renders directly against the real-world photos in `references/<place>/` to verify proportions, orientation, roof silhouette, materials, lighting, and fit against surrounding streets/coastline.
   - Check for z-fighting, floating geometry, clipped/overlapping generic buildings, mirrored or cramped text signs, blocked interiors, or dark/unlit night surfaces, and iterate until every angle looks clean.
4. **Repository hygiene**:
   - Never commit `build/` or `references/` artifacts (both are gitignored), and remove any temporary helper scripts before finishing.
   - Never run `tools/publish.sh` (which pushes to `gh-pages`) unless the user explicitly asks to publish/deploy.
