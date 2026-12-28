/* Test calculate.js, worker.js and pool.js in Node, with the files of the example Cu/Ni(111):

     node examples/webassembly/test.js <folder with cleed_nsym.js> <result of cleed_nsym>

   The second argument is a result file of another build. All intensities must be the same. */
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const threads = require("node:worker_threads");
const calculate = require("./calculate.js");
const makePool = require("./pool.js");

const [folder, expected] = process.argv.slice(2);
const root = path.join(__dirname, "..", "..");
const read = function (...parts) { return fs.readFileSync(path.join(root, ...parts), "latin1"); };
const values = function (text) { return text.split("\n").filter((line) => line && line[0] !== "#").join("\n"); };
const header = function (text) { return text.split("\n").filter((line) => /^#(en|bn|bi)/.test(line)).join("\n"); };

/* Node has other workers than a web page. This makes the functions of the web page from them, so that the
   test uses the same files. */
const started = [];                                // options of all calculations
const useWorkers = function (wasmFile, missing = 0) {
  const prelude = `const vm = require("node:vm"), fs = require("node:fs"), path = require("node:path");
    const { parentPort, workerData } = require("node:worker_threads");
    const find = (file) => workerData.folders.map((folder) => path.join(folder, file)).find((name) => fs.existsSync(name)) || file;
    Object.assign(globalThis, { require, self: globalThis, postMessage: (data) => parentPort.postMessage(data) });
    globalThis.importScripts = (...files) => files.forEach((file) => vm.runInThisContext(fs.readFileSync(find(file), "utf8")));
    process.on("unhandledRejection", () => {});    // as in a web page: this does not end the worker
    let missing = workerData.missing;              // the first requests fail
    globalThis.fetch = async () => missing-- > 0 ? new Response("", { status: 503 }) : new Response(fs.readFileSync(workerData.wasmFile));
    parentPort.on("message", (data) => self.onmessage({ data }));
    importScripts(workerData.file);`;
  global.Worker = class {
    constructor(file) {
      const folders = [path.resolve(folder), __dirname];
      this.worker = new threads.Worker(prelude, { eval: true, workerData: { file: file, folders: folders, wasmFile: wasmFile, missing: missing } });
      this.worker.on("message", (data) => this.onmessage({ data: data }));
      this.worker.on("error", (error) => this.onerror(error));
    }
    postMessage(data) { this.worker.postMessage(data); started.push(data.options.join(" ")); }
    terminate() { this.worker.terminate(); }
  };
};

const message = function (promise) {               // of the error
  const noEnd = new Promise((resolve) => setTimeout(resolve, 60000, "no end").unref());
  return Promise.race([promise.then(() => "no error", (reason) => reason.message), noEnd]);
};
const check = function (right, text) { if (!right) { throw new Error(text); } };

async function main() {
  const createProgram = require(path.resolve(folder, "cleed_nsym.js"));
  const files = {
    "surface.inp": read("examples", "models", "nicu", "Ni111_Cu.inp"),
    "surface.bul": read("examples", "models", "nicu", "Ni111_Cu.bul"),
    "Cu_BVH.phs": read("data", "phase", "Cu_BVH.phs"),
    "Ni_BVH.phs": read("data", "phase", "Ni_BVH.phs"),
  };
  const native = values(fs.readFileSync(expected, "latin1"));
  const single = await calculate(createProgram, files);
  check(values(single).split("\n").length === 108, "not all energies:\n" + single);
  check(values(single) === native, "other intensities");

  const wrong = { ...files };
  delete wrong["Cu_BVH.phs"];
  check((await message(calculate(createProgram, wrong))).includes("Cu_BVH"), "no message for the missing file");

  // the same memory for several calculations, the first one ends with an error
  const memory = new WebAssembly.Memory({ initial: 256, maximum: 65536 });
  check((await message(calculate(createProgram, wrong, [], null, memory))).includes("Cu_BVH"), "no message for the missing file");
  for (let i = 0; i < 2; i++) {
    check(values(await calculate(createProgram, files, [], null, memory)) === native, "the same memory: other intensities");
  }
  check(memory.buffer.byteLength > 256 * 65536, "the programs have not used this memory");

  // a page can also use the other functions of Emscripten
  const states = [];
  await createProgram({ setStatus: (text) => states.push(text) });
  check(states.length > 0, "setStatus was not called");

  // more structures than workers, two of them are wrong
  useWorkers(path.resolve(folder, "cleed_nsym.wasm"));
  const higher = { ...files, "surface.inp": files["surface.inp"].replace(/(po: Cu_BVH\s+\S+\s+\S+\s+)\S+/, "$14.2") };
  const pool = makePool("worker.js", 3);
  const results = await Promise.all([
    pool.calculate(files), pool.calculate(higher), message(pool.calculate(wrong)), pool.calculate(files),
    message(pool.calculate({ "surface.inp": () => "not a text" })), pool.calculate(higher)]);
  check(values(results[0]) === native && values(results[3]) === native, "pool: other intensities");
  check(values(results[1]) === values(await calculate(createProgram, higher)) && values(results[1]) !== native &&
        values(results[5]) === values(results[1]), "pool: other intensities of the second structure");
  check(results[2].includes("Cu_BVH"), "pool: no message for the missing file");
  check(results[4].includes("could not be cloned"), "pool: no message for the wrong type: " + results[4]);

  // one structure in parts. The page changes its list of files at once: this must not change the calculation.
  started.length = 0;
  const changed = { ...files };
  const busy = pool.calculate(higher);
  const together = pool.calculateTogether(changed);
  const last = pool.calculate(changed);
  Object.assign(changed, higher);
  check(values(await together) === native && header(await together) === header(single), "the parts give another result");
  check(values(await last) === native && values(await busy) === values(results[1]), "pool: other intensities after a change");
  check(started.join() === ",-p 1/3,-p 2/3,-p 3/3,", "other calculations: " + started.join());

  const lost = [1, 2, 3, 4].map(() => message(pool.calculate(files)));
  pool.close();
  check((await Promise.all(lost)).every((text) => text === "the pool is closed"), "close: calculations without an end");
  check((await message(pool.calculate(files))) === "there is no web worker", "calculation after close");

  // files which are missing or wrong
  const broken = makePool("missing.js", 2);
  check((await message(broken.calculateTogether(files))).startsWith("web worker: "), "no message for a missing worker file");
  const empty = path.join(fs.mkdtempSync(path.join(os.tmpdir(), "cleed-")), "empty.wasm");
  fs.writeFileSync(empty, Buffer.from([0, 97, 115, 109, 1, 0, 0, 0]));
  for (const wasmFile of [__filename, empty]) {    // not a WebAssembly file, another program
    useWorkers(wasmFile);
    const other = makePool("worker.js", 1);
    const answer = await message(other.calculate(files));
    check(answer !== "no error" && answer !== "no end", wasmFile + ": " + answer);
    other.close();
  }
  useWorkers(path.resolve(folder, "cleed_nsym.wasm"), 1);
  const slow = makePool("worker.js", 1);           // the server answers only the second request
  check((await message(slow.calculate(files))).includes("503"), "no message for a server error");
  check(values(await slow.calculate(files)) === native, "no calculation after a server error");
  slow.close();
  fs.rmSync(path.dirname(empty), { recursive: true });
  for (const size of [0, 2.5, undefined]) {
    check((await message(Promise.resolve().then(() => makePool("worker.js", size)))).startsWith("wrong number"), "size " + size);
  }
  console.log("the example for web pages works");
}

main().catch(function (error) { console.error(error); process.exit(1); });
