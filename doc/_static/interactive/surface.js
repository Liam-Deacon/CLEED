/* Interactive figure of start_here.rst: move the copper atom and see the I(V) curves.
   Data: nicu_data.js. No libraries. */
(function () {
  "use strict";
  /* eslint-disable security/detect-object-injection -- all indices are numbers which this file counts */
  var INK = "#191919", GREY = "#666666", GRID = "#e7e7e7", THEORY = "#257de0";
  var COPPER = "#f47230", NICKEL = "#c9c9c9";
  var NS = "http://www.w3.org/2000/svg";

  function add(parent, name, attributes, text) {
    var element = document.createElementNS(NS, name);
    Object.entries(attributes).forEach(function (item) { element.setAttribute(item[0], item[1]); });
    if (text !== undefined) { element.textContent = text; }
    parent.appendChild(element);
    return element;
  }

  function label(parent, x, y, text, more) {
    return add(parent, "text", Object.assign({ x: x, y: y, fill: GREY, "font-size": 12 }, more), text);
  }

  function path(values, x, y) {
    var result = "", pen = "M";
    values.forEach(function (value, i) {
      if (value === null) { pen = "M"; return; }
      result += pen + x(i).toFixed(1) + " " + y(value).toFixed(1);
      pen = "L";
    });
    return result;
  }

  function start(root, data) {
    var structures = data.structures, seen = {};
    root.innerHTML =
      '<div class="cleed-row">' +
      '<svg class="cleed-model" viewBox="0 0 230 330" role="img" aria-label="Side view of the surface"></svg>' +
      '<svg class="cleed-curves" viewBox="0 0 520 330" role="img" aria-label="Measured and calculated I(V) curves"></svg>' +
      "</div>" +
      '<label for="cleed-height">Height of the copper atoms: <span class="cleed-z"></span></label>' +
      '<input id="cleed-height" type="range" min="0" step="1">' +
      '<p class="cleed-result"></p>' +
      '<svg class="cleed-minimum" viewBox="0 0 760 190" role="img" aria-label="R factor against the height"></svg>' +
      '<button type="button">Show all heights</button> <span class="cleed-all" role="status"></span>' +
      '<details><summary>Table of all heights</summary><table><thead><tr><th scope="col">height (Å)</th>' +
      '<th scope="col">R factor</th><th scope="col">energy shift (eV)</th></tr></thead><tbody></tbody></table></details>';
    var slider = root.querySelector("input");
    slider.max = structures.length - 1;

    /* structure: 1 angstrom = 26 pixels; the vertical movement is drawn three times larger */
    var model = root.querySelector(".cleed-model"), copper, arrow, height, side = 65;
    function row(y, shift, colour) {
      var group = add(model, "g", {}), i;
      for (i = 0; i < 4; i += 1) {
        add(group, "circle", { cx: 30 + shift + side * i, cy: y, r: 25, fill: colour, stroke: "#ffffff", "stroke-width": 2 });
      }
      return group;
    }
    row(290, 0, NICKEL); row(237, -22, NICKEL); row(184, 22, NICKEL);
    copper = row(0, 0, COPPER);
    label(model, 8, 16, "vacuum");
    label(model, 115, 325, "nickel", { "text-anchor": "middle", fill: INK });
    arrow = add(model, "line", { x1: 95, x2: 95, stroke: INK, "stroke-width": 1.5 });
    height = label(model, 101, 0, "", { fill: INK, "font-size": 13, stroke: "#ffffff", "stroke-width": 4, "paint-order": "stroke" });

    /* curves */
    var plot = root.querySelector(".cleed-curves"), theory = [], beams = data.beams.length, step = 56;
    var last = data.energy.length - 1;
    function x(i) { return 50 + 455 * i / last; }
    function level(beam) { return 58 + step * beam; }
    data.beams.forEach(function (name, beam) {
      function y(value) { return level(beam) - value * 0.46; }
      add(plot, "line", { x1: 50, x2: 505, y1: level(beam), y2: level(beam), stroke: GRID });
      name.split("+").forEach(function (part, i, parts) {
        label(plot, 42, level(beam) - 4 + 14 * (i + 1 - parts.length), (i ? "+" : "") + part, { "text-anchor": "end", fill: INK });
      });
      add(plot, "path", { d: path(data.experiment[beam], x, y), fill: "none", stroke: INK, "stroke-width": 1.3 });
      theory.push({ y: y, line: add(plot, "path", { fill: "none", stroke: THEORY, "stroke-width": 2 }) });
    });
    [100, 200, 300, 400].forEach(function (energy) {
      var place = x((energy - data.energy[0]) / (data.energy[1] - data.energy[0]));
      label(plot, place, level(beams - 1) + 18, energy, { "text-anchor": "middle" });
    });
    label(plot, 505, level(beams - 1) + 18, "energy (eV)", { "text-anchor": "end" });
    add(plot, "line", { x1: 330, x2: 350, y1: 322, y2: 322, stroke: INK, "stroke-width": 1.3 });
    label(plot, 355, 326, "experiment", { fill: INK });
    add(plot, "line", { x1: 430, x2: 450, y1: 322, y2: 322, stroke: THEORY, "stroke-width": 2 });
    label(plot, 455, 326, "theory", { fill: INK });

    /* R factor against the height, only for the heights which were tried */
    var minimum = root.querySelector(".cleed-minimum"), dots, marker;
    var first = structures[0].z, range = structures[structures.length - 1].z - first;
    function px(z) { return 50 + 690 * (z - first) / range; }
    function py(r) { return 150 - 130 * r; }
    [0, 0.5, 1].forEach(function (r) {
      add(minimum, "line", { x1: 50, x2: 740, y1: py(r), y2: py(r), stroke: GRID });
      label(minimum, 42, py(r) + 4, r, { "text-anchor": "end" });
    });
    label(minimum, 50, 11, "R factor of the heights which you tried");
    [5.8, 6.0, 6.2, 6.4].forEach(function (z) { label(minimum, px(z), 168, z.toFixed(1), { "text-anchor": "middle" }); });
    label(minimum, 395, 186, "height of the copper atoms (Å)", { "text-anchor": "middle" });
    dots = add(minimum, "g", {});
    marker = add(minimum, "circle", { r: 7, fill: "none", stroke: INK, "stroke-width": 2 });

    function dot(index) {
      if (seen[index]) { return; }
      seen[index] = true;
      add(dots, "circle", { cx: px(structures[index].z), cy: py(structures[index].r), r: 4, fill: THEORY });
    }

    function words(r) {
      if (r < 0.1) { return "Very good agreement."; }
      if (r < 0.2) { return "Good agreement."; }
      if (r < 0.5) { return "Some maxima agree, others do not."; }
      return "The curves do not agree.";
    }

    function show(index) {
      var item = structures[index], distance = item.z - data.nickel, y = 184 - 52 - (distance - 2.0) * 3 * 26;
      copper.setAttribute("transform", "translate(0," + y + ")");
      arrow.setAttribute("y1", y); arrow.setAttribute("y2", 184);
      height.setAttribute("y", (y + 184) / 2 + 4);
      height.textContent = distance.toFixed(2) + " Å";
      theory.forEach(function (curve, beam) { curve.line.setAttribute("d", path(item.theory[beam], x, curve.y)); });
      dot(index);
      marker.setAttribute("cx", px(item.z)); marker.setAttribute("cy", py(item.r));
      root.querySelector(".cleed-z").textContent = item.z.toFixed(2) + " Å (" + distance.toFixed(2) +
        " Å above the first nickel layer)";
      root.querySelector(".cleed-result").textContent = "R factor " + item.r.toFixed(2) + ", energy shift " +
        item.shift.toFixed(1) + " eV. " + words(item.r);
      slider.setAttribute("aria-valuetext", item.z.toFixed(2) + " angstrom, R factor " + item.r.toFixed(2));
    }

    slider.value = structures.map(function (item) { return item.z; }).indexOf(6.1);
    slider.addEventListener("input", function () { show(Number(slider.value)); });
    root.querySelector("button").addEventListener("click", function () {
      var best = structures.reduce(function (a, b) { return b.r < a.r ? b : a; });
      structures.forEach(function (item, index) { dot(index); });
      root.querySelector(".cleed-all").textContent = "The smallest R factor is " + best.r.toFixed(2) + " at " +
        best.z.toFixed(2) + " Å.";
    });
    structures.forEach(function (item) {
      var line = root.querySelector("tbody").insertRow();
      [item.z.toFixed(2), item.r.toFixed(2), item.shift.toFixed(1)].forEach(function (value) {
        line.insertCell().textContent = value;
      });
    });
    show(Number(slider.value));
  }

  document.addEventListener("DOMContentLoaded", function () {
    var root = document.getElementById("cleed-interactive");
    if (root && window.CLEED_NICU) { start(root, window.CLEED_NICU); }
  });
}());
