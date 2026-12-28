/* Page try_it.rst: calculate I(V) curves of Cu/Ni(111) in the browser of the visitor. No libraries.
   The programs cleed_nsym and crfac calculate everything, in web workers. This file writes their input
   files, starts them (pool.js of examples/webassembly) and draws the results. */
(function () {
  "use strict";
  /* eslint-disable security/detect-object-injection -- all names and numbers are from this file or the programs */
  const FOLDER = new URL(".", document.currentScript.src).href;
  const WORKERS = Math.min(navigator.hardwareConcurrency || 2, 3);                 // with 3, the page needs up to 550 MB
  const SOURCE = "https://github.com/Liam-Deacon/CLEED";
  const HEIGHTS = Array.from({ length: 15 }, (_, i) => (180 + 4 * i) / 100);        // of the scan, in angstrom
  const LOWEST = 2.03;                             // height of the second nickel layer in Ni111_Cu.inp
  const SITES = {                                  // position (x, y) in the cell; along: y of the side view
    fcc: { place: ["0.0000", "-0.0000"], along: 0, text: "fcc: above the third nickel layer" },
    hcp: { place: ["1.2450", "0.7188"], along: 0.7188, text: "hcp: above the second nickel layer" },
    top: { place: ["1.2450", "-0.7188"], along: -0.7188, text: "top: above the first nickel layer" },
  };
  const SLIDERS = [                                // the start values are those of the example files
    { name: "height", text: "Height of copper above nickel", unit: "Å", min: 1.7, max: 2.5, step: 0.01, start: 2.03, digits: 2 },
    { name: "spacing", text: "First to second nickel layer", unit: "Å", min: 1.9, max: 2.16, step: 0.01, start: 2.03, digits: 2 },
    { name: "potential", text: "Inner potential", unit: "eV", min: 0, max: 20, step: 1, start: 8, digits: 0 },
    { name: "damping", text: "Damping", unit: "eV", min: 1, max: 8, step: 0.5, start: 4, digits: 1 },
    { name: "vibration", text: "Vibration of copper", unit: "Å", min: 0, max: 0.12, step: 0.002, start: 0.032, digits: 3 },
  ];
  const BEAMS = [["(1,0)", "iv.02"], ["(0,1)", "iv.03"], ["(0,2)", "iv.04"], ["(2,0)", "iv.05"]];   // lines of the control file

  /* ---------------------------------------------------------------- input and results of the programs */

  /* Change words of the first line which starts so. words: number of the word -> new text */
  function change(text, start, words) {
    let done = false;
    return text.split("\n").map(function (line) {
      if (done || !line.startsWith(start)) { return line; }
      done = true;
      const parts = line.split(/(\s+)/);
      Object.entries(words).forEach(([i, word]) => { parts[2 * i] = word; });
      return parts.join("");
    }).join("\n");
  }

  /* The files of examples/models/nicu with the numbers of the sliders */
  function structure(input, values) {
    const nickel = LOWEST + values.spacing, u = values.vibration.toFixed(3), [x, y] = SITES[values.site].place;
    const files = { ...input };
    files["Ni111_Cu.inp"] = change(change(input["Ni111_Cu.inp"],
      "po: Cu_BVH", { 2: x, 3: y, 4: (nickel + values.height).toFixed(4), 6: u, 7: u, 8: u }),
      "po: Ni_BVH", { 4: nickel.toFixed(4) });
    files["Ni111_Cu.bul"] = change(change(input["Ni111_Cu.bul"],
      "vr:", { 1: (-values.potential).toFixed(2) }), "vi:", { 1: values.damping.toFixed(2) });
    return files;
  }

  const leedFiles = (files) => ({
    "surface.inp": files["Ni111_Cu.inp"], "surface.bul": files["Ni111_Cu.bul"],
    "Cu_BVH.phs": files["Cu_BVH.phs"], "Ni_BVH.phs": files["Ni_BVH.phs"],
  });

  const numbers = (text) => text.split("\n").filter((line) => line && line[0] !== "#").map((line) => line.trim().split(/\s+/).map(Number));

  function words(r) {
    if (r < 0.1) { return "Very good agreement."; }
    if (r < 0.2) { return "Good agreement."; }
    if (r < 0.5) { return "Some maxima agree, others do not."; }
    return "The curves do not agree.";
  }

  /* ---------------------------------------------------------------- archive for the download */

  /* A ZIP file without compression. files: name -> text */
  function zip(files) {
    const encoder = new TextEncoder(), parts = [], list = [];
    let offset = 0;
    const record = function (fields) {             // [bytes, value] in little endian
      const bytes = [];
      fields.forEach(([size, value]) => { for (let i = 0; i < size; i++) { bytes.push((value >>> (8 * i)) & 255); } });
      return new Uint8Array(bytes);
    };
    Object.entries(files).forEach(function ([name, text]) {
      const title = encoder.encode("cleed-try-it/" + name), data = encoder.encode(text);
      let crc = -1;
      for (const byte of data) {
        crc ^= byte;
        for (let k = 0; k < 8; k++) { crc = (crc >>> 1) ^ (crc & 1 ? 0xEDB88320 : 0); }
      }
      const date = (2026 - 1980) << 9 | 1 << 5 | 1;                                 // 1st January 2026
      const common = [[2, 20], [2, 0x800], [2, 0], [2, 0], [2, date], [4, ~crc], [4, data.length], [4, data.length], [2, title.length], [2, 0]];
      const head = record([[4, 0x04034b50], ...common]);
      parts.push(head, title, data);
      list.push(record([[4, 0x02014b50], [2, 20], ...common, [2, 0], [2, 0], [2, 0], [4, 0], [4, offset]]), title);
      offset += head.length + title.length + data.length;
    });
    const size = list.reduce((sum, part) => sum + part.length, 0), count = list.length / 2;
    const end = record([[4, 0x06054b50], [2, 0], [2, 0], [2, count], [2, count], [4, size], [4, offset], [2, 0]]);
    return new Blob([...parts, ...list, end], { type: "application/zip" });
  }

  /* Version and commit of a result file. cleed_nsym and crfac are compiled together, from the same commit. */
  function origin(result) {
    const [, name, version] = /^#vn (\S+) \(([^ )]+)/m.exec(result);
    const [, commit, more] = /^#rv ([0-9a-f]{12})(\S*)/m.exec(result) || [null, "", ""];          // unknown without git
    return { program: name + " " + version, commit: commit && commit + more, tree: "/tree/" + (commit || "master"), licence: "/blob/" + (commit || "master") + "/COPYING" };
  }

  function readme({ values, line, result }) {
    const { program, tree } = origin(result);
    return ["Copper on nickel (111): the files of one calculation of the page \"Try it here\" of CLEED.", "",
      "Copper: " + SITES[values.site].text,
      ...SLIDERS.map((item) => item.text + ": " + values[item.name].toFixed(item.digits) + " " + item.unit.replace("Å", "angstrom")), "",
      "Repeat it with the installed programs. In a terminal (Windows: Git Bash), in this folder:", "",
      "  export CLEED_PHASE=\"$PWD\"",
      "  cleed_nsym -i Ni111_Cu.inp -b Ni111_Cu.bul -o mine.res",
      "  crfac -c Ni111_Cu.ctr -t mine.res", "",
      "The last command must print the same as the page:", "", "  " + line, "",
      "browser.res has the intensities which your browser has calculated, with " + program + ".",
      "Source code of the programs: " + SOURCE + tree,
      "The files belong to CLEED. Licence: GNU General Public License, version 3 or later.", ""].join("\n");
  }

  /* ---------------------------------------------------------------- drawings */

  function add(parent, name, attributes, text) {
    const element = document.createElementNS("http://www.w3.org/2000/svg", name);
    Object.entries(attributes).forEach(([key, value]) => element.setAttribute(key, value));
    if (text !== undefined) { element.textContent = text; }
    parent.appendChild(element);
    return element;
  }

  /* Empty the picture. It is as wide as its place on the page, so that the letters always have the same size. */
  function sheet(svg, height) {
    const width = Math.max(200, Math.floor(svg.parentElement.clientWidth));
    svg.replaceChildren();
    Object.entries({ width: width, height: height, viewBox: "0 0 " + width + " " + height }).forEach(([key, value]) => svg.setAttribute(key, value));
    return width;
  }

  /* Side view along the rows of atoms. The distances have the right scale. */
  function drawModel(svg, values) {
    const height = 212, width = sheet(svg, height), scale = 22, row = 2.1564, middle = Math.round(width / 2 / scale / row) * row;
    const top = LOWEST + values.spacing + values.height;
    const y = (z) => height - 22 - scale * z;
    const layer = function (z, along, kind) {
      for (let i = -9; i < 10; i++) {
        const x = scale * (middle + along + i * row);
        if (x > -scale && x < width + scale) { add(svg, "circle", { cx: x.toFixed(1), cy: y(z).toFixed(1), r: 1.05 * scale, class: kind }); }
      }
    };
    layer(0, 0, "nickel");
    layer(LOWEST, SITES.hcp.along, "nickel");
    layer(LOWEST + values.spacing, SITES.top.along, "nickel");
    layer(top, SITES[values.site].along, "copper");
    [[top, values.height], [LOWEST + values.spacing, values.spacing]].forEach(function ([z, distance], i) {
      const x = width - 74 + 8 * i;
      add(svg, "line", { x1: x, x2: x, y1: y(z), y2: y(z - distance), class: "size halo" });
      add(svg, "line", { x1: x, x2: x, y1: y(z), y2: y(z - distance), class: "size" });
      [z, z - distance].forEach((end) => add(svg, "line", { x1: x - 4, x2: x + 4, y1: y(end), y2: y(end), class: "size" }));
      add(svg, "text", { x: x + 7, y: y(z - distance / 2) + 5, class: "halo" }, distance.toFixed(2) + " Å");
    });
    add(svg, "text", { x: 6, y: y(top) - 1.05 * scale - 6 }, "copper");
    add(svg, "text", { x: 6, y: height - 6, class: "halo" }, "nickel");
  }

  function drawCurves(svg, shown) {
    const step = 60, height = 4 * step + 74, width = sheet(svg, height), left = 6, right = width - 10;
    const x = (energy) => left + (right - left) * (energy - 65) / 440;
    add(svg, "path", { d: "M8 12h0m9 0h0m9 0h0", class: "measured" });
    add(svg, "text", { x: 34, y: 17 }, "measured");
    add(svg, "path", { d: "M112 12h26", class: "theory" });
    add(svg, "text", { x: 144, y: 17 }, "calculated");
    BEAMS.forEach(function ([name, file], i) {
      const base = 24 + step * (i + 1);
      const scaled = function (points) {           // the highest point has the full height
        const most = Math.max(...points.map((point) => point[1]));
        return points.map(([energy, value]) => x(energy).toFixed(1) + " " + (base - 46 * value / most).toFixed(1));
      };
      add(svg, "line", { x1: left, x2: right, y1: base, y2: base, class: "grid" });
      const measured = scaled(numbers(shown.curves[file + "e"])).filter((_, k) => k % 10 === 0);          // each 5 eV
      add(svg, "path", { d: measured.map((point) => "M" + point + "h0").join(""), class: "measured" });
      add(svg, "path", { d: "M" + scaled(numbers(shown.curves[file + "t"])).join("L"), class: "theory" });
      add(svg, "text", { x: left, y: base - 32, class: "halo" }, name);
    });
    const bottom = 4 * step + 42;
    [100, 200, 300, 400].forEach((energy) => add(svg, "text", { x: x(energy), y: bottom, "text-anchor": "middle", class: "grey" }, energy));
    add(svg, "text", { x: (left + right) / 2, y: bottom + 20, "text-anchor": "middle", class: "grey" }, "energy (eV)");
  }

  function mark(svg, kind, x, y) {
    if (kind === "fcc") { return add(svg, "circle", { cx: x, cy: y, r: 4.5, class: "mark fcc" }); }
    const shape = kind === "hcp" ? "M-4.5-4.5h9v9h-9z" : "M0-5.5l5.5 10h-11z";
    return add(svg, "path", { d: shape, transform: "translate(" + x.toFixed(1) + " " + y.toFixed(1) + ")", class: "mark " + kind });
  }

  function drawScans(svg, scans, shown) {
    const height = 244, width = sheet(svg, height), first = HEIGHTS[0], last = HEIGHTS[HEIGHTS.length - 1];
    const x = (z) => 34 + (width - 50) * (z - first) / (last - first), y = (r) => 196 - 146 * r;
    let place = 34;
    Object.keys(scans).forEach(function (site) {
      add(svg, "line", { x1: place, x2: place + 28, y1: 12, y2: 12, class: "scan " + site });
      mark(svg, site, place + 14, 12);
      add(svg, "text", { x: place + 34, y: 17 }, site);
      place += 80;
    });
    add(svg, "text", { x: 6, y: 40, class: "grey" }, "R factor");
    [0, 0.5, 1].forEach(function (r) {
      add(svg, "line", { x1: x(first), x2: x(last), y1: y(r), y2: y(r), class: "grid" });
      add(svg, "text", { x: 26, y: y(r) + 5, "text-anchor": "end", class: "grey" }, r);
    });
    [1.8, 1.9, 2.0, 2.1, 2.2, 2.3].forEach((z) => add(svg, "text", { x: x(z), y: 216, "text-anchor": "middle", class: "grey" }, z.toFixed(1)));
    add(svg, "text", { x: (x(first) + x(last)) / 2, y: 236, "text-anchor": "middle", class: "grey" }, "height of copper above nickel (Å)");
    Object.entries(scans).forEach(function ([site, answers]) {
      const points = HEIGHTS.filter((z) => answers.has(z)).map((z) => [x(z), y(answers.get(z).r)]);
      if (points.length > 1) { add(svg, "path", { d: "M" + points.map((point) => point.map((value) => value.toFixed(1)).join(" ")).join("L"), class: "scan " + site }); }
      points.forEach(([px, py]) => mark(svg, site, px, py));
    });
    if (shown && shown.values.height >= first && shown.values.height <= last) {
      add(svg, "circle", { cx: x(shown.values.height), cy: y(shown.r), r: 9, class: "here" });
    }
  }

  /* ---------------------------------------------------------------- the page */

  const PAGE = `
    <div class="cleed-try-row">
      <div class="cleed-try-model"><svg role="img" aria-label="Side view of the surface with the distances of the sliders"></svg></div>
      <div class="cleed-try-curves"><svg role="img" aria-label="Intensity against energy for four beams, measured (points) and calculated (lines)"></svg></div>
    </div>
    <p class="cleed-try-result" role="status"></p>
    <button type="button" data-do="retry" hidden>Try again</button>
    <div class="cleed-try-inputs">
      <div><label for="cleed-try-site">Place of the copper atoms</label><select id="cleed-try-site">${
        Object.entries(SITES).map(([name, site]) => `<option value="${name}">${site.text}</option>`).join("")}</select></div>${
        SLIDERS.map((item) => `<div><label for="cleed-try-${item.name}">${item.text} <output for="cleed-try-${item.name}"></output></label>
        <input id="cleed-try-${item.name}" type="range" min="${item.min}" max="${item.max}" step="${item.step}"></div>`).join("")}
    </div>
    <button type="button" class="main" data-do="scan">Find the best height</button>
    <button type="button" data-do="reset">Back to the start</button>
    <button type="button" data-do="download">Download the input files</button>
    <div class="cleed-try-scans" hidden>
      <p role="status"></p>
      <div><svg role="img" aria-label="R factor against the height of copper. The numbers are in the table below."></svg></div>
      <details><summary>Numbers of this curve</summary><table><thead><tr><th scope="col">place</th><th scope="col">height (Å)</th>
      <th scope="col">R factor</th><th scope="col">shift (eV)</th></tr></thead><tbody></tbody></table></details>
    </div>
    <p class="cleed-try-version">The last calculation took <span data-is="time"></span> s in your browser. Programs: <span data-is="program"></span> and crfac.
      Source code of both: <a data-is="source"></a>. Licence: <a data-is="licence">GNU GPL, version 3 or later</a>.</p>`;

  /* open: makes the web workers */
  function start(root, input, open) {
    const page = document.createElement("div");
    page.innerHTML = PAGE;
    const find = (name) => page.querySelector(name), inputs = {}, buttons = {};
    page.querySelectorAll("select, input").forEach((element) => { inputs[element.id.replace("cleed-try-", "")] = element; });
    page.querySelectorAll("button").forEach((element) => { buttons[element.dataset.do] = element; });
    const model = find(".cleed-try-model svg"), curves = find(".cleed-try-curves svg"), box = find(".cleed-try-scans");
    let pool = null, running = false;
    let latest = 0;                                // number of the last change of the settings
    let shown = null;                              // the calculation on the page, also for the download
    let scans = {}, current = null;                // place -> height -> calculation. current: the scan which is running

    const settings = function () {
      const values = { site: inputs.site.value };
      SLIDERS.forEach((item) => { values[item.name] = inputs[item.name].valueAsNumber; });
      return values;
    };
    const set = function (values) {
      Object.entries(values).forEach(([name, value]) => { inputs[name].value = value; });
      label();
    };
    const label = function () {
      SLIDERS.forEach(function (item) {
        const element = inputs[item.name], text = element.valueAsNumber.toFixed(item.digits) + " " + item.unit;
        element.previousElementSibling.querySelector("output").textContent = text;
        element.setAttribute("aria-valuetext", text.replace("Å", "angstrom").replace("eV", "electron volts"));
      });
    };
    const draw = function () {
      drawModel(model, settings());
      if (shown) { drawCurves(curves, shown); } else { curves.replaceChildren(); }
      box.hidden = Object.keys(scans).length === 0;
      if (!box.hidden) { drawScans(box.querySelector("svg"), scans, shown); table(); }
    };
    const table = function () {
      const body = box.querySelector("tbody");
      body.replaceChildren();
      Object.entries(scans).forEach(([site, items]) => HEIGHTS.filter((z) => items.has(z)).forEach(function (z) {
        const line = body.insertRow(), item = items.get(z);
        [site, z.toFixed(2), item.r.toFixed(4), item.shift.toFixed(1)].forEach((text) => { line.insertCell().textContent = text; });
      }));
    };

    /* The settings have changed: what the page shows is old until show() */
    const old = function () {
      latest += 1;
      label();
      page.classList.add("cleed-try-old");
      buttons.download.disabled = true;
      buttons.retry.hidden = true;
      find(".cleed-try-result").textContent = "Calculating ...";
      draw();
    };
    const show = function (item) {
      shown = item;
      page.classList.remove("cleed-try-old");
      buttons.download.disabled = false;
      buttons.retry.hidden = true;
      find(".cleed-try-result").textContent = "R factor " + item.r.toFixed(2) + ", energy shift " + item.shift.toFixed(1) + " eV. " + words(item.r);
      const { program, commit, tree, licence } = origin(item.result);
      find("[data-is=time]").textContent = item.seconds.toFixed(1);
      find("[data-is=program]").textContent = program;
      find("[data-is=source]").textContent = commit ? "commit " + commit : "CLEED";
      find("[data-is=source]").href = SOURCE + tree;
      find("[data-is=licence]").href = SOURCE + licence;
      if (!page.isConnected) { root.replaceChildren(page); root.classList.add("cleed-try"); }                    // instead of the fixed picture
      draw();
    };
    const fail = function (error) {
      pool.close();
      pool = null;                                 // new workers for the next calculation
      shown = null;
      end("");
      old();
      find(".cleed-try-result").textContent = "The calculation failed, so there is no result. " + error.message;
      buttons.retry.hidden = false;
    };

    /* Calculate a structure. together: with all workers */
    const calculate = async function (values, together) {
      const files = structure(input, values), begin = performance.now();
      let timer = 0;
      const late = new Promise((_, reject) => { timer = setTimeout(reject, 60000, new Error("No answer after 60 seconds.")); });
      const work = async function () {
        const result = await (together ? pool.calculateTogether : pool.calculate)(leedFiles(files));
        const output = await pool.calculate({ ...files, "curves.ctr": files["Ni111_Cu.ctr"], "result.res": result });
        const [r, , shift] = output.rfactor.split(/\s+/).map(Number);
        return { values: values, files: files, result: result, curves: output, line: output.rfactor.trim(),
                 r: r, shift: shift, seconds: (performance.now() - begin) / 1000 };
      };
      return Promise.race([work(), late]).finally(() => clearTimeout(timer));
    };

    /* Calculate the structure of the sliders. If they move meanwhile, the answer is not shown, and it starts again. */
    const refresh = async function () {
      old();
      if (running) { return; }
      running = true;
      pool ||= open();
      const mine = pool;
      try {
        for (let number = 0; number !== latest;) {
          number = latest;
          const item = await calculate(settings(), true).catch(function (error) {
            if (number === latest || pool !== mine) { throw error; }                // else: an error of older settings
          });
          if (number === latest) { show(item); }
        }
      } catch (error) {
        if (!page.isConnected) { mine.close(); throw error; }
        if (pool === mine) { fail(error); }
      } finally {
        running = false;
      }
    };

    const end = function (text) {                  // of the scan. The points stay.
      if (!current) { return; }
      current = null;
      buttons.scan.textContent = "Find the best height";
      box.querySelector("p").textContent = text;
    };
    const scan = async function () {
      const values = settings(), items = new Map(), next = HEIGHTS.values();
      pool ||= open();
      current = items;
      buttons.scan.textContent = "Stop";
      scans = { ...scans, [values.site]: items };
      box.querySelector("p").textContent = "Calculating " + HEIGHTS.length + " heights ...";
      draw();
      try {
        await Promise.all(Array.from({ length: WORKERS }, async function () {       // each worker takes the next height
          for (const height of next) {
            const item = await calculate({ ...values, height: height }, false);
            if (current !== items) { return; }
            items.set(height, item);
            draw();
          }
        }));
        if (current !== items) { return; }
        const best = HEIGHTS.reduce((a, b) => (items.get(b).r < items.get(a).r ? b : a)), { r } = items.get(best);
        end("The best of " + HEIGHTS.length + " heights for " + values.site + " is " + best.toFixed(2) + " Å, with an R factor of " +
          r.toFixed(2) + ". " + words(r));
        set({ height: best });
        latest += 1;
        show(items.get(best));
      } catch (error) {
        if (current === items) { fail(error); }    // else: an error of a scan which was stopped
      }
    };

    const download = function () {
      const link = document.createElement("a");
      link.href = URL.createObjectURL(zip({ "README.txt": readme(shown), ...shown.files, "browser.res": shown.result }));
      link.download = "cleed-try-it.zip";
      link.click();
      setTimeout(() => URL.revokeObjectURL(link.href), 60000);
    };
    const reset = function () {
      end("");
      scans = {};
      set({ site: "fcc", ...Object.fromEntries(SLIDERS.map((item) => [item.name, item.start])) });
      return refresh();
    };

    page.querySelectorAll("select, input").forEach((element) => element.addEventListener("input", function () {
      end("Stopped, because you have changed the structure.");
      // the points of a scan belong to the values of the other sliders
      if (element !== inputs.height && element !== inputs.site) { scans = {}; }
      refresh();
    }));
    buttons.scan.addEventListener("click", function () { if (current) { end("Stopped."); } else { scan(); } });
    buttons.reset.addEventListener("click", reset);
    buttons.download.addEventListener("click", download);
    buttons.retry.addEventListener("click", refresh);
    let width = 0;
    new ResizeObserver(function () {
      if (page.clientWidth !== width) { width = page.clientWidth; draw(); }
    }).observe(page);
    return reset();
  }

  /* Load the data and the programs once, for all workers. Afterwards the page needs no network: new workers after a
     failure get the same scripts from memory (if the server has a policy, it must allow "blob:" for this). */
  async function load() {
    const get = async function (name) {
      const response = await fetch(FOLDER + name);
      if (!response.ok) { throw new Error("missing"); }
      return response;
    };
    const compile = (name) => get(name).then((response) => response.arrayBuffer()).then((bytes) => WebAssembly.compile(bytes));
    const names = ["worker.js", "calculate.js", "cleed_nsym.js", "crfac.js"];
    const [input, leed, crfac, ...scripts] = await Promise.all([
      get("input.json").then((response) => response.json()), compile("cleed_nsym.wasm"), compile("crfac.wasm"),
      ...names.map((name) => get(name).then((response) => response.text()))]);
    const programs = { leed: leed, crfac: crfac };
    const texts = Object.fromEntries(names.map((name, i) => [name, scripts[i]]));
    // worker.js with the texts of the other scripts in the place of importScripts("a.js", "b.js");
    const all = scripts[0].replace(/^importScripts\((.*)\);/gm, (_, list) => JSON.parse("[" + list + "]").map((name) => texts[name]).join("\n"));
    const copy = URL.createObjectURL(new Blob([all], { type: "text/javascript" }));
    let file = FOLDER + names[0];
    return [input, function () {
      const pool = window.makePool(file, WORKERS);
      file = copy;                                 // for the next workers
      return {
        calculate: (files) => pool.calculate({ ...files, programs: programs }),
        calculateTogether: (files) => pool.calculateTogether({ ...files, programs: programs }),
        close: pool.close,
      };
    }];
  }

  document.addEventListener("DOMContentLoaded", async function () {
    const root = document.getElementById("cleed-try"), note = document.createElement("p");
    if (!root) { return; }
    note.className = "cleed-try-note";
    note.setAttribute("role", "status");
    note.textContent = "Loading the programs ...";
    root.prepend(note);
    try {
      await start(root, ...await load());
    } catch (error) {
      note.textContent = error.message === "missing" || location.protocol === "file:" ?
        "This copy of the documentation cannot calculate, because it was made without the programs or is not on a web server. You see a fixed picture." :
        "The programs do not run in this browser, so you see a fixed picture. Load the page again to try once more. (" + error.message + ")";
    }
  });
}());
