// uses-cert: stamp-file GOLD F36E-BFD2-93DE-9737
// The person and the radio, as the flow tests move them.
"use strict";
const assert = require("node:assert");
const DR = require("./load.js")();
const { FakeWorld, site } = require("./fake_world.js");

const atIp = { hostname: "192.168.1.20", port: "" };

// The page shows the offer of a newer version.
// uses-cert: stamp GOLD C947-51E1-B421-6CE3
async function ready(options) {
  const world = new FakeWorld(options);
  const flow = new DR.UpdateFlow(world.deps());
  assert.strictEqual((await flow.start(atIp)).status, "available");
  return { world, flow };
}

// The page opened again on the same phone, as after a reload.
// uses-cert: stamp GOLD 4A81-F481-EACB-DA2F
function reopen(world) {
  return new DR.UpdateFlow(world.deps());
}

// The one tap on "Aggiorna"; every phase said goes into `said`.
// uses-cert: stamp GOLD B4AB-2FFF-7F43-A883
function update(world, flow, said = []) {
  // uses-cert: stamp GOLD 4622-7544-D21C-9525
  // uses-cert: stamp GOLD CB57-7EED-6634-A372
  return flow.update((text) => said.push(text), () => {});
}

// The person joins the radio's network and presses Continue; told to go
// back home, the phone does.
// uses-cert: stamp GOLD E065-D9A4-6793-07EE
function resume(world, flow, said = []) {
  world.phone = "safeAp";
  // uses-cert: stamp GOLD 6E61-58F4-F709-C3FB
  return flow.resume((text) => {
    said.push(text);
    if (/Ricollega il telefono/.test(text)) {
      world.phone = "home";
    }
  });
}

// The log without the repeated polls: one line per change.
// uses-cert: stamp GOLD 8E76-91E2-AB87-5C82
function story(world) {
  // uses-cert: stamp GOLD DF75-5996-6B93-103E
  const lines = world.log.map((entry) =>
    `${entry.method} ${entry.url.replace(site, "site:")} @${entry.phone}`);
  // uses-cert: stamp GOLD 73AE-E4B8-E5A2-5CA8
  return lines.filter((line, index) => line !== lines[index - 1]);
}

module.exports = { DR, atIp, ready, reopen, update, resume, story };
