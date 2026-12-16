"""Offline GIS preprocessor. Run after maps.py with the same cache directory."""

import gzip
import json
import math
import sys
from pathlib import Path

import maps
import numpy as np
import rasterio
from PIL import Image
from rasterio.transform import from_bounds
from rasterio.warp import Resampling, reproject
from shapely import LineString, Polygon, STRtree
from shapely.ops import linemerge

cache = maps.cache = Path(sys.argv[1])
out = Path("public/maps")
lng, lat = 34.57, 36.77
mx, mz = 111320 * math.cos(math.radians(lat)), 110980
fetch = maps.fetch


def warp(src, count, bounds, width, height, dtype, mode=Resampling.bilinear):
    x, z, u, v = bounds
    bounds = lng + x / mx, lat - v / mz, lng + u / mx, lat - z / mz
    data = np.zeros((count, height, width), dtype=dtype)
    with rasterio.open(src) as r:
        reproject(
            rasterio.band(r, list(range(1, count + 1))),
            data,
            dst_crs="EPSG:4326",
            dst_transform=from_bounds(*bounds, width, height),
            resampling=mode,
            num_threads=4,
            dst_nodata=0,
        )
    return data


dem = "Copernicus_DSM_COG_10_N36_00_E034_00_DEM"
src = fetch("dem.tif", f"https://copernicus-dem-30m.s3.amazonaws.com/{dem}/{dem}.tif")
# Row order is north to south, first sample at (-20480, -24576) relative to Marina.
heights = warp(src, 1, (-20512, -24608, 20512, 8224), 641, 513, "<u2")
heights.tofile(out / "terrain.u16")
tci = "https://sentinel-cogs.s3.us-west-2.amazonaws.com/sentinel-s2-l2a-cogs/36/S/XF/2024/8/S2A_36SXF_20240825_0_L2A/TCI.tif"
colour = warp(
    fetch("TCI.tif", tci), 3, (-20480, -24576, 20480, 8192), 4096, 3277, "uint8"
)
Image.fromarray(colour.transpose(1, 2, 0)).save(out / "sentinel.webp", quality=92)
ghs = "GHS_BUILT_H_ANBH_E2018_GLOBE_R2023A_54009_100"
url = f"https://jeodpp.jrc.ec.europa.eu/ftp/jrc-opendata/GHSL/GHS_BUILT_H_GLOBE_R2023A/{ghs}/V1-0/tiles/{ghs}_V1_0_R5_C22.zip"
h = warp(
    "zip://" + str(fetch("h22.zip", url).resolve()) + f"!/{ghs}_V1_0_R5_C22.tif",
    1,
    (-8192, -8192, 12288, 8192),
    512,
    410,
    "float32",
    Resampling.nearest,
)
np.uint8(np.clip(h * 4, 0, 255)).tofile(out / "neighbourhoods.u8")

for k, bbox in {
    "northwest": "34.543,36.772,34.570,36.793",
    "sahil": "34.605,36.776,34.627,36.796",
    "coast": "34.514,36.729,34.543,36.755",
    "east": "34.639,36.788,34.665,36.812",
    # Fill the gaps between the original extracts, especially where
    # boulevards continue inland from the coast.
    "waterfront": "34.542,36.759,34.553,36.776",
    "mezitli": "34.518,36.754,34.544,36.777",
    "viransehir": "34.536,36.769,34.544,36.791",
    "akkent": "34.569,36.780,34.583,36.796",
    "yenisehir": "34.576,36.794,34.605,36.806",
    "mugdat": "34.608,36.795,34.619,36.808",
    "akdeniz": "34.621,36.806,34.645,36.817",
}.items():
    fetch(k + ".osm", "https://api.openstreetmap.org/api/0.6/map?bbox=" + bbox)


def project(p):
    return [(round((x - lng) * mx, 1), round((lat - y) * mz, 1)) for x, y in p]


buildings, roads, coast, exclude, parks = [], [], [], [], []
seen = set()
for k in [
    "coast",
    "ruins",
    "northwest",
    "marina",
    "center",
    "sahil",
    "tower",
    "east",
    "waterfront",
    "mezitli",
    "viransehir",
    "akkent",
    "yenisehir",
    "mugdat",
    "akdeniz",
]:
    for i, t, p in maps.read(cache / (k + ".osm")):
        if len(p) < 2 or i in seen:
            continue
        seen.add(i)
        pts = project(p)
        if t.get("natural") == "coastline":
            coast.append(LineString(pts))
        kind = t.get("highway")
        if (
            kind
            and t.get("tunnel") != "yes"
            and "area" not in t
            and kind not in ("construction", "steps", "proposed", "corridor")
        ):
            walk = kind in ("footway", "path", "cycleway", "pedestrian")
            w = maps.number(t.get("width")) or (
                2.5
                if walk
                else 10
                if kind in ("primary", "secondary", "tertiary", "trunk")
                else 4
                if kind == "service"
                else 6
            )
            w = min(w, 18)
            roads.append(
                [pts, w, walk, t.get("oneway") == "yes", t.get("name", ""), kind]
            )
            if not walk:
                exclude.append(LineString(pts).buffer(w * 0.48))
        if len(pts) < 4 or pts[0] != pts[-1]:
            continue
        poly = Polygon(pts)
        if not poly.is_valid or poly.area < 6:
            continue
        if "building" in t:
            exclude.append(poly)
            if i != "211496814":
                height = (
                    maps.number(t.get("height"))
                    or maps.number(t.get("building:levels")) * 3.15
                )
                buildings.append([*maps.polygon(poly), height, int(i)])
        elif t.get("leisure") in ("park", "garden") or t.get("landuse") in (
            "grass",
            "forest",
        ):
            parks.append(maps.polygon(poly))
            exclude.append(poly)
        elif t.get("amenity") == "parking":
            exclude.append(poly)
shore = list(linemerge(coast).coords)
if shore[-1][0] < shore[0][0]:
    shore.reverse()
land = Polygon(
    shore
    + [(23000, shore[-1][1]), (23000, -27000), (-23000, -27000), (-23000, shore[0][1])]
)
assert land.is_valid
index = STRtree(exclude)
print(
    len(buildings),
    "OSM buildings",
    len(roads),
    "roads",
    len(shore),
    "shore points",
    flush=True,
)
for key in ("122110223", "122112000"):
    with gzip.open(cache / (key + ".gz")) as lines:
        for line in lines:
            a = json.loads(line)
            p = a["geometry"]["coordinates"][0]
            x, y = p[0]
            if not (34.503 < x < 34.69 and 36.72 < y < 36.84):
                continue
            poly = Polygon(project(p))
            if (
                not poly.is_valid
                or poly.area < 34
                or not land.contains(poly.centroid)
                or index.query(poly, predicate="intersects").size
            ):
                continue
            buildings.append(
                [*maps.polygon(poly), max(0, a["properties"]["height"]), 0]
            )
print(len(buildings), "total buildings", flush=True)
data = {
    "origin": [lng, lat],
    "buildings": buildings,
    "roads": roads,
    "green": parks,
    "land": [maps.polygon(land)],
    "shore": shore,
}
(out / "sahil.json").write_text(
    json.dumps(data, separators=(",", ":"), ensure_ascii=False)
)
