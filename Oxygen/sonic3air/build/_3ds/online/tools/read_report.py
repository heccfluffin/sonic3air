#!/usr/bin/env python3
"""Makes something to look at out of the bug reports from Sonic 3 A.I.R. for the 3DS (see N3DSBugReport.h for the format).

    read_report.py report_2027-01-02_14-05.s3r ...      files, from the SD card or the PHOTOS page
    read_report.py https://....workers.dev              all reports on the server; REPORTS_KEY is in the environment
    read_report.py https://....workers.dev --wipe       and deletes the ones that were saved from the server

Each one becomes a folder with report.txt, log.txt, photo.png and clip.mp4 (with ffmpeg; otherwise clip.gif, with Pillow).
Whatever is in a report was written by somebody else: it's only ever treated as data."""

import json, os, shutil, struct, subprocess, sys, urllib.request, zlib

HEADER = b"S3AR\x01"
MAX_CLIP = 200 * 120 * 2 * 200


def read_chunks(data):
    if data[:5] != HEADER:
        raise ValueError("not a report")
    chunks, position = {}, 5
    while position + 8 <= len(data):
        name, size = data[position:position + 4].decode("ascii", "replace").strip(), struct.unpack_from("<I", data, position + 4)[0]
        if size > len(data) - position - 8:
            raise ValueError("the end is missing")
        chunks[name] = data[position + 8:position + 8 + size]
        position += 8 + size
    return chunks


def read_clip(clip):
    width, height, count = struct.unpack_from("<HHH", clip)
    if (width, height) != (200, 120) or not 0 < count <= 200:
        raise ValueError("a strange clip")
    times = struct.unpack_from("<%dH" % count, clip, 6)
    data = zlib.decompressobj().decompress(clip[6 + count * 2:], MAX_CLIP)
    size, frames, before = width * height * 2, [], 0
    if len(data) != size * count:
        raise ValueError("a damaged clip")
    for k in range(count):
        before ^= int.from_bytes(data[k * size:(k + 1) * size], "little")
        pixels = before.to_bytes(size, "little")
        rgb = bytearray()
        for (color,) in struct.iter_unpack("<H", pixels):
            r, g, b = color >> 11, color >> 5 & 63, color & 31
            rgb += bytes((r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2))
        frames.append(bytes(rgb))
    return width, height, times, frames


def save_clip(clip, folder):
    width, height, times, frames = read_clip(clip)
    if shutil.which("ffmpeg"):
        # 20 pictures a second, each shown for as long as it was in the game
        raw, shown, now = bytearray(), 0, 0
        for frame, time in zip(frames, times):
            now += time
            while shown * 50 < now:
                raw += frame
                shown += 1
        command = ["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (width, height), "-r", "20", "-i", "-",
                   "-vf", "scale=iw*4:ih*4:flags=neighbor", "-pix_fmt", "yuv420p", "-crf", "20", "-movflags", "+faststart", os.path.join(folder, "clip.mp4")]
        subprocess.run(command, input=bytes(raw), check=True)
        return "clip.mp4"
    from PIL import Image
    pictures = [Image.frombytes("RGB", (width, height), frame).resize((width * 2, height * 2), 0) for frame in frames]
    pictures[0].save(os.path.join(folder, "clip.gif"), save_all=True, append_images=pictures[1:], duration=[max(time, 20) for time in times], loop=0)
    return "clip.gif"


def save_report(data, folder):
    chunks = read_chunks(data)
    os.makedirs(folder, exist_ok=True)
    text = lambda name: chunks.get(name, b"").decode("utf-8", "replace")
    with open(os.path.join(folder, "report.txt"), "w", encoding="utf-8") as file:
        file.write(text("TEXT").strip() + "\n\n" + text("INFO"))
    for name, path in (("LOG", "log.txt"), ("LOGB", "log_before_crash.txt")):
        if name in chunks:
            with open(os.path.join(folder, path), "w", encoding="utf-8") as file:
                file.write(text(name))
    if chunks.get("SHOT", b"").startswith(b"\x89PNG"):
        with open(os.path.join(folder, "photo.png"), "wb") as file:
            file.write(chunks["SHOT"])
    clip = ""
    if "CLIP" in chunks:
        clip = ", " + save_clip(chunks["CLIP"], folder)
    print("%s: %s%s\n    %s" % (folder, ", ".join("%s %d KB" % (name, (len(chunk) + 1023) // 1024) for name, chunk in chunks.items()), clip, text("TEXT").strip()[:300]))


def ask(address, method="GET"):
    key = os.environ.get("REPORTS_KEY", "")
    request = urllib.request.Request(address, method=method, headers={"User-Agent": "read_report", **({"Authorization": "Bearer " + key} if key else {})})
    with urllib.request.urlopen(request, timeout=120) as answer:
        return answer.read()


def main():
    places = [argument for argument in sys.argv[1:] if not argument.startswith("--")]
    if not places:
        sys.exit(__doc__)
    for place in places:
        if not place.startswith(("http://", "https://")):
            with open(place, "rb") as file:
                save_report(file.read(), os.path.splitext(os.path.basename(place))[0])
            continue
        base = place.rstrip("/") + "/v1/reports"
        reports = json.loads(ask(base))
        print("%d reports" % len(reports))
        for report in reports:
            address = "%s/%d" % (base, report["number"])
            try:
                save_report(ask(address), "report_%d" % report["number"])
            except (ValueError, struct.error, zlib.error, subprocess.CalledProcessError) as problem:
                print("report_%d: %s, left on the server" % (report["number"], problem))
                continue
            if "--wipe" in sys.argv:
                ask(address, "DELETE")


main()
