/* A web worker for try_it.js, started by pool.js of examples/webassembly. It calculates the curves of a
   structure with cleed_nsym or, if there is a file result.res, compares them with the experiment (crfac).
   doc/conf.py copies calculate.js and the programs to the folder of this file. */
importScripts("calculate.js", "cleed_nsym.js");
const createLeed = createProgram;
importScripts("crfac.js");                         // it has the same name createProgram
const createRfactor = createProgram;

const memory = new WebAssembly.Memory({ initial: 256, maximum: 65536 });           // for all calculations of this worker

self.onmessage = async function (event) {
  const { files: { programs, ...files }, options } = event.data;
  const warnings = [];
  const capture = (create) => (settings) => create({ ...settings, printErr(line) {
    if (/warning/i.test(line)) { warnings.push(line); }
    settings.printErr(line);
  } });
  try {
    let result;
    if (files["result.res"]) {
      const program = await runProgram(capture(createRfactor), files,
        ["-c", "curves.ctr", "-t", "result.res", "-w", "iv", "-o", "rfactor"], programs.crfac, memory);
      result = {};                                 // rfactor, iv.01e, iv.01t, iv.02e ...
      program.FS.readdir("/").filter((name) => /^(rfactor|iv\.\d+[et])$/.test(name)).forEach(function (name) {
        // eslint-disable-next-line security/detect-object-injection -- a file which crfac has written
        result[name] = program.FS.readFile("/" + name, { encoding: "utf8" });
      });
    } else {
      result = await calculate(capture(createLeed), files, options, programs.leed, memory);
    }
    self.postMessage({ result, warnings });
  } catch (error) {
    self.postMessage({ error: String(error.message || error) });
  }
};
