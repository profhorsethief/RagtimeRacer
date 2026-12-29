#!/usr/bin/env python3

import hashlib
import json
import re
import subprocess
from pathlib import Path
from html.parser import HTMLParser
from urllib.parse import urljoin, urlparse

ROOT = Path(__file__).resolve().parents[2]
WORK = ROOT / "build/soundtrack"
AUDIT = ROOT / "audit/phase5"
SF = Path("/usr/share/sounds/sf2/FluidR3_GM.sf2")

BASE = "https://www.mutopiaproject.org"
CATALOG = BASE + "/cgibin/make-table.cgi?Composer=JoplinS"

TRACKS = [
    ("elite-syncopations", "Elite Syncopations", 1902, 1540),
    ("the-entertainer", "The Entertainer", 1902, 263),
    ("the-strenuous-life", "The Strenuous Life", 1902, None),
    ("original-rags", "Original Rags", 1899, 345),
    ("the-easy-winners", "The Easy Winners", 1901, 352),
    ("solace", "Solace", 1909, 482),
]

class Links(HTMLParser):
    def __init__(self):
        super().__init__()
        self.links = []

    def handle_starttag(self, tag, attrs):
        if tag == "a":
            href = dict(attrs).get("href")
            if href:
                self.links.append(href)

def run(*args):
    subprocess.run(
        [str(a) for a in args],
        check=True
    )

def download(url, dest):
    temp = dest.with_name(dest.name + ".part")
    run("curl", "-fsSL", "--retry", "3", url, "-o", temp)
    temp.replace(dest)

def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1048576), b""):
            h.update(block)
    return h.hexdigest()

def get_links(html, page):
    parser = Links()
    parser.feed(html)
    return list(dict.fromkeys(
        urljoin(page, link) for link in parser.links
    ))

def find_catalog_page(title):
    catalog_file = AUDIT / "mutopia-joplin-catalog.html"
    download(CATALOG, catalog_file)

    links = get_links(
        catalog_file.read_text(errors="replace"),
        CATALOG
    )

    pages = [
        url for url in links
        if "piece-info.cgi?id=" in url
    ]

    for url in pages:
        temp = AUDIT / "catalog-candidate.html"
        download(url, temp)
        html = temp.read_text(errors="replace")

        if re.search(
            r"<h[12][^>]*>\s*" +
            re.escape(title) +
            r"\s*</h[12]>",
            html,
            re.I
        ):
            temp.unlink()
            return url

    raise RuntimeError(f"Catalog entry not found: {title}")

def produce(slug, title, year, piece_id):
    print(f"\n=== {title.upper()} ===", flush=True)

    page = (
        BASE + f"/cgibin/piece-info.cgi?id={piece_id}"
        if piece_id is not None
        else find_catalog_page(title)
    )

    page_file = AUDIT / f"{slug}-source.html"
    download(page, page_file)

    html = page_file.read_text(errors="replace")

    assert "Public Domain" in html, "License marker missing"
    assert title.lower() in html.lower(), "Title mismatch"
    assert "Joplin" in html, "Composer mismatch"

    links = get_links(html, page)

    midi_urls = [
        url for url in links
        if urlparse(url).path.lower().endswith(
            (".mid", ".midi")
        )
    ]

    source_urls = [
        url for url in links
        if urlparse(url).path.lower().endswith(
            (".ly", ".zip")
        )
    ]

    assert len(midi_urls) == 1, midi_urls
    assert len(source_urls) == 1, source_urls

    midi = WORK / "source" / f"{slug}.mid"
    suffix = Path(urlparse(source_urls[0]).path).suffix
    score = WORK / "source" / f"{slug}{suffix}"
    wav = WORK / "rendered" / f"{slug}.wav"
    ogg = WORK / "encoded" / f"{slug}.ogg"

    download(midi_urls[0], midi)
    download(source_urls[0], score)

    assert midi.read_bytes()[:4] == b"MThd"
    assert score.stat().st_size > 100

    if suffix.lower() == ".zip":
        import zipfile
        with zipfile.ZipFile(score) as archive:
            assert archive.testzip() is None

    run(
        "fluidsynth", "-ni",
        "-g", "0.7",
        "-r", "44100",
        "-F", wav, SF, midi
    )

    run(
        "ffmpeg", "-hide_banner", "-loglevel", "error",
        "-y", "-i", wav,
        "-af", "loudnorm=I=-18:TP=-1.5:LRA=11",
        "-ar", "44100", "-ac", "2",
        "-c:a", "libvorbis", "-q:a", "4",
        "-metadata", f"title={title}",
        "-metadata", "composer=Scott Joplin",
        "-metadata", f"date={year}",
        "-metadata", "album=Ragtime Racer",
        ogg
    )

    run(
        "ffmpeg", "-v", "error", "-xerror",
        "-i", ogg, "-f", "null", "-"
    )

    probe = json.loads(subprocess.check_output([
        "ffprobe", "-v", "error",
        "-show_streams", "-show_format",
        "-of", "json", str(ogg)
    ]))

    stream = probe["streams"][0]
    duration = float(probe["format"]["duration"])

    assert stream["codec_name"] == "vorbis"
    assert stream["sample_rate"] == "44100"
    assert stream["channels"] == 2
    assert duration > 30

    loudness = subprocess.run([
        "ffmpeg", "-hide_banner",
        "-i", str(ogg),
        "-af", "ebur128=peak=true",
        "-f", "null", "-"
    ], capture_output=True, text=True, check=True).stderr

    (AUDIT / f"{slug}-loudness.txt").write_text(loudness)

    summary = loudness.rsplit("Summary:", 1)[-1]

    integrated = float(re.search(
        r"I:\s*(-?[\d.]+)\s*LUFS", summary
    ).group(1))

    peak = float(re.search(
        r"Peak:\s*(-?[\d.]+)\s*dBFS", summary
    ).group(1))

    record = {
        "title": title,
        "composer": "Scott Joplin",
        "year": year,
        "source_page": page,
        "midi_url": midi_urls[0],
        "score_url": source_urls[0],
        "transcription_license": "Public Domain",
        "soundfont": "FluidR3 GM",
        "duration_seconds": duration,
        "integrated_lufs": integrated,
        "true_peak_dbtp": peak,
        "encoded_bytes": ogg.stat().st_size,
        "sha256": {
            str(p.relative_to(ROOT)): digest(p)
            for p in (page_file, midi, score, wav, ogg)
        }
    }

    record["master_pass"] = (
        abs(integrated + 18) <= 1.0
        and peak <= -1.5
    )

    (AUDIT / f"{slug}-production.json").write_text(
        json.dumps(record, indent=2) + "\n"
    )

    print(
        f"{title}: {duration:.1f}s, "
        f"{integrated:.1f} LUFS, "
        f"{peak:.1f} dBTP, "
        f"{ogg.stat().st_size / 1048576:.2f} MiB",
        flush=True
    )

    assert record["master_pass"], "Master needs adjustment"

for directory in ("source", "rendered", "encoded"):
    (WORK / directory).mkdir(parents=True, exist_ok=True)

assert SF.is_file()

failures = []

for track in TRACKS:
    try:
        produce(*track)
    except Exception as exc:
        failures.append((track[0], str(exc)))
        print(f"FAILED: {track[0]}: {exc}", flush=True)

print("\n=== BATCH PRODUCTION SUMMARY ===")
print(f"Passed: {len(TRACKS) - len(failures)}/{len(TRACKS)}")

for slug, error in failures:
    print(f"FAILED: {slug}: {error}")

raise SystemExit(bool(failures))
