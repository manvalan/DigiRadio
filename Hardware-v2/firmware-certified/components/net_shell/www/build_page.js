// uses-cert: stamp-file GOLD 0CD1-4D2D-22CF-B033
// Writes the pages of the radio that are built from several files:
// update.html from src/, setup.html from setup/ and radio.html, the page of
// the radio at its own address, from radio/. Each one is the
// page.html of its folder with its scripts inlined, in one self-contained
// file that the firmware build packs with gzip (../gzip_page.cmake).
//
// To change a page, or to add a file to it:
// 1. edit page.html or the scripts in its folder; page.html keeps one
//    <script> element that holds only the SCRIPTS mark;
// 2. a new .js file is also added to the scripts of its page below, after
//    the files it uses; a script is one plain block that shares names
//    through globalThis.DR, with no import and no require;
// 3. rebuild with: node components/net_shell/www/build_page.js
// 4. certify and stamp, then commit the sources with the built page.
// The tests fail when a built page is stale or a .js file is not listed.
// A new page also needs a row below, its name in ../CMakeLists.txt, an
// accessor in idf_board_page and a route.
"use strict";
const fs = require("node:fs");
const path = require("node:path");

// The scripts are in the order the page inlines them.
const pages = {
  update: {
    folder: "src",
    output: "update.html",
    scripts: ["config.js", "sha_constants.js", "text.js", "sha256.js",
      "version.js", "manifest.js", "image_layout.js", "image_check.js",
      "net.js", "radio.js", "safe_ap.js", "site.js", "messages.js",
      "attempt.js", "delivery.js", "flow.js", "view.js", "page.js"],
  },
  setup: {
    folder: "setup",
    output: "setup.html",
    scripts: ["setup_constants.js", "setup.js"],
  },
  radio: {
    folder: "radio",
    output: "radio.html",
    scripts: ["radio_constants.js", "radio_text.js", "request_queue.js",
      "radio_api.js", "features.js", "poller.js", "listen_model.js",
      "stations_model.js", "radio_model.js", "sound_model.js",
      "outputs_model.js", "timer_model.js", "speaker_model.js",
      "wifi_model.js", "password_model.js", "radio_state.js", "reader.js",
      "dom.js", "listen_view.js", "stations_view.js", "radio_view.js",
      "sheets_view.js", "setup_view.js", "router.js", "radio_page.js"],
  },
};
const mark = "/* SCRIPTS */\n";

// uses-cert: stamp GOLD E341-6F6E-FF30-0D08
const read = (folder, name) =>
  fs.readFileSync(path.join(__dirname, folder, name), "utf8");

// uses-cert: stamp GOLD 1ECF-4AD9-2B1B-BAE3
function build(page) {
  const { folder, scripts } = pages[page];
  // The certification stamps stay in the sources: the page does not need
  // them, and a new stamp does not change the served file.
  // uses-cert: stamp GOLD 794E-90E6-596E-B46C
  const code = scripts.map((name) => read(folder, name)).join("")
    .replace(/^[ \t]*\/\/ uses-cert: stamp.*\n/gm, "");
  // A function, so that "$" in the code is not a replacement pattern.
  // uses-cert: stamp GOLD 5CE1-2BEB-8A1E-49C3
  return read(folder, "page.html").replace(mark, () => code);
}

// uses-cert: stamp GOLD 7E80-785A-B457-5C17
function write(page) {
  fs.writeFileSync(path.join(__dirname, pages[page].output), build(page));
}

module.exports = { build, pages };

if (require.main === module) {
  Object.keys(pages).forEach(write);
}
