// uses-cert: stamp-file GOLD 930F-B61A-B9BA-D045
// The person and the radio, as the flow tests move them.
"use strict";
const assert = require("node:assert");
const DR = require("./load.js")();
const { FakeWorld, site } = require("./fake_world.js");

const atIp = { hostname: "192.168.1.20", port: "" };

// The page has said yes and downloaded the image.
// uses-cert: stamp GOLD 3932-B630-9E29-967C
async function ready(options) {
  const world = new FakeWorld(options);
  const flow = new DR.UpdateFlow(world.deps());
  assert.strictEqual((await flow.start(atIp)).status, "available");
  flow.accept();
  await flow.download();
  return { world, flow };
}

// The person joins the radio's network and presses Continue; told to go
// back home, the phone does.
// uses-cert: stamp GOLD E065-D9A4-6793-07EE
function resume(world, flow, said = []) {
  world.phone = "safeAp";
  // uses-cert: stamp GOLD 4D0A-FD70-BD41-70ED
  return flow.resume((text) => {
    said.push(text);
    if (/Ricollega il telefono/.test(text)) {
      world.phone = "home";
    }
  });
}

// The whole flow up to the end of the first Continue.
// uses-cert: stamp GOLD 53DE-B1EC-CE9D-B1B4
async function update(world, flow) {
  assert.strictEqual((await flow.install()).status, "joinAp");
  await world.sleep(10000);
  return resume(world, flow);
}

// The log without the repeated polls: one line per change.
// uses-cert: stamp GOLD 8E76-91E2-AB87-5C82
function story(world) {
  // uses-cert: stamp GOLD ED81-7054-B660-DFF1
  const lines = world.log.map((entry) =>
    `${entry.method} ${entry.url.replace(site, "site:")} @${entry.phone}`);
  // uses-cert: stamp GOLD 0C12-16EB-CF23-55F3
  return lines.filter((line, index) => line !== lines[index - 1]);
}

module.exports = { DR, atIp, ready, resume, update, story };
