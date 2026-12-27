/* A web worker for pool.js. It stays alive and does one calculation after the other.
   cleed_nsym.js, cleed_nsym.wasm and calculate.js must be in the same folder. */
importScripts("cleed_nsym.js", "calculate.js");

// Load and compile the program once for all calculations.
const compiled = fetch("cleed_nsym.wasm").then((answer) => answer.arrayBuffer()).then((data) => WebAssembly.compile(data));

self.onmessage = async function (event) {
  try {
    self.postMessage({ result: await calculate(createProgram, event.data.files, event.data.options, await compiled) });
  } catch (error) {
    self.postMessage({ error: String(error.message || error) });
  }
};
