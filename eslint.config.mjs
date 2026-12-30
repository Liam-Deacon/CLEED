// Checks of the job "quality" for our JavaScript:
// npm install --no-save --ignore-scripts eslint@9.39.5 @eslint/js@9.39.5 eslint-plugin-security@3.0.1
// npx eslint --max-warnings 0
import js from "@eslint/js";
import security from "eslint-plugin-security";

const names = (text) => Object.fromEntries(text.split(" ").map((name) => [name, "readonly"]));

export default [
  { ignores: ["build*/**", "node_modules/**", "src/**"] },   // src: only generated help pages and other authors
  js.configs.recommended,
  security.configs.recommended,
  { files: ["**/*.js"], languageOptions: { sourceType: "script", globals: names("WebAssembly console module process setTimeout") } },
  { files: ["doc/**/*.js"], languageOptions: { globals: names("document window") } },
  { files: ["doc/_static/try_it/try_it.js"],
    languageOptions: { globals: names("Blob ResizeObserver TextDecoder TextEncoder URL clearTimeout fetch location navigator performance") } },
  { files: ["doc/_static/try_it/worker.js"],
    languageOptions: { globals: names("self importScripts calculate runProgram createProgram") } },
  { files: ["examples/webassembly/{pool,worker}.js"],
    languageOptions: { globals: names("self importScripts fetch Worker calculate createProgram") } },
  { files: ["examples/webassembly/test.js"],
    languageOptions: { globals: names("require global Buffer __dirname __filename") },
    // the developer who starts the test gives the names of the files
    rules: { "security/detect-non-literal-fs-filename": "off", "security/detect-non-literal-require": "off" } },
];
