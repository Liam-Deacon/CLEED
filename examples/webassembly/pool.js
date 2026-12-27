/* Use several processor cores in a web page: each web worker does one calculation.

     const pool = await makePool("cleed_nsym.wasm", "worker.js", navigator.hardwareConcurrency);
     const results = await Promise.all(structures.map((files) => pool.calculate(files)));
     const result = await pool.calculateTogether(files);      // one structure, all workers
     pool.close();

   "files" and the results are the same as in calculate.js. */
async function makePool(wasmFile, workerFile, size) {
  const compiled = await WebAssembly.compile(await (await fetch(wasmFile)).arrayBuffer());
  const jobs = [];                                 // not started yet
  const workers = [];

  const next = function () {
    for (const worker of workers) {
      if (jobs.length > 0 && !worker.job) {
        worker.job = jobs.shift();
        worker.postMessage({ files: worker.job.files, options: worker.job.options });
      }
    }
  };
  const stop = function (worker, reason) {         // reason: for the calculations which are lost
    worker.terminate();
    workers.splice(workers.indexOf(worker), 1);
    if (worker.job) { worker.job.reject(new Error(reason)); }
    if (workers.length === 0) { jobs.splice(0).forEach((job) => job.reject(new Error(reason))); }
  };
  for (let i = 0; i < size; i++) {
    const worker = new Worker(workerFile);
    worker.onmessage = function (event) {
      const job = worker.job;
      worker.job = null;
      next();
      if (event.data.error === undefined) { job.resolve(event.data.result); } else { job.reject(new Error(event.data.error)); }
    };
    worker.onerror = function (event) {
      stop(worker, "web worker: " + (event.message || "could not start " + workerFile));
    };
    worker.postMessage({ compiled: compiled });
    workers.push(worker);
  }

  const start = function (files, options) {
    return new Promise(function (resolve, reject) {
      if (workers.length === 0) { reject(new Error("there is no web worker")); return; }
      jobs.push({ files: files, options: options, resolve: resolve, reject: reject });
      next();
    });
  };

  return {
    /* The next free worker calculates this structure. */
    calculate: function (files) { return start(files, []); },

    /* Each worker calculates a part of the energies of this structure. */
    calculateTogether: async function (files) {
      const parts = await Promise.all(
        Array.from({ length: size }, (_, k) => start(files, ["-p", (k + 1) + "/" + size])));
      const lines = parts.map((text) => text.split("\n").filter((line) => line !== ""));
      const energies = lines.map((part) => part.filter((line) => line[0] !== "#"));
      const result = lines[0].filter((line) => line[0] === "#");
      energies[0].forEach(function (_, i) {
        energies.forEach(function (part) { if (i < part.length) { result.push(part[i]); } });
      });
      return result.join("\n") + "\n";
    },

    close: function () { workers.slice().forEach((worker) => stop(worker, "the pool is closed")); },
  };
}

if (typeof module !== "undefined") {
  module.exports = makePool;
}
