// uses-cert: stamp-file GOLD F461-09C2-8894-1B69
// Writes update.html: src/page.html with every script inlined. Run it after
// any change under src/; page.test.js fails when update.html is stale.
"use strict";
const fs = require("node:fs");
const path = require("node:path");

// In the order the page inlines them: each uses the ones before it.
const scripts = ["config.js", "sha_constants.js", "text.js", "sha256.js",
  "version.js", "manifest.js", "image_check.js", "net.js", "radio.js",
  "safe_ap.js", "site.js", "messages.js", "delivery.js", "flow.js",
  "view.js", "page.js"];
const mark = "/* SCRIPTS */\n";

// uses-cert: stamp GOLD 231F-97A8-9E67-3E92
const read = (name) =>
  fs.readFileSync(path.join(__dirname, "src", name), "utf8");

// uses-cert: stamp GOLD 9A46-3BCF-FE9E-35B3
function build() {
  // The certification stamps stay in the sources: the page does not need
  // them, and a new stamp does not change the served file.
  const code = scripts.map(read).join("")
    .replace(/^[ \t]*\/\/ uses-cert: stamp.*\n/gm, "");
  // A function, so that "$" in the code is not a replacement pattern.
  // uses-cert: stamp GOLD 4EAE-292A-102F-F51B
  return read("page.html").replace(mark, () => code);
}

module.exports = { build, scripts };

if (require.main === module) {
  fs.writeFileSync(path.join(__dirname, "update.html"), build());
}
