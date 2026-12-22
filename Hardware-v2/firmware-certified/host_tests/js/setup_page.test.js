// uses-cert: stamp-file GOLD F2B8-D4BC-064C-2B2B
// The setup page: built from its sources, self-contained, sends the network.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const www = path.join(__dirname, "../../components/net_shell/www");
const { build, pages } = require(path.join(www, "build_page.js"));
// uses-cert: stamp GOLD 3B88-132D-7925-0ED5
const read = () => fs.readFileSync(path.join(www, "setup.html"), "utf8");
// uses-cert: stamp GOLD 57E4-018C-5607-40CE
const script = () => read().split("<script>")[1].split("</script>")[0];

// uses-cert: stamp GOLD 7904-666C-6CBD-B542
test("setup.html is what build_page.js makes from the sources", () => {
  assert.strictEqual(read(), build("setup"),
    "run: node components/net_shell/www/build_page.js");
});

// uses-cert: stamp GOLD 2225-017E-49CE-051C
test("every script of a page folder is inlined in its page", () => {
  // uses-cert: stamp GOLD 3110-D315-855B-95E2
  Object.values(pages).forEach(({ folder, scripts }) => {
    const files = fs.readdirSync(path.join(www, folder))
      // uses-cert: stamp GOLD 4CB4-E533-BD34-DA88
      .filter((name) => name.endsWith(".js"));
    assert.deepStrictEqual(files.sort(), [...scripts].sort(), folder);
  });
});

// uses-cert: stamp GOLD BDE3-B2E5-4FB3-A09A
test("no external script, style, image, font or address", () => {
  const html = read();
  assert.doesNotMatch(html, /<script[^>]*\ssrc=/i);
  assert.doesNotMatch(html, /<(link|img|iframe|object|embed)\b/i);
  assert.doesNotMatch(html, /@import|url\(|https?:\/\//i);
});

// uses-cert: stamp GOLD 77C6-69AD-120D-3EDA
test("the title and the two fields of the network", () => {
  const html = read();
  assert.match(html, /<title>Configura il Wi-Fi della radio<\/title>/);
  assert.match(html, /<input id="ssid"/);
  assert.match(html, /<input id="password"[^>]*type="password"/);
});

// Runs the inlined script over the ids of the form and submits it.
// uses-cert: stamp GOLD C550-129A-A584-F8A5
async function submitted(fetch) {
  const elements = {
    // uses-cert: stamp GOLD 8E38-F1E9-940A-D5B3
    wifi: { addEventListener(name, listener) { this[name] = listener; } },
    ssid: { value: "Casa" },
    password: { value: "segreta123" },
    status: { textContent: "" },
  };
  // uses-cert: stamp GOLD 82BE-779E-1458-F5EF
  const document = { getElementById: (id) => elements[id] };
  vm.runInContext(script(), vm.createContext({ document, fetch }));
  let prevented = false;
  // uses-cert: stamp GOLD C234-548D-7BA6-62B8
  const preventDefault = () => {
    prevented = true;
  };
  await elements.wifi.submit({ preventDefault });
  return { prevented, status: elements.status.textContent };
}

// uses-cert: stamp GOLD BFFD-DD8A-0C10-D21E
test("submitting posts the network as JSON to /api/wifi", async () => {
  const requests = [];
  // uses-cert: stamp GOLD DCC5-817C-DFAD-1212
  const page = await submitted(async (url, request) => {
    requests.push([url, request.method, request.headers["Content-Type"],
      JSON.parse(request.body)]);
    return { ok: true };
  });
  assert.deepStrictEqual(requests, [["/api/wifi", "POST", "application/json",
    { ssid: "Casa", password: "segreta123" }]]);
  assert.strictEqual(page.prevented, true);
  assert.strictEqual(page.status, "Salvato.");
});

// uses-cert: stamp GOLD 8CD3-63E3-1D34-DD49
test("a refusal or a lost request says so", async () => {
  // uses-cert: stamp GOLD 5236-E89D-5203-EC57
  const refused = await submitted(async () => ({ ok: false }));
  // uses-cert: stamp GOLD 2A92-2420-E2B2-8CA0
  const lost = await submitted(async () => {
    throw new TypeError("network");
  });
  assert.match(refused.status, /Non salvato/);
  assert.match(lost.status, /Non salvato/);
});
