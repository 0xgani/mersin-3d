# Run from the project root with Python 3.12 and shapely 2.1+.
import csv
import gzip
import json
import math
import re
import subprocess
import sys
import xml.etree.ElementTree as E
from pathlib import Path

from shapely import LineString, Polygon, STRtree, box, constrained_delaunay_triangles
from shapely.ops import linemerge


def read(f):
    root = E.parse(f)
    nodes = {
        n.get("id"): (float(n.get("lon")), float(n.get("lat")))
        for n in root.findall("node")
    }
    for w in root.getroot():
        t = {k.get("k"): k.get("v") for k in w.findall("tag")}
        p = (
            [nodes[w.get("id")]]
            if w.tag == "node"
            else [nodes[n.get("ref")] for n in w.findall("nd")]
        )
        if p and t:
            yield w.get("id"), t, p


def fetch(name, url):
    target = cache / name
    if not target.exists():
        partial = target.with_suffix(target.suffix + ".part")
        subprocess.run(
            ["curl", "-fsSL", "--retry", "2", url, "-o", partial], check=True
        )
        partial.replace(target)
    return target


def polygon(p):
    pts = list(p.exterior.coords)[:-1]
    lookup = {v: i for i, v in enumerate(pts)}
    tris = [
        lookup[v]
        for tri in constrained_delaunay_triangles(Polygon(pts)).geoms
        for v in list(tri.exterior.coords)[:3]
    ]
    return [[[round(x, 1), round(z, 1)] for x, z in pts], tris]


def number(v):
    m = re.match(r"\d+(\.\d+)?", v or "")
    return float(m[0]) if m else 0


def make(id, src, x, y, r):
    a = 111320 * math.cos(math.radians(y))

    def project(p):
        return [
            (round((lon - x) * a, 1), round((y - lat) * 110980, 1)) for lon, lat in p
        ]

    buildings = []
    roads = []
    land = []
    piers = []
    coast = []
    green = []
    exclude = []
    special = {}
    clip = box(-r, -r, r, r)
    for i, t, p in read(cache / (src + ".osm")):
        if len(p) < 2:
            continue
        pts = project(p)
        line = LineString(pts)
        if t.get("natural") == "coastline":
            if i == "4514985":
                land.append(polygon(Polygon(pts)))
            elif id in ("port", "castle"):
                coast.append(line)
        if not clip.intersects(line):
            continue
        if t.get("man_made") == "pier":
            piers.append(pts)
        if i in ["557210886", "557210887"]:
            special[i] = pts
        if (
            "highway" in t
            and "area" not in t
            and t.get("tunnel") != "yes"
            and t["highway"] not in ("construction", "proposed", "steps", "corridor")
        ):
            kind = t["highway"]
            walk = kind in ("cycleway", "footway", "pedestrian", "path")
            width = number(t.get("width")) or (
                2.5
                if walk
                else 10
                if kind in ("primary", "secondary", "tertiary", "trunk")
                else 4
                if kind == "service"
                else 6
            )
            width = min(18, width)
            roads.append([pts, width, walk, t.get("oneway") == "yes"])
            if not walk:
                exclude.append(line.buffer(width * 0.46))
        if pts[0] != pts[-1] or len(pts) < 4:
            continue
        shape = Polygon(pts)
        if not shape.is_valid or shape.area < 6:
            continue
        if "building" in t:
            exclude.append(shape)
            if i == "211496814":
                continue
            height = number(t.get("height")) or number(t.get("building:levels")) * 3.15
            buildings.append([*polygon(shape), height, int(i)])
        elif (
            t.get("leisure") in ("park", "garden")
            or t.get("landuse") in ("grass", "forest")
            or t.get("natural") in ("wood", "scrub")
        ):
            green.append(polygon(shape))
            exclude.append(shape)
        elif t.get("amenity") == "parking":
            exclude.append(shape)
    if coast:
        shore = (
            max(linemerge(coast).geoms, key=lambda a: a.length)
            if linemerge(coast).geom_type == "MultiLineString"
            else linemerge(coast)
        )
        pts = list(shore.coords)
        if pts[0][0] > pts[-1][0]:
            pts.reverse()
        shape = Polygon(
            pts
            + [(6000, pts[-1][1]), (6000, -6500), (-6000, -6500), (-6000, pts[0][1])]
        ).buffer(0)
        if shape.geom_type == "MultiPolygon":
            shape = max(shape.geoms, key=lambda a: a.area)
        land.append(polygon(shape))
    if id == "castle":
        exclude.append(box(-100, -80, 100, 80))
    tree = STRtree(exclude)
    count = len(buildings)
    for p, h in tiles:
        if abs(p[0][0] - x) * a > r or abs(p[0][1] - y) * 110980 > r:
            continue
        shape = Polygon(project(p))
        if (
            not shape.is_valid
            or shape.area < 27
            or tree.query(shape, predicate="intersects").size
        ):
            continue
        buildings.append([*polygon(shape), max(0, h), 0])
    print(
        id, count, len(buildings) - count, len(roads), len(piers), len(land), flush=True
    )
    (out / (id + ".json")).write_text(
        json.dumps(
            {
                "origin": [x, y],
                "buildings": buildings,
                "roads": roads,
                "green": green,
                "land": land,
                "piers": piers,
                "special": special,
            },
            separators=(",", ":"),
        )
    )


if __name__ == "__main__":
    cache = Path(sys.argv[1])
    out = Path("public/maps")
    for folder in (cache, out):
        folder.mkdir(parents=True, exist_ok=True)
    extents = {
        "center": "34.582,36.772,34.609,36.795",
        "tower": "34.617,36.784,34.643,36.807",
        "castle": "34.135,36.448,34.163,36.469",
        "marina": "34.551,36.754,34.586,36.781",
        "ruins": "34.53,36.734,34.555,36.76",
    }

    for name, bbox in extents.items():
        fetch(name + ".osm", "https://api.openstreetmap.org/api/0.6/map?bbox=" + bbox)
    links = fetch(
        "links",
        "https://minedbuildings.z5.web.core.windows.net/global-buildings/dataset-links.csv",
    )
    tiles = []
    with links.open(newline="") as rows:
        for row in csv.DictReader(rows):
            if row["Location"] != "Turkey" or row["QuadKey"] not in (
                "122110223",
                "122112000",
            ):
                continue
            with gzip.open(fetch(row["QuadKey"] + ".gz", row["Url"])) as records:
                for line in records:
                    a = json.loads(line)
                    p = a["geometry"]["coordinates"][0]
                    x, y = p[0]
                    if any(
                        abs(x - lon) < 0.03 and abs(y - lat) < 0.025
                        for lon, lat in [
                            (34.58, 36.78),
                            (34.148, 36.456),
                        ]
                    ):
                        tiles.append((p, a["properties"]["height"]))

    make("port", "marina", 34.57, 36.77, 1070)
    make("castle", "castle", 34.1484, 36.45676, 1150)
    make("forum", "center", 34.589, 36.7843, 610)
