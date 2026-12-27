/* A web worker for pool.js. It stays alive and does one calculation after the other.
   cleed_nsym.js and calculate.js must be in the same folder. */
importScripts("cleed_nsym.js", "calculate.js");

let compiled;                                      // cleed_nsym.wasm

self.onmessage = async function (event) {
  if (event.data.compiled) {
    compiled = event.data.compiled;
    return;
  }
  try {
    self.postMessage({ result: await calculate(createProgram, event.data.files, event.data.options, compiled) });
  } catch (error) {
    self.postMessage({ error: String(error.message || error) });
  }
};
