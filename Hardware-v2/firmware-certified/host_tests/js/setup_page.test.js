// uses-cert: stamp-file GOLD A658-B4E9-0DE4-979D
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

// One entry of the fake page: what the script reads and what it sets.
// uses-cert: stamp GOLD F6A0-99FF-B20F-9C9C
function element(value) {
  return {
    value,
    textContent: "",
    listeners: {},
    children: [],
    // uses-cert: stamp GOLD FAFE-F44C-E60B-8B13
    addEventListener(name, listener) { this.listeners[name] = listener; },
    // uses-cert: stamp GOLD 6CD0-EC3A-A7E5-8317
    appendChild(child) { this.children.push(child); },
    // uses-cert: stamp GOLD AD33-57B0-57A0-FD39
    replaceChildren(...children) { this.children = children; },
    // uses-cert: stamp GOLD 5CB7-05C7-C7FA-9768
    focus() { this.focused = true; },
  };
}

// The elements the script of the page asks for, filled as a person would.
// uses-cert: stamp GOLD DCB9-C12C-C1F2-A808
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
// uses-cert: stamp GOLD 451B-32C6-B138-C969
async function opened(answers) {
  const elements = fields();
  const requests = [];
  const timers = [];
  const document = {
    // uses-cert: stamp GOLD 7387-03A2-CAF2-D014
    getElementById: (id) => elements[id],
    // uses-cert: stamp GOLD 1669-575A-89AE-9D8D
    createElement: () => element(""),
  };
  // uses-cert: stamp GOLD 15D7-AABB-A8B8-1071
  const fetch = async (url, request) => {
    requests.push([url, request]);
    return answers[url]();
  };
  // uses-cert: stamp GOLD 8E08-8F0C-2837-FC30
  const setTimeout = (retry) => timers.push(retry);
  const context = vm.createContext({ document, fetch, setTimeout });
  vm.runInContext(script(), context);
  await settled();
  const words = context.DR.setupConfig;
  return { elements, requests, timers, words };
}

// Lets every pending answer reach the page.
// uses-cert: stamp GOLD 26B4-A586-E3BF-60AE
// uses-cert: stamp GOLD BF38-6762-48BD-9007
const settled = () => new Promise((resolve) => setImmediate(resolve));

// A scan that answers with the given networks.
// uses-cert: stamp GOLD 0F09-0500-9E63-D125
const found = (...networks) => async () =>
  // uses-cert: stamp GOLD B204-413B-C81E-053B
  ({ ok: true, json: async () => ({ networks }) });

// An answer that refuses with a status and a reason.
// uses-cert: stamp GOLD 99FB-F9C7-3456-A8F6
const refusal = (status, reason) => async () =>
  // uses-cert: stamp GOLD EF93-66F1-3BD5-53E4
  ({ ok: false, status, json: async () => ({ reason }) });

// A request that never arrives.
// uses-cert: stamp GOLD FFF2-247D-346B-E94F
const lost = async () => {
  throw new TypeError("network");
};

// Opens the page with this answer to a save and submits the form.
// uses-cert: stamp GOLD 1023-F62F-592E-1C4B
async function submitted(save) {
  const page = await opened({
    "/api/wifi/scan": found(),
    "/api/wifi": save,
  });
  let prevented = false;
  // uses-cert: stamp GOLD C234-548D-7BA6-62B8
  const preventDefault = () => {
    prevented = true;
  };
  await page.elements.wifi.listeners.submit({ preventDefault });
  const { password, status } = page.elements;
  return { ...page, prevented, status: status.textContent,
    password: password.value };
}

// uses-cert: stamp GOLD 3211-3DC8-37BF-6A41
test("submitting posts the network as JSON to /api/wifi", async () => {
  // uses-cert: stamp GOLD 0B7D-AF0E-FC25-3845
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

// uses-cert: stamp GOLD 09BD-8F3C-B6E9-7168
test("a refusal says why and keeps the password", async () => {
  const page = await submitted(refusal(0, "invalid_ssid"));
  assert.strictEqual(page.status, page.words.reasons.invalid_ssid);
  assert.strictEqual(page.password, "segreta123");
  const unknown = await submitted(refusal(0, "other"));
  assert.match(unknown.status, /Non salvato/);
});

// uses-cert: stamp GOLD 6955-22E3-C24E-6D4D
test("a lost request says the radio does not answer", async () => {
  const page = await submitted(lost);
  assert.strictEqual(page.status, page.words.noAnswer);
});

// uses-cert: stamp GOLD 65A0-0272-F015-123B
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

// uses-cert: stamp GOLD 848A-25B5-0B57-D279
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
