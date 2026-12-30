#!/usr/bin/env python3
"""Test the page doc/try_it.rst in a browser. It must be built with the programs (build_web_programs.sh).

    python3 doc/tools/test_try_it.py [--browser chrome] [--native <directory>] doc/_build/html

Browsers are chrome (the installed one), chromium, firefox and webkit. With --native, the programs
cleed_nsym and crfac of a native build calculate the same files, and all numbers must be the same.
--without-programs tests a page which was built without them. --picture writes the drawings of the page
after the scan to doc/_static/figures/try_it.svg, the picture for browsers which cannot calculate.
Needs playwright (python3 -m pip install playwright).
"""

import argparse
import csv
import datetime
import functools
import gzip
import http.server
import io
import json
import math
import os
import re
import subprocess
import tempfile
import threading
import zipfile
from hashlib import sha256
from itertools import zip_longest
from pathlib import Path

# from a native build: height, R factor, energy shift
SCAN = """fcc 1.80 0.6059 4.0
fcc 1.84 0.7497 6.0
fcc 1.88 0.9012 7.5
fcc 1.92 0.9630 -10.0
fcc 1.96 0.6917 -10.0
fcc 2.00 0.4400 -8.5
fcc 2.04 0.1948 -5.0
fcc 2.08 0.0825 -1.5
fcc 2.12 0.1863 1.5
fcc 2.16 0.4026 3.5
fcc 2.20 0.6334 5.0
fcc 2.24 0.8597 7.0
fcc 2.28 0.9806 -10.0
fcc 2.32 0.7709 -10.0
fcc 2.36 0.6221 -7.5"""


class Server(http.server.SimpleHTTPRequestHandler):
    """Compresses texts and programs like GitHub Pages, and counts the bytes"""

    sent = {}
    missing = ()  # names of files
    cache = "max-age=600"
    # No other servers, and no workers from "blob:". The theme of the documentation has scripts and styles in the page.
    policy = "default-src 'self'; script-src 'self' 'unsafe-inline' 'wasm-unsafe-eval'; style-src 'self' 'unsafe-inline'; img-src 'self' data:"

    def do_GET(self):
        path = Path(self.translate_path(self.path))
        if not path.is_file() or path.name in self.missing:
            self.send_error(404)
            return
        data = path.read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", self.guess_type(str(path)))
        self.send_header("Cache-Control", self.cache)
        self.send_header("Content-Security-Policy", self.policy)
        if path.suffix in (".html", ".js", ".css", ".json", ".wasm", ".svg") and "gzip" in self.headers.get("Accept-Encoding", ""):
            data = gzip.compress(data)
            self.send_header("Content-Encoding", "gzip")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)
        self.sent.setdefault(path.name, []).append(len(data))

    def log_message(self, *_):
        pass


def find(directory, name):
    return next(str(path) for path in sorted(Path(directory).resolve().rglob(name))
                if path.is_file() and os.access(path, os.X_OK))


ROOT = Path(__file__).resolve().parents[2]
INPUTS = {"Ni111_Cu.inp", "Ni111_Cu.bul", "Ni111_Cu.ctr", "Cu_BVH.phs", "Ni_BVH.phs",
          "nicu_11.smo2", "nicu_10.fsm", "nicu_01.fsm", "nicu_02.fsm", "nicu_20.fsm"}
CURVES = {f"iv.{i:02}{kind}" for i in range(1, 6) for kind in "et"}
NOTICE = "The five measured curves came with the first public CLEED release and name neither the experimenter nor a licence."
CATALOGUE = "https://github.com/Liam-Deacon/CLEED/blob/master/examples/measured/DATA_SETS.rst#already-in-cleed"


def contents(archive, file):
    """Read one UTF-8 member without changing spaces or line endings."""
    return archive.read("cleed-try-it/" + file).decode()


def compare(mine, browser, line, comparison, version, revision):
    """Require identical printed headers, energies in eV, intensities and full comparison line."""
    headers = ("#vn ", "#rv ", "#en ", "#bn ", "#bi ")
    expected = [row for row in mine.splitlines() if row.startswith(headers)]
    actual = [row for row in browser.splitlines() if row.startswith(headers)]
    assert expected == actual, "different version, revision, energies or beams"
    vn, rv, energy, count, *beams = expected
    assert vn.startswith(f"#vn cleed_nsym ({version} ") and rv == "#rv " + revision, (vn, rv)
    assert energy.startswith("#en 108 ") and count == f"#bn {len(beams)}" and beams, (energy, count)
    assert all(row.startswith(f"#bi {i} ") for i, row in enumerate(beams)), "beam order"
    rows = [[row for row in text.splitlines() if not row.startswith("#")] for text in (mine, browser)]
    assert len(rows[0]) == len(rows[1]) == 108, "wrong number of energies"
    for i, (left, right) in enumerate(zip(*rows), 1):
        assert left == right, f"different energy or intensity at row {i}"
        values = left.split()
        assert len(values) == len(beams) + 1 and all(math.isfinite(float(x)) for x in values), i
    assert comparison.splitlines() == line.splitlines() and len(line.splitlines()) == 1, "different crfac line"
    values = line.partition("#")[0].split()
    assert len(values) == 4 and all(math.isfinite(float(x)) for x in values), line


def negative_controls(mine, browser, line, comparison, version, revision):
    """One intensity digit and a different source revision must each break replay."""
    changed = re.sub(r"^(\d+\.\d+ +)(\d)", lambda m: m[1] + str((int(m[2]) + 1) % 10), browser, count=1, flags=re.M)
    wrong = browser.replace("#rv " + revision, "#rv " + ("0" if revision[0] != "0" else "1") + revision[1:])
    for text, reason in ((changed, "different energy or intensity"), (wrong, "different version, revision")):
        assert text != browser
        try:
            compare(mine, text, line, comparison, version, revision)
        except AssertionError as error:
            assert reason in str(error), error
        else:
            raise AssertionError("accepted " + reason)


def native(directory, archive, assets):
    """Replay one export with native programs from this checkout, comparing at printed precision."""
    commit, date = subprocess.check_output(["git", "log", "-1", "--date=short", "--format=%H %cd"],
                                           cwd=ROOT, text=True).split()
    version = (ROOT / "VERSION").read_text().strip().split("-")[0]
    revision = commit[:12] + " " + date
    receipt = json.loads(contents(archive, "receipt.json"))
    assert receipt["commit"] == receipt["page_commit"] == commit and receipt["version"] == version, \
        "build the page and both programs from this commit, without changes"
    leed, crfac = find(directory, "cleed_nsym"), find(directory, "crfac")
    info = subprocess.check_output([crfac, "--version"], text=True)
    assert info.startswith(f"crfac - version {version} ") and "Revision: " + revision in info.splitlines(), info[:100]
    for provider in receipt["providers"]:
        data = (assets / provider["file"]).read_bytes()
        assert provider["version"] == (version if provider["name"] == "cleed_nsym" else None)
        assert sha256(data).hexdigest() == provider["sha256"], provider["file"]
        assert revision.encode() in data and version.encode() in data, provider["file"]
    print("  replay", commit, version, "inputs", json.dumps(receipt["inputs"], sort_keys=True))
    print("  browser", receipt["providers"], "native", [sha256(Path(path).read_bytes()).hexdigest() for path in (leed, crfac)])
    with tempfile.TemporaryDirectory() as name:
        folder = Path(name)
        for file in INPUTS:
            (folder / file).write_bytes(archive.read("cleed-try-it/" + file))
        environment = {**os.environ, "CLEED_PHASE": str(folder)}
        subprocess.run([leed, "-i", "Ni111_Cu.inp", "-b", "Ni111_Cu.bul", "-o", "mine.res"],
                       cwd=folder, env=environment, check=True, capture_output=True)
        line = subprocess.check_output([crfac, "-c", "Ni111_Cu.ctr", "-t", "mine.res"], cwd=folder, text=True)
        args = ((folder / "mine.res").read_text(), contents(archive, "browser.res"), line,
                contents(archive, "rfactor"), version, revision)
        compare(*args)
        negative_controls(*args)
        assert "  " + line.rstrip("\n") + "\n" in contents(archive, "README.txt"), "different README comparison"
    return line.rstrip("\n")


def check_time(record):
    """Check UTC calculation time and elapsed seconds."""
    assert record["completed_utc"].endswith("Z")
    datetime.datetime.fromisoformat(record["completed_utc"].removesuffix("Z"))
    assert math.isfinite(record["duration_s"]) and record["duration_s"] >= 0


def check_archive(archive, scan=False):
    """Check exact member bytes, hashes, data notice, comparison in eV and scan state."""
    files = INPUTS | CURVES | {"browser.res", "README.txt", "rfactor"}
    if scan:
        files.add("scan.csv")
    names = {"cleed-try-it/" + file for file in files | {"receipt.json"}}
    assert archive.testzip() is None and sorted(archive.namelist()) == sorted(names), archive.namelist()
    note = json.loads(contents(archive, "receipt.json"))
    assert note["schema"] == "leed.run/1" and note["program"] == "CLEED"
    assert sorted(p["file"] for p in note["providers"]) == ["cleed_nsym.wasm", "crfac.wasm"]
    for provider in note["providers"]:
        assert provider["file"] == provider["name"] + ".wasm" and re.fullmatch("[a-f0-9]{64}", provider["sha256"])
    assert sorted(entry["file"] for entry in note["files"]) == sorted(files)
    inputs = {}
    for entry in note["files"]:
        file = entry["file"]
        assert entry["sha256"] == sha256(archive.read("cleed-try-it/" + file)).hexdigest(), file
        if file in INPUTS:
            inputs[entry["role"]] = entry["sha256"]
        if file.startswith("nicu_") or file in CURVES and file.endswith("e"):
            assert entry["licence"] == "not stated by the source", file
    assert len(inputs) == len(INPUTS) and inputs == note["inputs"]
    assert note["source"]["measurements"] == NOTICE and note["source"]["url"] == CATALOGUE
    assert NOTICE + "\n" + CATALOGUE in contents(archive, "README.txt")
    assert "The files belong to CLEED" not in contents(archive, "README.txt")
    assert "Measured curves, licence: not stated by the source" in note["warnings"]
    check_time(note)
    r, _, shift, span = map(float, contents(archive, "rfactor").partition("#")[0].split())
    assert note["result"]["r_factor"] == {"name": "Rp", "value": r, "shift": shift, "energy_range": span}
    settings = note["settings"]
    assert settings["comparison_potential"] == 4 and settings["shifts"] == [-10, 10, 0.5]
    assert settings["workers"] == len(settings["arguments"]["cleed_nsym"])
    assert settings["arguments"]["crfac"] == ["-c", "curves.ctr", "-t", "result.res", "-w", "iv", "-o", "rfactor"]
    assert bool(note["scan"]) == scan
    if scan:
        rows = list(csv.DictReader(io.StringIO(contents(archive, "scan.csv"))))
        for run in note["scan"]["runs"]:
            check_time(run)
            points = [row for row in rows if row["site"] == run["site"]]
            assert len(points) == run["count"] and all(row["state"] == run["state"] for row in points)
    return note


def download(page):
    """Download the current ZIP and check its settings against all six controls."""
    with page.expect_download() as event:
        page.get_by_role("button", name="Download results, inputs and receipt").click()
    archive = zipfile.ZipFile(io.BytesIO(Path(event.value.path()).read_bytes()))
    note = check_archive(archive, page.locator(".cleed-try-scans").is_visible())
    assert note["settings"]["workers"] in (1, page.evaluate("Math.min(navigator.hardwareConcurrency || 2, 3)"))
    for control in ("site", "height", "spacing", "potential", "damping", "vibration"):
        value = page.locator("#cleed-try-" + control).input_value()
        assert note["settings"][control] == (value if control == "site" else float(value)), control
    return archive


# Answers of the web workers wait while "waiting" is a list. "broken": the workers fail. "texts": all results.
# release(1): the first worker fails instead of its answer.
CONTROL = """() => {
  const Original = window.Worker;
  window.waiting = null;
  window.broken = false;
  window.terminated = 0;
  window.Worker = class extends Original {
    terminate() { window.terminated++; super.terminate(); }
    set onmessage(action) {
      super.onmessage = (event) => {
        const answer = () => window.broken ? this.failure({ message: "out of memory" }) : action(event);
        if (window.waiting) { window.waiting.push(answer); } else {
          answer();
          if (event.data.result?.rfactor && --window.remaining === 0) window.waiting = [];
        }
      };
    }
    set onerror(action) { this.failure = action; super.onerror = action; }
  };
  window.release = (failures = 0) => {
    const answers = window.waiting;
    window.waiting = null;
    answers.forEach((answer, i) => { window.broken = i < failures; answer(); });
    window.broken = false;
  };
}"""
RECORD = """() => {
  const result = document.querySelector(".cleed-try-result");
  window.texts = [];
  new MutationObserver(() => window.texts.push(result.textContent)).observe(result, { childList: true, characterData: true, subtree: true });
}"""


def open_page(browser, address, script=None, **options):
    """A page which may not have an error or a request to another server"""
    context = browser.new_context(**options)
    page = context.new_page()
    page.problems = []
    page.on("pageerror", lambda error: page.problems.append(str(error)))
    page.on("request", lambda request: request.url.startswith((address.rsplit("/", 1)[0], "blob:", "data:")) or page.problems.append(request.url))
    if script:
        page.add_init_script(f"({script})()")
    page.goto(address)
    return page


def close(page):
    assert not page.problems, page.problems
    page.context.close()


def move(page, value, name="Height of copper above"):
    page.get_by_label(name).evaluate(
        "(slider, value) => { slider.value = value; slider.dispatchEvent(new Event('input', { bubbles: true })); }", value)


def look(page, selector):
    """Colour and strength of a line"""
    return page.locator(selector).first.evaluate("(line) => { const style = getComputedStyle(line); return [style.stroke, style.opacity]; }")


def check_values(page, archive):
    """Visit the table by keyboard and compare both energy columns and all intensity digits."""
    summary = page.locator(".cleed-try-values summary")
    summary.focus()
    summary.press("Enter")
    beam = page.get_by_label("Beam", exact=True)
    expect(beam).to_be_visible()
    expect(page.locator(".cleed-try-values")).to_contain_text("arbitrary units")
    rows = page.locator(".cleed-try-values tbody tr")
    page.emulate_media(color_scheme="dark")
    expect(page.locator("#cleed-try")).to_have_css("background-color", "rgb(20, 35, 50)")
    assert look(page, ".cleed-try-curves .theory") != look(page, ".cleed-try-curves .measured")
    for index in (2, 3, 4, 5, 1):
        base = f"iv.{index:02}"
        beam.select_option(base)
        columns = [[line.split() for line in contents(archive, base + suffix).splitlines()
                    if line and not line.startswith("#")] for suffix in "et"]
        expected = [a + b for a, b in zip_longest(*columns, fillvalue=["", ""])]
        expect(rows).to_have_count(len(expected))
        assert rows.evaluate_all("(rows) => rows.map(r => Array.from(r.cells, c => c.textContent))") == expected, base
        assert page.locator("#cleed-try").evaluate("el => el.scrollWidth <= el.clientWidth && el.getBoundingClientRect().right <= innerWidth")
    before = json.loads(contents(archive, "receipt.json"))
    after = json.loads(contents(download(page), "receipt.json"))
    assert after["result"]["beam"] == "(1,1) + (2,-1)"
    for key in ("duration_s", "completed_utc", "inputs", "files"):
        assert before[key] == after[key], key
    summary.press("Enter")
    page.emulate_media(color_scheme="light")


def check_stop(browser, address):
    """Stop a blocked fetch, the first run, a slider run and a scan after exactly two heights."""
    script = """() => {
      const get = window.fetch;
      window.fetch = (url, options) => {
        if (!url.endsWith("input.json") || window.pending) return get(url, options);
        window.pending = options.signal;
        return new Promise((resolve, reject) => { window.late = () => reject(new Error("old request")); });
      };
      window.waiting = [];
    }"""
    page = open_page(browser, address, "() => { (" + CONTROL + ")(); (" + script + ")(); }")
    result = page.locator(".cleed-try-result")
    stop = page.get_by_role("button", name="Stop", exact=True)
    retry = page.get_by_role("button", name="Try again")
    scan = page.get_by_role("button", name="Find the best height")
    expect(result).to_contain_text("Loading")
    stop.press("Enter")
    assert page.evaluate("window.pending.aborted")
    expect(retry).to_be_focused()
    expect(page.locator("#cleed-try img")).to_be_visible()
    retry.press("Enter")
    page.wait_for_function("() => window.waiting.length > 0")
    page.evaluate("window.late()")
    expect(result).to_contain_text("Calculating")
    stop.press("Enter")
    assert page.evaluate("window.terminated > 0")
    page.evaluate("window.release()")
    retry.press("Enter")
    expect(result).to_contain_text("R factor 0.25", timeout=60000)
    expect(scan).to_be_focused()

    page.evaluate("window.waiting = []")
    move(page, "2.06")
    page.wait_for_function("() => window.waiting.length > 0")
    stop.press("Enter")
    expect(retry).to_be_focused()
    expect(page.get_by_role("button", name="Download")).to_be_disabled()
    page.evaluate("window.retired = window.waiting; window.waiting = null")
    move(page, "2.12")
    expect(result).to_contain_text("R factor 0.19", timeout=60000)
    page.evaluate("window.retired.forEach(answer => answer())")
    expect(result).to_contain_text("R factor 0.19")
    page.evaluate("window.remaining = 2")
    scan.press("Enter")
    rows = page.locator(".cleed-try-scans tbody tr")
    expect(rows).to_have_count(2, timeout=60000)
    page.wait_for_function("() => window.waiting?.length > 0")
    stop.press("Enter")
    expect(scan).to_be_focused()
    status = page.locator(".cleed-try-scans [role=status]")
    expect(status).to_have_text("Partial scan. 2 of 15 heights calculated.")
    page.evaluate("window.release(1)")
    archive = download(page)
    run = json.loads(contents(archive, "receipt.json"))["scan"]["runs"][0]
    assert run["state"] == "partial" and run["count"] == 2 and "best" not in run
    expect(rows).to_have_count(2)
    assert all("partial" in row for row in rows.all_text_contents())
    expect(page.locator("#cleed-try-height")).to_have_value("2.12")
    expect(status).not_to_contain_text("best")
    close(page)


def check_receipt_failure(browser, address):
    """Late or failed SHA-256 requests cannot save an obsolete ZIP."""
    page = open_page(browser, address)
    result = page.locator(".cleed-try-result")
    expect(result).to_contain_text("R factor 0.25", timeout=60000)
    page.evaluate("""() => {
      const digest = crypto.subtle.digest.bind(crypto.subtle);
      const hold = new Promise(resolve => { window.finish = resolve; });
      crypto.subtle.digest = async (...args) => { await hold; return digest(...args); };
      window.saves = 0;
      HTMLAnchorElement.prototype.click = () => { window.saves++; };
    }""")
    button = page.get_by_role("button", name="Download")
    button.click()
    expect(button).to_be_disabled()
    move(page, "2.12")
    page.evaluate("window.finish()")
    expect(result).to_contain_text("R factor 0.19", timeout=60000)
    page.evaluate("() => { crypto.subtle.digest = async () => { throw new Error('no checksums'); }; }")
    button.click()
    expect(page.locator("[data-is=error]")).to_contain_text("Open the online guide")
    assert page.evaluate("window.saves") == 0
    close(page)


def check_changes(browser, address):
    """An old result must never look like the result of new settings"""
    page = open_page(browser, address, CONTROL, color_scheme="light")
    result, button = page.locator(".cleed-try-result"), page.get_by_role("button", name="Download")
    expect(result).to_contain_text("R factor 0.25", timeout=60000)
    page.get_by_role("button", name="Find the best height").click()
    expect(result).to_contain_text("R factor 0.08", timeout=120000)
    lines = (".cleed-try-curves .theory", ".cleed-try-curves .measured", ".cleed-try-scans .here")
    fresh = [look(page, line) for line in lines]
    assert all(opacity == "1" for _, opacity in fresh), fresh

    # two changes, the second one before the answer to the first one
    page.evaluate(RECORD)
    page.evaluate("window.waiting = []")
    move(page, "2.06")
    expect(result).to_have_text("Calculating ...")
    expect(button).to_be_disabled()
    for line, before in zip(lines, fresh):
        assert look(page, line) == ["rgb(82, 97, 110)", "0.35"], f"{line} does not look old: {look(page, line)}, before {before}"
    move(page, "2.12")
    page.evaluate("window.release()")
    expect(result).to_contain_text("R factor 0.19", timeout=60000)
    expect(button).to_be_enabled()
    assert [look(page, line) for line in lines] == fresh, "the new curves look old"
    texts = page.evaluate("window.texts")
    assert not any("0.11" in text for text in texts), f"the answer for 2.06 was on the page: {texts}"
    assert " 6.1800 " in download(page).read("cleed-try-it/Ni111_Cu.inp").decode(), "other settings in the archive"

    # a web worker fails, first in the scan and then with the sliders
    page.evaluate("window.broken = true")
    for number in range(2):
        if number == 0:
            page.get_by_role("button", name="Find the best height").click()
        else:
            move(page, "2.04")
        expect(result).to_have_text("The calculation failed. web worker: out of memory. Choose Try again or reload the page.", timeout=60000)
        expect(button).to_be_disabled()
        assert page.locator(".cleed-try-curves svg > *, .cleed-try-scans .here").count() == 0, "old curves after a failure"
    page.evaluate("window.broken = false")
    page.get_by_role("button", name="Try again").click()
    expect(result).to_contain_text("R factor 0.19, energy shift -5.0 eV", timeout=60000)
    expect(page.get_by_role("button", name="Try again")).to_be_hidden()
    expect(button).to_be_enabled()

    # a web worker never answers
    page.clock.install()
    page.evaluate("window.waiting = []")
    move(page, "2.12")
    expect(result).to_have_text("Calculating ...")
    page.clock.fast_forward(61000)
    expect(result).to_have_text("The calculation failed. No answer after 60 seconds. Choose Try again or reload the page.")
    page.evaluate("window.waiting = null")
    page.get_by_role("button", name="Try again").click()
    expect(result).to_contain_text("R factor 0.19, energy shift 1.5 eV", timeout=60000)
    close(page)


def check_again(browser, address):
    """A second scan, errors of calculations which nobody waits for, and new workers without the server"""
    Server.cache = "no-store"
    page = open_page(browser, address, CONTROL)
    result, status = page.locator(".cleed-try-result"), page.locator(".cleed-try-scans [role=status]")
    scan, rows = page.get_by_role("button", name="Find the best height"), page.locator(".cleed-try-scans tbody tr")
    expect(result).to_contain_text("R factor 0.25", timeout=60000)
    Server.missing = NEEDED  # and not set_offline: with it WebKit refuses "blob:" too, which needs no network
    scan.click()
    expect(result).to_contain_text("R factor 0.08", timeout=120000)
    page.get_by_text("Numbers of this curve").click()
    expect(rows).to_have_count(15)
    move(page, "1", "Damping")
    expect(result).to_contain_text("R factor 0.27", timeout=60000)

    # the table has no old rows, and an error of the first scan does not stop the second one
    page.evaluate("window.waiting = []")
    scan.click()
    expect(rows).to_have_count(0)
    page.wait_for_function("() => window.waiting.length > 0")
    page.get_by_role("button", name="Stop").click()
    scan.click()
    page.evaluate("window.release(1)")
    page.wait_for_function("""() => document.querySelectorAll(".cleed-try-scans tbody tr").length > 2 &&
        document.querySelector(".cleed-try-scans [role=status]").textContent.startsWith("Calculating")""", timeout=60000)
    expect(status).to_contain_text("The best of 15 heights for fcc is", timeout=120000)
    expect(rows).to_have_count(15)
    height = page.locator("label[for=cleed-try-height] output").text_content().split()[0]
    row = page.locator(".cleed-try-scans tbody tr", has_text=height).text_content()
    expect(result).to_contain_text(f"R factor {float(row.removeprefix('fcc' + height)[:6]):.2f},")

    # an error for older settings does not stop the calculation for the new ones
    page.get_by_role("button", name="Back to the start").click()
    expect(result).to_contain_text("R factor 0.25", timeout=60000)
    page.evaluate("window.waiting = []")
    move(page, "2.06")
    page.wait_for_function("() => window.waiting.length > 0")
    move(page, "2.12")
    page.evaluate("window.release(1)")
    expect(result).to_contain_text("R factor 0.19", timeout=60000)

    # new workers, but their files cannot be loaded again
    page.evaluate("window.broken = true")
    move(page, "2.04")
    expect(result).to_contain_text("The calculation failed", timeout=60000)
    page.evaluate("window.broken = false")
    page.get_by_role("button", name="Try again").click()
    expect(result).to_contain_text("R factor 0.19, energy shift -5.0 eV", timeout=60000)
    Server.cache, Server.missing = "max-age=600", ()
    close(page)


def check_picture(browser, address, text, **options):
    """The fixed picture and the reason for it"""
    page = open_page(browser, address, **options)
    expect(page.locator("#cleed-try .cleed-try-note")).to_contain_text(text, timeout=60000)
    expect(page.locator("#cleed-try img")).to_be_visible()
    if not options:
        assert page.locator("#cleed-try img").evaluate("(image) => image.naturalWidth > 0"), "no picture"
    close(page)


def check(browser, address, programs, picture, assets):
    Server.sent.clear()
    page = open_page(browser, address, viewport={"width": 360, "height": 740})
    box, result = page.locator(".cleed-try"), page.locator(".cleed-try-result")
    expect(result).to_have_text(re.compile(r"R factor 0\.25, energy shift -6\.0 eV"), timeout=60000)
    print(f"  loaded for the calculation: {sum(sum(Server.sent[name]) for name in NEEDED) / 1000:.0f} kB")
    assert all(len(Server.sent[name]) == 1 for name in NEEDED if not name.endswith(".js")), Server.sent
    print("  " + " ".join(page.locator(".cleed-try-version").text_content().split()))
    links = page.locator(".cleed-try-version a").evaluate_all("(links) => links.map((link) => link.href)")
    commit = re.fullmatch(r"https://github.com/Liam-Deacon/CLEED/tree/([0-9a-f]{12})", links[0])
    assert commit and links[1] == f"https://github.com/Liam-Deacon/CLEED/blob/{commit[1]}/COPYING", links
    archive = download(page)
    check_values(page, archive)
    assert page.locator("a", has_text="name neither the experimenter").get_attribute("href") == CATALOGUE
    example = ROOT / "examples" / "models" / "nicu"
    for name in ("Ni111_Cu.inp", "Ni111_Cu.bul", "nicu_10.fsm"):  # the start is the example without a change
        words = [text.split() for text in ((example / name).read_text(), archive.read("cleed-try-it/" + name).decode())]
        assert words[0] == words[1], name
    if programs:
        print("  start: " + native(programs, archive, assets))

    page.context.set_offline(True)  # all files are loaded
    curve = ".cleed-try-curves .grid + .measured + .theory"  # of the first beam
    before = page.locator(curve).first.get_attribute("d")
    page.get_by_label("Height of copper above").focus()
    for _ in range(3):
        page.keyboard.press("ArrowRight")
    expect(page.locator("label[for=cleed-try-height] output")).to_have_text("2.06 Å")
    expect(result).to_have_text(re.compile(r"R factor 0\.11"), timeout=60000)
    assert page.locator(curve).first.get_attribute("d") != before, "the curves have not changed"
    for name, key in (("Place of", "ArrowDown"), ("First to second", "ArrowRight"), ("Inner", "ArrowLeft"),
                      ("Damping", "ArrowRight"), ("Vibration", "ArrowRight")):
        before = page.locator(curve).first.get_attribute("d")
        if name == "Place of":  # the keys of a menu depend on the system
            page.get_by_label(name).select_option("hcp")
        else:
            page.get_by_label(name).focus()
            page.keyboard.press(key)
        page.wait_for_function("([curve, before]) => document.querySelector(curve).getAttribute('d') !== before", arg=[curve, before])
        expect(page.locator(".cleed-try-old")).to_have_count(0, timeout=60000)
    archive = download(page)
    text = archive.read("cleed-try-it/Ni111_Cu.inp").decode() + archive.read("cleed-try-it/Ni111_Cu.bul").decode()
    text = re.sub(" +", " ", text)
    for line in ("po: Cu_BVH 1.2450 0.7188 6.1300 dr3 0.034 0.034 0.034", "po: Ni_BVH 1.2450 -0.7188 4.0700 dr3 0.025",
                 "po: Ni_BVH 1.2450 0.7188 2.0300 dr3 0.025", "vr: -7.00", "vi: 4.50"):
        assert line in text, line + " is missing in:\n" + text
    if programs:
        print("  all sliders moved: " + native(programs, archive, assets))

    page.get_by_role("button", name="Back to the start").click()
    expect(result).to_have_text(re.compile(r"R factor 0\.25, energy shift -6\.0 eV"), timeout=60000)
    status = page.locator(".cleed-try-scans [role=status]")
    page.get_by_role("button", name="Find the best height").click()
    expect(status).to_have_text("The best of 15 heights for fcc is 2.08 Å, with an R factor of 0.08. Very good agreement.", timeout=120000)
    rows = page.locator(".cleed-try-scans tbody tr").evaluate_all("(rows) => rows.map((row) => Array.from(row.cells, (cell) => cell.textContent).join(' '))")
    assert "\n".join(rows) == SCAN, "\n".join(rows)
    expect(page.locator("label[for=cleed-try-height] output")).to_have_text("2.08 Å")
    expect(result).to_have_text(re.compile(r"R factor 0\.08, energy shift -1\.5 eV"), timeout=60000)
    archive = download(page)
    scan = json.loads(contents(archive, "receipt.json"))["scan"]
    assert scan["runs"][0]["state"] == "complete" and scan["runs"][0]["count"] == 15
    csv_rows = list(csv.DictReader(io.StringIO(contents(archive, "scan.csv"))))
    assert [float(row["height_angstrom"]) for row in csv_rows] == scan["heights"]
    printed = page.evaluate("""rows => rows.map(row => [row.site, Number(row.height_angstrom).toFixed(2),
      Number(row.r_factor).toFixed(4), Number(row.shift_eV).toFixed(1)].join(" "))""", csv_rows)
    assert printed == SCAN.splitlines(), printed
    if programs:
        print("  best height: " + native(programs, archive, assets))
    page.locator(".cleed-try-scans summary").press("Enter")
    page.emulate_media(color_scheme="dark")
    expect(page.locator(".cleed-try-scans tbody")).to_be_visible()
    assert box.evaluate("(box) => box.scrollWidth <= box.clientWidth && box.getBoundingClientRect().right <= innerWidth"), "too wide"
    page.emulate_media(color_scheme="light")
    if picture:
        page.set_viewport_size({"width": 450, "height": 740})
        page.wait_for_function("() => document.querySelector('.cleed-try-curves svg').width.baseVal.value > 350")
        PICTURE.write_text(page.evaluate(DRAW) + "\n", encoding="utf-8")
        print(f"  {PICTURE.name}: {PICTURE.stat().st_size} bytes")
    close(page)


NEEDED = ["input.json", "pool.js", "try_it.js", "try_it.css", "worker.js", "calculate.js", "cleed_nsym.js", "cleed_nsym.wasm", "crfac.js", "crfac.wasm"]
PICTURE = Path(__file__).resolve().parents[1] / "_static" / "figures" / "try_it.svg"
DRAW = """() => {
  const drawings = Array.from(document.querySelectorAll(".cleed-try-curves svg, .cleed-try-scans svg"), (svg) => svg.cloneNode(true));
  const rules = Array.from(Array.from(document.styleSheets).find((sheet) => (sheet.href || "").endsWith("/try_it.css")).cssRules);
  const colours = Array.from(rules[0].style).filter((name) => name.startsWith("--")).map((name) => name + ":" + rules[0].style.getPropertyValue(name));
  const style = [".cleed-try {" + colours.join(";") + "}"].concat(rules.map((rule) => rule.cssText).filter((text) => text.startsWith(".cleed-try svg")));
  const picture = document.createElementNS("http://www.w3.org/2000/svg", "svg"), width = Math.max(...drawings.map((svg) => svg.width.baseVal.value));
  let height = 0;
  picture.innerHTML = "<title>Copper on nickel: curves for the best of 15 heights, and the R factor of each height</title><style>" + style.join("\\n") + "</style><rect width='100%' height='100%' fill='#fff'/>";
  drawings.forEach((svg) => { svg.setAttribute("y", height); height += svg.height.baseVal.value + 12; picture.append(svg); });
  picture.setAttribute("class", "cleed-try");
  picture.setAttribute("viewBox", "0 0 " + width + " " + height);
  return new XMLSerializer().serializeToString(picture).replaceAll("><", ">\\n<");
}"""


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--browser", action="append", choices=["chrome", "chromium", "firefox", "webkit"])
    parser.add_argument("--native", help="directory with the native programs")
    parser.add_argument("--without-programs", action="store_true")
    parser.add_argument("--picture", action="store_true")
    parser.add_argument("html", type=Path)
    options = parser.parse_args()
    if options.native and options.without_programs:
        parser.error("--native requires a page with both programs")
    http.server.ThreadingHTTPServer.handle_error = lambda *_: None  # a browser which closes a connection early
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Server, directory=str(options.html)))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    with sync_playwright() as playwright:
        for name in options.browser or ["chrome"]:
            print(name, flush=True)
            if name == "chrome":
                browser = playwright.chromium.launch(channel="chrome")
            else:
                browser = getattr(playwright, name).launch()
            address = f"http://127.0.0.1:{server.server_port}/try_it.html"
            if not options.without_programs:
                check(browser, address, options.native, options.picture, options.html / "_static" / "try_it")
                strict = Server.policy
                Server.policy = strict + "; worker-src 'self' blob:"
                check_stop(browser, address)
                check_receipt_failure(browser, address)
                check_changes(browser, address)
                check_again(browser, address)
                Server.policy = strict
                check_picture(browser, address, "No answer after 60 seconds.", script="""() => {
                  const timer = window.setTimeout;
                  window.setTimeout = (fn, ms, ...args) => timer(fn, ms === 60000 ? 5 : ms, ...args);
                  window.fetch = () => new Promise(() => {});
                }""")
                check_picture(browser, address, "do not run in this browser", script="() => { WebAssembly.compile = async () => { throw new Error('no'); }; }")
            check_picture(browser, address, "needs JavaScript", java_script_enabled=False)
            if not options.without_programs:
                Server.missing = ("cleed_nsym.wasm",)
            check_picture(browser, address, "made without the programs")
            Server.missing = ()
            browser.close()
    server.shutdown()
    print("the page has a fixed picture" if options.without_programs else "the page calculates")


if __name__ == "__main__":
    from playwright.sync_api import expect, sync_playwright

    main()
