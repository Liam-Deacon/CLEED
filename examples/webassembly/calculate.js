/* Calculate I(V) curves with CLEED in a web page or in Node.

   createProgram: from cleed_nsym.js (build with WASM_FOR_WEB)
   files: object with the names and texts of surface.inp, surface.bul, and the phase
          shift files which they use, for example {"Cu_BVH.phs": "100 9 neng lmax ..."}
   options: more options of cleed_nsym, for example ["-p", "1/4"] (not needed)
   module: compiled cleed_nsym.wasm, if there is one already (not needed)
   Returns the text of the result file. */
async function calculate(createProgram, files, options = [], module = null) {
  const messages = [];
  const print = function (line) {
    messages.push(line);
    if (messages.length > 10) { messages.shift(); }
  };
  const settings = {
    print: print,
    printErr: print,
    preRun: [function (program) { program.ENV.CLEED_PHASE = "/"; }],
  };
  if (module) {
    settings.instantiateWasm = function (imports, done) {
      WebAssembly.instantiate(module, imports).then((instance) => done(instance, module));
      return {};
    };
  }
  const program = await createProgram(settings);
  Object.entries(files).forEach(function ([name, text]) { program.FS.writeFile("/" + name, text); });
  const node = typeof process === "object" ? process : {};
  const exitCode = node.exitCode;                  // Emscripten changes the one of Node
  const status = program.callMain(["-i", "surface.inp", "-b", "surface.bul", "-o", "result.res", ...options]);
  node.exitCode = exitCode;
  if (status !== 0) {
    throw new Error("CLEED stopped:\n" + messages.join("\n"));
  }
  return program.FS.readFile("/result.res", { encoding: "utf8" });
}

if (typeof module !== "undefined") {
  module.exports = calculate;
}
