// uses-cert: stamp-file GOLD 11E3-64D5-0A41-3BDA
// The envelope of the page file on U3, as the firmware reads it
// (components/net_shell/include/net_shell/page_file_constants.hpp): the
// round-trip test fails when the two disagree.
"use strict";

module.exports = Object.freeze({
  magic: "DRPG",
  formatVersion: 1,
  fileLimit: 96 * 1024,
  headerBytes: 16,
  formatOffset: 4,
  lengthOffset: 8,
  crcOffset: 12,
});
