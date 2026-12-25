// uses-cert: stamp-file GOLD FEC9-BDCE-43AA-DC49
// A fake radio behind one fetch, and a fake clock, for the radio page.
"use strict";

// A response with a JSON body.
// uses-cert: stamp GOLD 10AA-DB4B-0D0F-855F
const json = (value, status = 200) =>
  new Response(JSON.stringify(value), { status });

// A fetch that answers from a table of "METHOD path" -> function(body), and
// keeps every request it saw, with how many were open at once.
class FakeRadio {
  // uses-cert: stamp GOLD 6A0B-E8D7-7CF5-CEA3
  constructor(routes) {
    this.routes = routes;
    this.seen = [];
    this.open = 0;
    this.mostOpen = 0;
    // uses-cert: stamp GOLD 34B6-F069-6C8F-8537
    this.fetch = (url, options) => this.answer(url, options);
  }

  // uses-cert: stamp GOLD A7CE-FC37-840D-2020
  async answer(url, options) {
    this.open += 1;
    this.mostOpen = Math.max(this.mostOpen, this.open);
    const key = `${options.method} ${url}`;
    const body = options.body === undefined ? undefined :
      JSON.parse(options.body);
    this.seen.push({ key, body });
    try {
      // uses-cert: stamp GOLD A401-D84C-A971-ABE4
      await new Promise((resolve) => setImmediate(resolve));
      const route = this.routes[key];
      return route ? route(body) : json({ status: "error",
        reason: "not_found" }, 404);
    } finally {
      this.open -= 1;
    }
  }
}

// Timers that only fire when the test says so.
class FakeClock {
  // uses-cert: stamp GOLD 242B-94E4-E1CC-2AA2
  constructor() {
    this.timers = new Map();
    this.next = 1;
  }

  // uses-cert: stamp GOLD 508F-8079-AE5A-8AC9
  setTimeout(callback, delayMs) {
    const id = this.next;
    this.next += 1;
    this.timers.set(id, { callback, delayMs });
    return id;
  }

  // uses-cert: stamp GOLD B49D-02A5-2737-F412
  clearTimeout(id) {
    this.timers.delete(id);
  }

  // Fires every timer set so far, once.
  // uses-cert: stamp GOLD 03E5-B8B4-F636-FBF3
  async fireAll() {
    const due = [...this.timers.values()];
    this.timers.clear();
    // uses-cert: stamp GOLD 28E2-BA5B-7C07-6F8D
    await Promise.all(due.map(({ callback }) => callback()));
  }
}

module.exports = { json, FakeRadio, FakeClock };
