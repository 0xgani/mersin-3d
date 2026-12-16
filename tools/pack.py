"""Convert local GIS extracts into two independently downloadable WebAssembly inputs."""

import gzip
import json
import struct
import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt

out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
maps = Path("public/maps")


def read(key):
    return json.loads((maps / (key + ".json")).read_bytes())


def bundle(island):
    data = read("castle" if island else "sahil")
    blob = bytearray(b"MRS2")

    def write(fmt, *values):
        blob.extend(struct.pack("<" + fmt, *values))

    def series(items, action):
        write("I", len(items))
        for item in items:
            action(item)

    def line(points):
        write("H", len(points))
        for x, z in points:
            write("ii", round(x * 10), round(z * 10))

    def polygon(poly):
        line(poly[0])
        write("I", len(poly[1]))
        write(f"{len(poly[1])}H", *poly[1])

    def building(b):
        polygon(b)
        write("fI", b[2], b[3])

    def road(r):
        line(r[0])
        flags = int(r[2]) + 2 * int(r[3])
        if len(r) > 4:
            flags += 4 * int(r[4] == "Adnan Menderes Bulvarı") + 8 * int(
                r[5] == "cycleway"
            )
        write("fB", r[1], flags)

    write("B", island)
    series(data["land"], polygon)
    series(data["buildings"], building)
    series(data["roads"], road)
    series(data["green"], polygon)
    if island:
        line(data["special"]["557210886"])
        line(data["special"]["557210887"])
    else:
        line(data["shore"])
        series(read("port")["piers"], line)
        series(
            [
                b
                for b in read("forum")["buildings"]
                if b[3] in (217477732, 1495440270, 1495440271, 1495440272)
            ],
            building,
        )
        blob.extend((maps / "neighbourhoods.u8").read_bytes())
        terrain = np.fromfile(maps / "terrain.u16", "<u2").reshape((513, 641))
        # Roads and building bases sit on the one-metre city plane. Keep the
        # coarse DEM below it in every cell crossed by a street, not just at
        # its endpoints. A one-cell shoulder softens the edge of the cut.
        ground = terrain[::2, ::2].copy()
        streets = Image.new("1", (321, 257))
        draw = ImageDraw.Draw(streets)
        for points, *_ in data["roads"]:
            draw.line(
                [(round(x / 128 + 160), round(z / 128 + 192)) for x, z in points],
                fill=1,
            )
        distance = distance_transform_edt(~np.array(streets))
        limit = 36 + 36 * np.maximum(0, distance - 2)
        np.minimum(ground, limit, out=ground, casting="unsafe")
        blob.extend(ground.tobytes())

    # Distance to dry land. Include the island and mainland on a single grid.
    w, h, step = (1536, 1536, 2) if island else (2048, 1536, 8)
    x0, z0 = -768 * step, -768 * step
    mask = Image.new("1", (w, h), 1)
    for pts, _ in data["land"]:
        ImageDraw.Draw(mask).polygon(
            [((x - x0) / step, (z - z0) / step) for x, z in pts], fill=0
        )
    distance = distance_transform_edt(np.array(mask)) * step
    write("HHfff", w, h, x0, z0, step)
    blob.extend(np.uint8(np.minimum(255, distance)).tobytes())
    name = "kizkalesi" if island else "mersin"
    (out / (name + ".bin.gz")).write_bytes(
        gzip.compress(blob, compresslevel=6, mtime=0)
    )


def convert(args, dest):
    subprocess.run(
        ["magick", *args, "-strip", "-quality", "88", out / dest], check=True
    )


for island in (False, True):
    bundle(island)
convert([maps / "sentinel.webp", "-resize", "1536x"], "terrain.webp")
for suffix in ("Diffuse", "nor_gl", "arm"):
    tiles = [
        "rock_face_03",
        "patterned_paving",
        "sandstone_blocks_05",
        "white_sandstone_bricks_03",
        "plastered_wall_02",
        "palm_bark",
        "gravel_floor_02",
    ]
    # Sea ripples use one extra normal map without a colour or ARM layer.
    if suffix == "nor_gl":
        tiles.append("mossy_rock")
    convert(
        [
            *[f"public/pbr/{name}_{suffix}.webp" for name in tiles],
            "-resize",
            "512x512!",
            "-append",
        ],
        suffix + ".webp",
    )
