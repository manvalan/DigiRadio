// uses-cert: stamp-file GOLD A94A-BE3B-F0AD-CA7D
// Loads the page modules into globalThis.DR, in the order the page inlines
// them.
"use strict";
const path = require("node:path");
const www = path.join(__dirname, "../../components/net_shell/www");
const { pages } = require(path.join(www, "build_page.js"));

// uses-cert: stamp GOLD E69E-4D8E-8571-03C5
module.exports = function load() {
  // uses-cert: stamp GOLD 8084-7069-0FF5-ED14
  pages.update.scripts.forEach((name) => require(path.join(www, "src", name)));
  return globalThis.DR;
};
