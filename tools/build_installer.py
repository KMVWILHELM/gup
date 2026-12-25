#!/usr/bin/env python3
"""Makes one self-contained install page from fm1-base's web installer: the package is inside the page, so it can be
saved and opened in Chrome or Edge from a computer's own disk.

    python3 tools/build_installer.py app/build/gup.fwsc VERSION OUT.html
"""
import base64
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "base" / "tools"))
import make_site as S  # noqa: E402


def once(html, a, b):
    if html.count(a) < 1:
        sys.exit(f"web/installer.html has changed: {a!r} is not in it")
    return html.replace(a, b)


def main(pkg, version, out):
    raw = Path(pkg).read_bytes()
    if b"FELUCCA-LOADER-1" not in raw:
        sys.exit(f"{pkg}: no update loader in it")
    conf = S.read_conf(ROOT / "app" / "fm1.toml")
    web = ROOT / "base" / "web"
    html = (web / "installer.html").read_text(encoding="utf-8")
    lib = "\n".join(S.strip_module((web / f).read_text(encoding="utf-8")) for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
    meta = json.dumps({"version": version, "product": S.product_of(raw), "backup": False, "res": None, "boot": None,
                       "pkg": "data:application/octet-stream;base64," + base64.b64encode(raw).decode()})
    html = once(html, '<p><a href="../" data-t="manual">Back to {{NAME}}</a></p>', "")
    html = once(html, "Installing can lose what {{NAME}} has saved.",
                "Installing can lose the presets and projects saved on your FM-1 now.")
    repo = conf.get("repo", "https://github.com/jakehandy/h1")
    for key, val in (("RES", ""), ("RES_JA", ""), ("NAME", conf["title"]), ("REPO", repo),
                     ("REPO_SHORT", re.sub(r"^https?://", "", repo)), ("LICENSE", conf["licence"]),
                     ("CREDITS", " " + conf["credits"])):
        html = html.replace("{{" + key + "}}", val)
    for mark, val in (("/*LIB*/", lib), ("/*META*/", meta), ("/*APP*/", "null")):
        html = once(html, mark, val)
    Path(out).write_text(html, encoding="utf-8")
    print(f"wrote {out}: {S.product_of(raw)}, {len(html) // 1024} KB")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:])
