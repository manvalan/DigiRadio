// uses-cert: stamp-file GOLD 6353-1006-75AE-4A11
// Loads the page modules into globalThis.DR, in the order the page inlines
// them.
"use strict";
const path = require("node:path");
const www = path.join(__dirname, "../../components/net_shell/www");
const { pages } = require(path.join(www, "build_page.js"));

// uses-cert: stamp GOLD 5A30-8005-75E8-6E20
module.exports = function load() {
  // uses-cert: stamp GOLD 41A9-1288-DF8E-F7C6
  pages.update.scripts.forEach((name) => require(path.join(www, "src", name)));
  return globalThis.DR;
};
