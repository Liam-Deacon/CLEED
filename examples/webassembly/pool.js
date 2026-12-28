/* Use several processor cores in a web page: each web worker does one calculation.

     const pool = makePool("worker.js", 4);
     const results = await Promise.all(structures.map((files) => pool.calculate(files)));
     const result = await pool.calculateTogether(files);      // one structure, all workers
     pool.close();

   "files" and the results are the same as in calculate.js. */
function makePool(workerFile, size) {
  if (!Number.isInteger(size) || size < 1) { throw new Error("wrong number of workers: " + size); }
  const jobs = [];                                 // not started yet
  const workers = [];

  const next = function () {
    for (const worker of workers) {
      while (jobs.length > 0 && !worker.job) {
        const job = jobs.shift();
        try {
          worker.postMessage({ files: job.files, options: job.options });
          worker.job = job;
        } catch (error) {                          // for example: a file is not a text
          job.reject(error);
        }
      }
    }
  };
  const stop = function (worker, reason) {         // reason: for the calculations which are lost
    if (!workers.includes(worker)) { return; }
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
      if (event.data.error === undefined) { job.resolve(event.data.result); } else { job.reject(new Error(event.data.error)); }
      next();
    };
    worker.onerror = function (event) {
      stop(worker, "web worker: " + (event.message || "could not start " + workerFile));
    };
    workers.push(worker);
  }

  const start = function (files, options) {
    return new Promise(function (resolve, reject) {
      if (workers.length === 0) { reject(new Error("there is no web worker")); return; }
      jobs.push({ files: files, options: options, resolve: resolve, reject: reject });
      next();
    });
  };

  /* Both functions copy the list of files, because the page may change it before the calculation starts. */
  return {
    /* The next free worker calculates this structure. */
    calculate: function (files) { return start({ ...files }, []); },

    /* Each worker calculates a part of the energies of this structure. */
    calculateTogether: async function (files) {
      const copy = { ...files };
      const parts = await Promise.all(
        Array.from({ length: size }, (_, k) => start(copy, ["-p", (k + 1) + "/" + size])));
      const lines = parts.map((text) => text.split("\n").filter((line) => line !== ""));
      const energies = lines.map((part) => part.filter((line) => line[0] !== "#"));
      const result = lines[0].filter((line) => line[0] === "#");
      energies[0].forEach(function (_, i) {
        // eslint-disable-next-line security/detect-object-injection -- i is the number of the line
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
