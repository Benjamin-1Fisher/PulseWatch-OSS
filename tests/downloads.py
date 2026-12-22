"""Check public README links and release assets without GitHub credentials."""
import hashlib
import json
import os
import time
import re
import subprocess
import zipfile
from pathlib import Path

repo = "Benjamin-1Fisher/PulseWatch-OSS"
out = Path("build/link-check")
out.mkdir(parents=True, exist_ok=True)


def fetch(url, target):
    subprocess.run(["curl.exe" if os.name == "nt" else "curl",
                    "-fsSL", "--retry", "2", "--connect-timeout", "10",
                    "--max-time", "60", url, "-o", str(target)], check=True)


fetch(f"https://api.github.com/repos/{repo}/releases?per_page=100&check={int(time.time())}", out / "releases.json")
assets = {a["browser_download_url"]: a["digest"].split(":")[1]
          for release in json.loads((out / "releases.json").read_bytes())
          for a in release["assets"]}
readme = Path("README.md").read_text(encoding="utf8")
links = set(re.findall(r'https://github.com/[^" )\n]+/[^" )\n]+\.(?:exe|zip|sha256)(?=[" )\n])', readme))
assert len(links) >= 6, links
hashes = {line.split()[1]: line.split()[0] for line in
          Path("downloads/SHA256SUMS").read_text().splitlines()}
for index, url in enumerate(sorted(links | set(assets))):
    name = url.rsplit("/", 1)[-1]
    target = out / str(index) / name
    target.parent.mkdir(exist_ok=True)
    fetch(url, target)
    data = target.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    expected = assets[url] if "/releases/download/" in url else hashes[name]
    assert digest == expected, url
    if name.endswith(".exe"):
        assert data.startswith(b"MZ")
    if name.endswith(".zip"):
        with zipfile.ZipFile(target) as z:
            assert z.testzip() is None
    if name.endswith(".sha256"):
        assert data.split()[0].decode() == assets[url[:-7]]
    print("OK", url, flush=True)
for index, url in enumerate(set(re.findall(r'https://github.com/[^" )\n]+/(?:blob|tree|releases/tag)/[^" )\n]+', readme))):
    fetch(url, out / f"page{index}.html")
    print("Page OK", url, flush=True)
