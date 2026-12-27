/* A web worker for pool.js. It stays alive and does one calculation after the other.
   cleed_nsym.js, cleed_nsym.wasm and calculate.js must be in the same folder. */
importScripts("cleed_nsym.js", "calculate.js");

let compiled = null;                               // the program, for all calculations of this worker

self.onmessage = async function (event) {
  try {
    if (!compiled) {
      const answer = await fetch("cleed_nsym.wasm");
      if (!answer.ok) { throw new Error("cleed_nsym.wasm: " + answer.status + " " + answer.statusText); }
      compiled = await WebAssembly.compile(await answer.arrayBuffer());
    }
    self.postMessage({ result: await calculate(createProgram, event.data.files, event.data.options, compiled) });
  } catch (error) {
    self.postMessage({ error: String(error.message || error) });
  }
};
