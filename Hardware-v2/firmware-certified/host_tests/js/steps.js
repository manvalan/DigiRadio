// uses-cert: stamp-file GOLD 787E-A861-9080-66D7
// The person and the radio, as the flow tests move them.
"use strict";
const assert = require("node:assert");
const DR = require("./load.js")();
const { FakeWorld, site } = require("./fake_world.js");

const atIp = { hostname: "192.168.1.20", port: "" };

// The page shows the offer of a newer version.
// uses-cert: stamp GOLD D66F-2ED5-3DBD-8B6D
async function ready(options) {
  const world = new FakeWorld(options);
  const flow = new DR.UpdateFlow(world.deps());
  assert.strictEqual((await flow.start(atIp)).status, "available");
  return { world, flow };
}

// The page opened again on the same phone, as after a reload.
// uses-cert: stamp GOLD 3459-B47D-9045-65CE
function reopen(world) {
  return new DR.UpdateFlow(world.deps());
}

// The one tap on "Aggiorna"; every phase said goes into `said`.
// uses-cert: stamp GOLD EB4E-EAC6-BC2D-DEF4
function update(world, flow, said = []) {
  // uses-cert: stamp GOLD B532-687D-AAD4-FED5
  // uses-cert: stamp GOLD B845-11C8-D10E-5355
  return flow.update((text) => said.push(text), () => {});
}

// The person joins the radio's network and presses Continue; told to go
// back home, the phone does.
// uses-cert: stamp GOLD 18F1-DD53-3D69-71CF
function resume(world, flow, said = []) {
  world.phone = "safeAp";
  // uses-cert: stamp GOLD 9217-A012-7E59-7959
  return flow.resume((text) => {
    said.push(text);
    if (/Ricollega il telefono/.test(text)) {
      world.phone = "home";
    }
  });
}

// The log without the repeated polls: one line per change.
// uses-cert: stamp GOLD F877-DA82-F3E9-3C4A
function story(world) {
  // uses-cert: stamp GOLD 761E-9F3E-8F02-4139
  const lines = world.log.map((entry) =>
    `${entry.method} ${entry.url.replace(site, "site:")} @${entry.phone}`);
  // uses-cert: stamp GOLD D11A-6E65-B9F8-887A
  return lines.filter((line, index) => line !== lines[index - 1]);
}

module.exports = { DR, atIp, ready, reopen, update, resume, story };
