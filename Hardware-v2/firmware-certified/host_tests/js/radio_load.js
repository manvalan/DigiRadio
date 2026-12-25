// uses-cert: stamp-file GOLD 9899-D5B4-6754-D0C6
// Loads the scripts of the radio page into globalThis.DR, in the order the
// page inlines them, without the views that need a document.
"use strict";
const path = require("node:path");
const www = path.join(__dirname, "../../components/net_shell/www");

// The scripts that run in node: everything but the views.
// uses-cert: stamp GOLD 9D12-9899-4AFD-00DD
const pure = (name) => !name.endsWith("_view.js") &&
  !["router.js", "radio_page.js", "dom.js"].includes(name);

// uses-cert: stamp GOLD CB8A-1F14-853F-D2B2
module.exports = function load() {
  const { pages } = require(path.join(www, "build_page.js"));
  pages.radio.scripts.filter(pure)
    // uses-cert: stamp GOLD 682C-CEC1-8E4B-585C
    .forEach((name) => require(path.join(www, "radio", name)));
  return globalThis.DR;
};
