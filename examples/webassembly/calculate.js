/* Calculate I(V) curves with CLEED in a web page or in Node.

   createProgram: from cleed_nsym.js (build with WASM_FOR_WEB)
   files: object with the names and texts of surface.inp, surface.bul, and the phase
          shift files which they use, for example {"Cu_BVH.phs": "100 9 neng lmax ..."}
   options: more options of cleed_nsym, for example ["-p", "1/4"] (not needed)
   compiled: compiled cleed_nsym.wasm, only in a web worker (not needed)
   memory: a WebAssembly.Memory({ initial: 256, maximum: 65536 }), not needed. With the same one for all
           calculations of a web worker the browser needs less memory, because it frees an old one late.
   Returns the text of the result file. */
async function calculate(createProgram, files, options = [], compiled = null, memory = null) {
  const settings = ["-i", "surface.inp", "-b", "surface.bul", "-o", "result.res", ...options];
  const program = await runProgram(createProgram, files, settings, compiled, memory);
  return program.FS.readFile("/result.res", { encoding: "utf8" });
}

/* Run any program of CLEED once, for example crfac with createProgram from crfac.js:

     const program = await runProgram(createProgram, files, ["-c", "curves.ctr", "-t", "result.res", "-o", "rp.txt"]);
     const text = program.FS.readFile("/rp.txt", { encoding: "utf8" });

   files: all files which the program reads
   options: as in a terminal */
async function runProgram(createProgram, files, options, compiled = null, memory = null) {
  const messages = [];
  const print = function (line) {
    messages.push(line);
    if (messages.length > 10) { messages.shift(); }
  };
  const settings = {
    print: print,
    printErr: print,
    preRun: [function (module) { module.ENV.CLEED_PHASE = "/"; }],
  };
  if (compiled) {
    settings.instantiateWasm = function (imports, done) {
      done(new WebAssembly.Instance(compiled, imports), compiled);
      return {};
    };
  }
  if (memory) {
    new Uint8Array(memory.buffer).fill(0);         // a program expects an empty memory
    settings.wasmMemory = memory;
  }
  const program = await createProgram(settings);
  Object.entries(files).forEach(function ([name, text]) { program.FS.writeFile("/" + name, text); });
  const node = typeof process === "object" ? process : {};
  const exitCode = node.exitCode;                  // Emscripten changes the one of Node
  const status = program.callMain(options);
  node.exitCode = exitCode;
  if (status !== 0) {
    throw new Error("CLEED stopped:\n" + messages.join("\n"));
  }
  return program;
}

if (typeof module !== "undefined") {
  module.exports = calculate;
  module.exports.runProgram = runProgram;
}
