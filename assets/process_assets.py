"""Rebuild game-ready atlases from the supplied Escape from Pistachio artwork."""

import argparse
import json
from collections import deque
from pathlib import Path
from statistics import median
from zipfile import Path as ZipPath, ZipFile

from PIL import Image, ImageDraw, ImageOps

NEAREST = Image.Resampling.NEAREST
# The coordinates below replace rough strip boundaries on concept_2.png.
# Each group lists manually checked, nonuniform left/right cuts and a top/bottom window.
PLAYER = {
    "idle": ([305, 349, 399, 444, 493], 58, 121, 6, True),
    "run": ([520, 562, 605, 648, 693, 736], 59, 121, 12, True),
    "jump": ([783, 835, 887, 936, 988], 50, 116, 8, False),
    "knife_attack": ([300, 342, 379, 419], 153, 215, 18, False),
    "gun_attack": ([476, 517, 556, 604, 690], 154, 215, 18, False),
    "hurt": ([709, 759, 803], 155, 215, 8, False),
    "death": ([820, 873, 931, 985], 152, 209, 9, False),
}
ENEMIES = {
    "jar": ([36, 119, 193, 263, 320], 332, 411),
    "ashtota": ([359, 432, 497, 559, 621], 332, 401),
    "konafa": ([663, 744, 833, 902, 966], 321, 403),
    "croissant": ([25, 128, 207, 282, 349], 452, 531),
    "icecream": ([382, 462, 532, 579], 449, 534),
    "dubai": ([675, 772, 854, 917, 971], 451, 536),
    "king": ([1002, 1309], 308, 534),
}
EFFECTS = {
    "gun": ([1220, 1303, 1363, 1424, 1520], 33, 112, 22),
    "slash": ([1224, 1296, 1374], 119, 173, 18),
    "bomb": ([1246, 1308, 1401, 1521], 155, 256, 12),
}
TILES = {
    "grass": (25, 599, 99, 663), "stone": (104, 599, 171, 663),
    "brick": (179, 600, 245, 663), "sand": (257, 600, 317, 663),
    "crate": (325, 599, 389, 663), "mystery": (396, 599, 452, 663),
    "nut_block": (458, 599, 518, 663), "spikes": (524, 617, 612, 663),
    "honey": (618, 599, 702, 656),
    "ledge": (23, 684, 194, 748), "island": (210, 684, 296, 748),
    "beam": (306, 684, 409, 745), "ladder": (419, 669, 467, 752),
    "sign": (481, 669, 542, 736), "banner": (560, 669, 608, 750),
    "exit": (622, 668, 702, 751),
}
SCENES = {
    "street": (25, 814, 342, 987),
    "factory": (356, 805, 683, 986),
    "palace": (697, 805, 1016, 986),
}


def remove_backdrop(source, holes=(), logo=False):
    """Flood edge-connected purple pixels, leaving enclosed shading and black outlines."""
    image = source.convert("RGBA")
    w, h = image.size
    px = image.load()
    seen = bytearray(w * h)
    queue = deque([(x, y) for x in range(w) for y in (0, h - 1)])
    queue.extend((x, y) for y in range(h) for x in (0, w - 1))
    queue.extend((int(x * w), int(y * h)) for x, y in holes)
    while queue:
        x, y = queue.popleft()
        index = y * w + x
        if seen[index]:
            continue
        seen[index] = 1
        r, g, b, a = px[x, y]
        purple = 21 <= r <= 79 and g + 6 <= min(r, b) and abs(r - b) <= 23
        logo_shadow = logo and 32 <= r <= 61 and g <= 32 and 18 <= b <= 34 and r - g >= 8
        if a and not (purple or logo_shadow):
            continue
        px[x, y] = (0, 0, 0, 0)
        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            if 0 <= nx < w and 0 <= ny < h and not seen[ny * w + nx]:
                queue.append((nx, ny))
    return trim(image)


def trim(image):
    area = image.getbbox(alpha_only=True)
    if area is None:
        raise ValueError("A checked sprite crop has no visible pixels")
    return image.crop(area)


def strip(sheet, cuts, top, bottom):
    return [remove_backdrop(sheet.crop((left, top, right, bottom)))
            for left, right in zip(cuts, cuts[1:])]

def dominant_actor(image):
    """Drop small disconnected labels, neighbouring poses and floor marks."""
    w, h = image.size
    foreground = {(x, y) for y in range(h) for x in range(w) if image.getpixel((x, y))[3]}
    components = []
    while foreground:
        queue = [foreground.pop()]
        component = []
        while queue:
            x, y = queue.pop()
            component.append((x, y))
            for nx in range(x - 1, x + 2):
                for ny in range(y - 1, y + 2):
                    if (nx, ny) in foreground:
                        foreground.remove((nx, ny))
                        queue.append((nx, ny))
        components.append(component)
    dominant = max(components, key=len)
    keep = Image.new("RGBA", image.size)
    for pos in dominant:
        keep.putpixel(pos, image.getpixel(pos))
    return trim(keep)


def recolor_gold(image):
    alpha = image.getchannel("A")
    gold = ImageOps.colorize(image.convert("L"), "#5e341c", "#fff6a3", "#ef9d24")
    gold.putalpha(alpha)
    return gold


class AtlasWriter:
    def __init__(self, directory):
        self.directory = directory
        self.clips = {}

    def add(self, key, frames, fps=1, loop=True, cell=None, scale=1, anchors=None):
        if key in self.clips:
            raise ValueError(f"Duplicate animation {key}")
        if anchors is None:
            anchors = [im.width / 2 for im in frames]
        if cell:
            w, h = cell
        else:
            w = max(im.width for im in frames) + 4
            h = max(im.height for im in frames) + 4
        atlas = Image.new("RGBA", (w * len(frames), h))
        pivot = (w // 2, h - 2) if cell else (w // 2, h)
        records = []
        for index, (frame, anchor) in enumerate(zip(frames, anchors, strict=True)):
            room = min((pivot[0] - 1) / max(1, anchor),
                       (w - pivot[0] - 1) / max(1, frame.width - anchor),
                       (pivot[1] - 1) / frame.height)
            factor = min(scale, room)
            nw, nh = max(1, round(frame.width * factor)), max(1, round(frame.height * factor))
            resized = frame.resize((nw, nh), NEAREST)
            x = index * w
            atlas.paste(resized, (x + pivot[0] - round(nw * anchor / frame.width), pivot[1] - nh))
            records.append({"rect": [x, 0, w, h], "pivot": list(pivot)})
        file = key + ".png"
        target = self.directory / file
        target.parent.mkdir(parents=True, exist_ok=True)
        atlas.save(target, optimize=True)
        self.clips[key] = {"file": file, "fps": fps, "loop": loop, "frames": records}

    def scene(self, key, image):
        file = key + ".png"
        path = self.directory / file
        path.parent.mkdir(parents=True, exist_ok=True)
        image.convert("RGB").save(path, optimize=True)
        self.clips[key] = {"file": file, "fps": 1, "loop": True,
                           "frames": [{"rect": [0, 0, *image.size], "pivot": [image.width / 2, image.height]}]}

    def write(self):
        (self.directory / "manifest.json").write_text(
            json.dumps({"version": 1, "animations": self.clips}, indent=2) + "\n", encoding="utf-8")
        with (self.directory / "atlas.txt").open("w", encoding="utf-8", newline="\n") as index:
            index.write("pistachio-atlas 1\n")
            for key, clip in self.clips.items():
                index.write(f"{key} {clip['file']} {clip['fps']} {int(clip['loop'])} {len(clip['frames'])}\n")
                for frame in clip["frames"]:
                    index.write(" ".join(map(str, frame["rect"] + frame["pivot"])) + "\n")


def corrected_bomb(image):
    # Cover the generated misspelling on the existing white jar label.
    image = image.resize((image.width * 2, image.height * 2), NEAREST)
    w, h = image.size
    label = ImageDraw.Draw(image)
    label.polygon([(w*.12, h*.54), (w*.91, h*.59), (w*.87, h*.73), (w*.16, h*.75)],
                  fill="#fff0ca")
    label.text((w*.51, h*.65), "Nutella", anchor="mm", font_size=max(8, int(w*.19)),
               fill="#aa211e", stroke_width=0)
    return image


def load_image(path):
    with path.open("rb") as stream, Image.open(stream) as image:
        return image.convert("RGBA")


def build(assets, reference, output):
    manifest = json.loads((assets / "crop_manifest.json").read_text(encoding="utf-8"))
    sheet = load_image(reference / "concept_2.png")
    if sheet.size != (1536, 1024) or load_image(reference / "concept_1.png").size != (1536, 1024):
        raise ValueError("Unexpected concept sheet dimensions")
    for key, entry in manifest.items():
        x, y, right, bottom = entry["source_rect"]
        if load_image(assets / entry["file"]).size != (right - x, bottom - y):
            raise ValueError(f"Draft crop dimensions disagree with manifest for {key}")

    writer = AtlasWriter(output)
    player = {name: strip(sheet, cuts, top, bottom)
              for name, (cuts, top, bottom, _, _) in PLAYER.items()}
    for name in player.keys() - {"death"}:
        player[name] = [dominant_actor(frame) for frame in player[name]]
    player["gun_attack"][-1] = trim(player["gun_attack"][-1].crop(
        (0, 0, min(50, player["gun_attack"][-1].width), player["gun_attack"][-1].height)))
    for name, frames in player.items():
        _, _, _, fps, loop = PLAYER[name]
        # Last ranged pose leans toward its weapon. Keep the torso at the shared pivot.
        anchors = [im.width / 2 for im in frames]
        if name == "gun_attack":
            anchors[-1] = min(21, frames[-1].width / 2)
        writer.add("player/" + name, frames, fps, loop, (106, 74), 1.18, anchors)
    writer.add("player/punch", player["knife_attack"][:2] + player["gun_attack"][2:3],
               19, False, (106, 74), 1.18)
    writer.add("player/throw", [player["jump"][1], player["gun_attack"][2]],
               14, False, (106, 74), 1.18)

    for name, (cuts, top, bottom) in ENEMIES.items():
        frames = [dominant_actor(frame) for frame in strip(sheet, cuts, top, bottom)]
        target = {"icecream": 65, "king": 140}.get(name, 56)
        cell = (212, 152) if name == "king" else (100, 78)
        if name == "king":
            attack = remove_backdrop(sheet.crop((1277, 306, 1377, 378)))
            charge = remove_backdrop(sheet.crop((1303, 390, 1401, 457)))
            frames += [dominant_actor(attack), dominant_actor(charge)]
        # Relative spacing is preserved while the changing scale in the art board is corrected.
        normalized = [im.resize((round(im.width * target / im.height), target), NEAREST)
                      for im in frames]
        idle = normalized[:2] if name == "jar" else normalized[:1]
        for clip, poses, fps, loop in (
            ("idle", idle, 4, True), ("run", normalized, 9, True),
            ("jump", normalized[1:3] or normalized, 8, False),
            ("attack", normalized[-2:], 8, False), ("hurt", normalized[:1], 7, False),
        ):
            writer.add(f"{name}/{clip}", poses, fps, loop, cell)
        base = normalized[0]
        collapsed = [base.resize((base.width, round(base.height * factor)), NEAREST)
                     for factor in (1, .72, .43, .23)]
        writer.add(f"{name}/death", collapsed, 11, False, cell)

    for name, (cuts, top, bottom, fps) in EFFECTS.items():
        frames = (strip(sheet, cuts[:3], 192, bottom) + strip(sheet, cuts[2:], top, bottom)
                  if name == "bomb" else strip(sheet, cuts, top, bottom))
        writer.add("effects/" + name, frames, fps, False)
    for key, entry in manifest.items():
        if key.startswith(("items/", "weapons/", "ui/")):
            image = load_image(assets / entry["file"])
            clean = remove_backdrop(image, [(0.54, 0.28)] if key == "items/key" else (), key == "ui/logo")
            writer.add(key, [corrected_bomb(clean) if key == "items/bomb" else clean])
            if key == "items/pistachio":
                writer.add("items/golden", [recolor_gold(clean)])
    writer.add("items/max_health", [remove_backdrop(sheet.crop((905, 604, 967, 662)), [(0.49, 0.38)])])
    for name, area in TILES.items():
        tile = remove_backdrop(sheet.crop(area))
        writer.add("tiles/" + name, [dominant_actor(tile) if name != "spikes" else tile])
    for name, area in SCENES.items():
        writer.scene("backgrounds/" + name, sheet.crop(area))
    writer.write()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    directory = Path(__file__).resolve().parent
    parser.add_argument("--pack", type=Path, default=directory / "pistachio_assets.zip")
    parser.add_argument("--assets", type=Path)
    parser.add_argument("--reference", type=Path)
    parser.add_argument("--output", type=Path, default=directory / "processed")
    args = parser.parse_args()
    if args.assets or args.reference:
        if not (args.assets and args.reference):
            parser.error("--assets and --reference must be used together")
        build(args.assets, args.reference, args.output)
    else:
        with ZipFile(args.pack) as archive:
            root = ZipPath(archive)
            build(root / "assets", root / "reference", args.output)
