// Propagation loss is calculated here. Both comparisons use complete crfac
// runs recorded by doc/tools/how_it_works.py.
(() => {
    const depth = document.getElementById("how-depth");
    const slider = document.getElementById("how-vi");
    const bars = depth.querySelectorAll("rect");
    const labels = depth.querySelectorAll("[data-depth]");
    const c = 27.2113962 * 0.529177249 ** 2 / 2;
    const g2 = (Math.PI / 1.245) ** 2 + (Math.PI / 2.1564) ** 2;

    function loss(parallelSquared) {
        // Positive imaginary part of sqrt((158 + i vi) / c - k_parallel²).
        const x = 158 / c - parallelSquared;
        const y = slider.valueAsNumber / c;
        return y / Math.sqrt(2 * (Math.hypot(x, y) + x));
    }

    function attenuate() {
        const decay = loss(0) + loss(g2);
        labels.forEach((label, i) => {
            const fraction = Math.exp(-2 * decay * Number(label.dataset.depth));
            bars.item(i).setAttribute("width", 162 * fraction);
            label.textContent = (100 * fraction).toFixed(i ? 1 : 0) + "%";
        });
        document.getElementById("how-loss").textContent =
            slider.value + " eV. At 6.09 Å, " + labels[3].textContent + " returns.";
    }

    const menu = document.getElementById("how-shift");
    function compare() {
        document.querySelectorAll(".how-plot [data-shift]").forEach(group => {
            const show = group.dataset.shift === menu.value;
            group.setAttribute("display", show ? "inline" : "none");
            if (show) {
                document.getElementById("how-score").textContent = group.lastElementChild.textContent;
            }
        });
    }

    const offset = document.getElementById("how-offset");
    const samples = document.querySelectorAll(".how-plot [data-offset]");
    function align() {
        samples.forEach(sample => {
            const show = Number(sample.dataset.offset) === offset.valueAsNumber;
            sample.setAttribute("display", show ? "inline" : "none");
            if (show) {
                const start = Number(sample.dataset.input).toFixed(3);
                const fit = Number(sample.dataset.fit).toFixed(3);
                document.getElementById("how-results").textContent =
                    offset.value + " eV. Input " + start + ", fit " + fit + ".";
            }
        });
    }

    slider.addEventListener("input", attenuate);
    menu.addEventListener("change", compare);
    offset.addEventListener("input", align);
    attenuate();
    compare();
    align();
    slider.parentElement.hidden = menu.parentElement.hidden = offset.parentElement.hidden = false;
})();
