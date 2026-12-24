#!/usr/bin/env python3
"""Test the interactive figure of doc/start_here.rst in Chrome (without a window).

    python3 doc/tools/test_interactive.py [path of Chrome or Chromium]
"""

import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

FILES = Path(__file__).resolve().parents[1] / "_static" / "interactive"
PAGE = """<!DOCTYPE html><html><head><meta charset="utf-8">
<link rel="stylesheet" href="{files}/surface.css"></head><body>
<div id="cleed-interactive"></div><pre id="log"></pre>
<script>window.onerror = function (text) {{ document.getElementById("log").textContent += "ERROR " + text + "\\n"; }};</script>
<script src="{files}/nicu_data.js"></script><script src="{files}/surface.js"></script>
<script>
document.addEventListener("DOMContentLoaded", function () {{
  var root = document.getElementById("cleed-interactive"), slider = root.querySelector("input");
  var previous = "";
  function log(name) {{
    var curves = Array.from(root.querySelectorAll(".cleed-curves path"), function (line) {{ return line.getAttribute("d"); }});
    var changed = curves.map(function (line, i) {{ return line === previous[i] ? "-" : "x"; }}).join("");
    previous = curves;
    document.getElementById("log").textContent += [name, root.querySelector(".cleed-z").textContent,
      root.querySelector(".cleed-result").textContent, root.querySelectorAll(".cleed-minimum g circle").length,
      changed, curves.every(function (line) {{ return line.length > 200; }}),
      root.querySelector(".cleed-all").textContent, root.querySelectorAll("tbody tr").length].join("|") + "\\n";
  }}
  function move(value) {{ slider.value = value; slider.dispatchEvent(new Event("input")); }}
  log("start"); move(18); log("best"); move(18); log("again"); move(0); log("first"); move(30); log("last");
  root.querySelector("button").click(); log("all");
}});
</script></body></html>"""
# Name, height, result, number of points, curves which have changed (x) or not (-; black and blue
# curves in turn, the black ones never change), all curves drawn, text of the button, lines of the table
EXPECTED = """start|6.10 Å (2.02 Å above the first nickel layer)|R factor 0.30, energy shift -5.5 eV. Some maxima agree, others do not.|1|xxxxxxxxxx|true||31
best|6.16 Å (2.08 Å above the first nickel layer)|R factor 0.07, energy shift -0.5 eV. Very good agreement.|2|-x-x-x-x-x|true||31
again|6.16 Å (2.08 Å above the first nickel layer)|R factor 0.07, energy shift -0.5 eV. Very good agreement.|2|----------|true||31
first|5.80 Å (1.72 Å above the first nickel layer)|R factor 0.56, energy shift -1.0 eV. The curves do not agree.|3|-x-x-x-x-x|true||31
last|6.40 Å (2.32 Å above the first nickel layer)|R factor 0.78, energy shift -9.5 eV. The curves do not agree.|4|-x-x-x-x-x|true||31
all|6.40 Å (2.32 Å above the first nickel layer)|R factor 0.78, energy shift -9.5 eV. The curves do not agree.|31|----------|true|The smallest R factor is 0.07 at 6.16 Å.|31
"""


def main():
    names = ("google-chrome", "chromium", "chromium-browser", "chrome",
             "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome")
    chrome = sys.argv[1] if len(sys.argv) > 1 else next(filter(None, map(shutil.which, names)), None)
    if not chrome:
        sys.exit("Chrome not found")
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as name:
        page = Path(name) / "test.html"
        page.write_text(PAGE.format(files=FILES.as_uri()), encoding="utf-8")
        output = subprocess.run(
            [chrome, "--headless=new", "--disable-gpu", "--no-sandbox", f"--user-data-dir={name}/profile",
             "--allow-file-access-from-files", "--dump-dom", page.as_uri()],
            capture_output=True, text=True, encoding="utf-8", timeout=120, check=True,
        ).stdout
    found = re.search(r'<pre id="log">(.*?)</pre>', output, re.S)
    text = found[1] if found else output
    if text != EXPECTED:
        sys.exit(f"expected:\n{EXPECTED}\nfound:\n{text}")
    print("the interactive figure works")


if __name__ == "__main__":
    main()
