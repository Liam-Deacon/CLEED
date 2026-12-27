/* Test calculate.js, worker.js and pool.js in Node, with the files of the example Cu/Ni(111):

     node examples/webassembly/test.js <folder with cleed_nsym.js> <result of cleed_nsym>

   The second argument is a result file of another build. All intensities must be the same. */
const fs = require("node:fs");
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
global.Worker = class {
  constructor(file) {
    const code = `const vm = require("node:vm"), fs = require("node:fs"), path = require("node:path");
      const { parentPort, workerData } = require("node:worker_threads");
      Object.assign(globalThis, { require, self: globalThis, postMessage: (data) => parentPort.postMessage(data) });
      globalThis.importScripts = (...files) => files.forEach((file) => {
        const found = workerData.folders.map((folder) => path.join(folder, file)).find((name) => fs.existsSync(name));
        vm.runInThisContext(fs.readFileSync(found || file, "utf8"));
      });
      parentPort.on("message", (data) => self.onmessage({ data }));
      importScripts(workerData.file);`;
    this.worker = new threads.Worker(code, { eval: true, workerData: { file: file, folders: [path.resolve(folder), __dirname] } });
    this.worker.on("message", (data) => this.onmessage({ data: data }));
    this.worker.on("error", (error) => this.onerror(error));
  }
  postMessage(data) { this.worker.postMessage(data); }
  terminate() { this.worker.terminate(); }
};
global.fetch = async function (file) {
  const data = fs.readFileSync(path.resolve(folder, file));
  return { arrayBuffer: async () => data };
};

const message = function (promise) { return promise.then(() => "no error", (reason) => reason.message); };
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

  // more structures than workers, one of them is wrong
  const higher = { ...files, "surface.inp": files["surface.inp"].replace(/(po: Cu_BVH\s+\S+\s+\S+\s+)\S+/, "$14.2") };
  const pool = await makePool("cleed_nsym.wasm", "worker.js", 3);
  const results = await Promise.all([
    pool.calculate(files), pool.calculate(higher), message(pool.calculate(wrong)), pool.calculate(files), pool.calculate(higher)]);
  check(values(results[0]) === native && values(results[3]) === native, "pool: other intensities");
  check(values(results[1]) === values(await calculate(createProgram, higher)) && results[1] !== results[0] &&
        values(results[4]) === values(results[1]), "pool: other intensities of the second structure");
  check(results[2].includes("Cu_BVH"), "pool: no message for the missing file");
  const together = await pool.calculateTogether(files);
  check(values(together) === native && header(together) === header(single), "the parts give another result");
  const lost = [1, 2, 3, 4].map(() => message(pool.calculate(files)));
  pool.close();
  check((await Promise.all(lost)).every((text) => text === "the pool is closed"), "close: calculations without an end");
  check((await message(pool.calculate(files))) === "there is no web worker", "calculation after close");

  const broken = await makePool("cleed_nsym.wasm", "missing.js", 2);
  check((await message(broken.calculateTogether(files))).startsWith("web worker: "), "no message for a missing worker file");
  console.log("the example for web pages works");
}

main().catch(function (error) { console.error(error); process.exit(1); });
