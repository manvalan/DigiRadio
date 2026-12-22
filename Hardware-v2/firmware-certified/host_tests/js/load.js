// uses-cert: stamp-file GOLD BBB5-3DFE-391B-C356
// Loads the page modules into globalThis.DR, in the order the page inlines
// them.
"use strict";
const path = require("node:path");
const www = path.join(__dirname, "../../components/net_shell/www");
const { scripts } = require(path.join(www, "build_page.js"));

// uses-cert: stamp GOLD 7D13-5918-1961-A0C9
module.exports = function load() {
  // uses-cert: stamp GOLD 7E63-B527-5A39-184A
  scripts.forEach((name) => require(path.join(www, "src", name)));
  return globalThis.DR;
};
