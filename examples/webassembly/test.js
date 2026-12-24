/* Test calculate.js in Node, with the files of the example Cu/Ni(111):

     node examples/webassembly/test.js <folder with cleed_nsym.js> <result of cleed_nsym>

   The second argument is a result file of another build. All intensities must be the same. */
const fs = require("node:fs");
const path = require("node:path");
const calculate = require("./calculate.js");

const [folder, expected] = process.argv.slice(2);
const root = path.join(__dirname, "..", "..");
const read = function (...parts) { return fs.readFileSync(path.join(root, ...parts), "latin1"); };
const values = function (text) { return text.split("\n").filter((line) => line && line[0] !== "#").join("\n"); };

async function main() {
  const createProgram = require(path.resolve(folder, "cleed_nsym.js"));
  const files = {
    "surface.inp": read("examples", "models", "nicu", "Ni111_Cu.inp"),
    "surface.bul": read("examples", "models", "nicu", "Ni111_Cu.bul"),
    "Cu_BVH.phs": read("data", "phase", "Cu_BVH.phs"),
    "Ni_BVH.phs": read("data", "phase", "Ni_BVH.phs"),
  };
  const result = values(await calculate(createProgram, files));
  if (result.split("\n").length !== 108) { throw new Error("not all energies:\n" + result); }
  if (result !== values(fs.readFileSync(expected, "latin1"))) { throw new Error("other intensities"); }

  delete files["Cu_BVH.phs"];
  const error = await calculate(createProgram, files).then(() => null, (reason) => reason);
  if (!error || !error.message.includes("Cu_BVH")) { throw new Error("no message for the missing file: " + error); }
  console.log("the example for web pages works");
}

main().catch(function (error) { console.error(error); process.exit(1); });
