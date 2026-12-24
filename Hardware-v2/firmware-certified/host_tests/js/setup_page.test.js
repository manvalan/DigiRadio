// uses-cert: stamp-file GOLD 7C38-57B2-7A76-0F18
// The setup page: built from its sources, self-contained, lists the networks
// nearby and sends the chosen one.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const www = path.join(__dirname, "../../components/net_shell/www");
const { build, pages } = require(path.join(www, "build_page.js"));
// uses-cert: stamp GOLD 63E9-5D58-BD7B-61AE
const read = () => fs.readFileSync(path.join(www, "setup.html"), "utf8");
// uses-cert: stamp GOLD 13AE-7810-C10F-F27F
const script = () => read().split("<script>")[1].split("</script>")[0];

// uses-cert: stamp GOLD CC07-C1E2-13B0-51E4
test("setup.html is what build_page.js makes from the sources", () => {
  assert.strictEqual(read(), build("setup"),
    "run: node components/net_shell/www/build_page.js");
});

// uses-cert: stamp GOLD 7F40-8961-2573-36AA
test("every script of a page folder is inlined in its page", () => {
  // uses-cert: stamp GOLD AA7F-B487-BFCC-2263
  Object.values(pages).forEach(({ folder, scripts }) => {
    const files = fs.readdirSync(path.join(www, folder))
      // uses-cert: stamp GOLD 76B6-8361-3493-DD0E
      .filter((name) => name.endsWith(".js"));
    assert.deepStrictEqual(files.sort(), [...scripts].sort(), folder);
  });
});

// uses-cert: stamp GOLD 99FB-604F-5300-C49B
test("no external script, style, image, font or address", () => {
  const html = read();
  assert.doesNotMatch(html, /<script[^>]*\ssrc=/i);
  assert.doesNotMatch(html, /<(link|img|iframe|object|embed)\b/i);
  assert.doesNotMatch(html, /@import|url\(|https?:\/\//i);
});

// uses-cert: stamp GOLD E026-FCBA-F1B4-F577
test("the title and the two fields of the network", () => {
  const html = read();
  assert.match(html, /<title>Configura il Wi-Fi della radio<\/title>/);
  assert.match(html, /<input id="ssid"/);
  assert.match(html, /<input id="password"[^>]*type="password"/);
});

// One entry of the fake page: what the script reads and what it sets.
// uses-cert: stamp GOLD DC04-950A-A58F-1486
function element(value) {
  return {
    value,
    textContent: "",
    listeners: {},
    children: [],
    // uses-cert: stamp GOLD F824-50AD-D6A1-9582
    addEventListener(name, listener) { this.listeners[name] = listener; },
    // uses-cert: stamp GOLD 3C7D-B25F-7E26-81B9
    appendChild(child) { this.children.push(child); },
    // uses-cert: stamp GOLD 7A09-2779-BAE4-170F
    replaceChildren(...children) { this.children = children; },
    // uses-cert: stamp GOLD 993E-8F2D-5569-40EE
    focus() { this.focused = true; },
  };
}

// The elements the script of the page asks for, filled as a person would.
// uses-cert: stamp GOLD 69E8-9839-D577-5CEA
const fields = () => ({
  wifi: element(""),
  ssid: element("Casa"),
  password: element("segreta123"),
  status: element(""),
  networks: element(""),
  rescan: element(""),
});

// Runs the inlined script over a fake page, with the given answers of the
// radio by path. The retries of the script wait in timers.
// uses-cert: stamp GOLD 140B-B4B4-3499-BDB3
async function opened(answers) {
  const elements = fields();
  const requests = [];
  const timers = [];
  const document = {
    // uses-cert: stamp GOLD EF3D-3C2B-6FB0-30F3
    getElementById: (id) => elements[id],
    // uses-cert: stamp GOLD 8DFF-6ECA-5922-1CEC
    createElement: () => element(""),
  };
  // uses-cert: stamp GOLD 991B-AF85-7CA5-AC19
  const fetch = async (url, request) => {
    requests.push([url, request]);
    return answers[url]();
  };
  // uses-cert: stamp GOLD 527A-E4C4-34F2-58C8
  const setTimeout = (retry) => timers.push(retry);
  const context = vm.createContext({ document, fetch, setTimeout });
  vm.runInContext(script(), context);
  await settled();
  const words = context.DR.setupConfig;
  return { elements, requests, timers, words };
}

// Lets every pending answer reach the page.
// uses-cert: stamp GOLD 66ED-FA24-E22A-8BD3
// uses-cert: stamp GOLD 5964-E4D8-8EEE-61C4
const settled = () => new Promise((resolve) => setImmediate(resolve));

// A scan that answers with the given networks.
// uses-cert: stamp GOLD 4BC4-47D6-3EBD-2CAD
const found = (...networks) => async () =>
  // uses-cert: stamp GOLD 0EB7-9EAB-F5D4-3C14
  ({ ok: true, json: async () => ({ networks }) });

// An answer that refuses with a status and a reason.
// uses-cert: stamp GOLD EC48-A108-2050-3C73
const refusal = (status, reason) => async () =>
  // uses-cert: stamp GOLD 4C77-D185-4186-EF5D
  ({ ok: false, status, json: async () => ({ reason }) });

// A request that never arrives.
// uses-cert: stamp GOLD 53BB-65CA-D79A-9AB7
const lost = async () => {
  throw new TypeError("network");
};

// Opens the page with this answer to a save and submits the form.
// uses-cert: stamp GOLD A5B0-FA04-775D-711A
async function submitted(save) {
  const page = await opened({
    "/api/wifi/scan": found(),
    "/api/wifi": save,
  });
  let prevented = false;
  // uses-cert: stamp GOLD BE0D-020F-CC55-1615
  const preventDefault = () => {
    prevented = true;
  };
  await page.elements.wifi.listeners.submit({ preventDefault });
  const { password, status } = page.elements;
  return { ...page, prevented, status: status.textContent,
    password: password.value };
}

// uses-cert: stamp GOLD 39AD-D4C4-DAD7-2AA9
test("submitting posts the network as JSON to /api/wifi", async () => {
  // uses-cert: stamp GOLD DFAD-C2AC-851B-6806
  const page = await submitted(async () => ({ ok: true }));
  const [url, request] = page.requests.at(-1);
  assert.deepStrictEqual([url, request.method,
    request.headers["Content-Type"], JSON.parse(request.body)],
  ["/api/wifi", "POST", "application/json",
    { ssid: "Casa", password: "segreta123" }]);
  assert.strictEqual(page.prevented, true);
  assert.strictEqual(page.status, page.words.saved);
  assert.match(page.status,
    /si collega senza riavvio; ricollega il telefono alla rete di casa/);
  assert.strictEqual(page.password, "");
});

// uses-cert: stamp GOLD 7912-8F74-C4A1-A92F
test("a refusal says why and keeps the password", async () => {
  const page = await submitted(refusal(0, "invalid_ssid"));
  assert.strictEqual(page.status, page.words.reasons.invalid_ssid);
  assert.strictEqual(page.password, "segreta123");
  const unknown = await submitted(refusal(0, "other"));
  assert.match(unknown.status, /Non salvato/);
});

// uses-cert: stamp GOLD E4DC-6D5B-3220-0907
test("a lost request says the radio does not answer", async () => {
  const page = await submitted(lost);
  assert.strictEqual(page.status, page.words.noAnswer);
});

// uses-cert: stamp GOLD 3D84-2FCF-D227-D512
test("the names of the networks are shown only as text", async () => {
  const name = "<img src=x>";
  const page = await opened({
    "/api/wifi/scan": found({ ssid: name, rssi_dbm: -1 }),
  });
  const button = page.elements.networks.children[0].children[0];
  assert.strictEqual(button.textContent, `${name} (-1 dBm)`);
  button.listeners.click();
  assert.strictEqual(page.elements.ssid.value, name);
  assert.strictEqual(page.elements.password.focused, true);
});

// uses-cert: stamp GOLD E5C9-ECD5-0E6A-BAB8
test("a busy radio is asked again for the networks", async () => {
  const answers = { "/api/wifi/scan": lost };
  const failed = await opened(answers);
  assert.strictEqual(failed.elements.status.textContent,
    failed.words.scanFailed);
  answers["/api/wifi/scan"] = refusal(failed.words.busyStatus);
  failed.elements.rescan.listeners.click();
  await settled();
  answers["/api/wifi/scan"] = found();
  failed.timers[0]();
  await settled();
  assert.strictEqual(failed.elements.status.textContent,
    failed.words.noNetworks);
});
