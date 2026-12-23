// uses-cert: stamp-file GOLD B236-2733-55B0-025C
// SHA-256 (FIPS 180-4) in plain JavaScript: crypto.subtle does not exist on
// an http page.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});
  const sizes = DR.shaNumbers;

  // uses-cert: stamp GOLD 72FC-912A-A4F4-116A
  const rotate = (x, n) => (x >>> n) | (x << (sizes.wordBits - n));

  // uses-cert: stamp GOLD EE6D-8A5E-30B4-587B
  const small = (x, mix) =>
    rotate(x, mix.first) ^ rotate(x, mix.second) ^ (x >>> mix.shift);

  // uses-cert: stamp GOLD 6CB6-DE00-1BD1-F3DD
  const big = (x, mix) =>
    rotate(x, mix.first) ^ rotate(x, mix.second) ^ rotate(x, mix.third);

  // The big-endian word that starts at `at`.
  // uses-cert: stamp GOLD FB9B-2439-1C4D-D8C4
  const wordAt = (data, at) => new DataView(data.buffer,
    data.byteOffset + at, sizes.wordBytes).getInt32(0);

  // uses-cert: stamp GOLD 2BD1-0DEA-D6F9-F544
  function schedule(w, data, offset) {
    const back = DR.shaLookback;
    for (let i = 0; i < sizes.inputWords; i += 1) {
      w[i] = wordAt(data, offset + i * sizes.wordBytes);
    }
    for (let i = sizes.inputWords; i < sizes.rounds; i += 1) {
      const s0 = small(w[i - back.early], DR.shaMix.small0);
      const s1 = small(w[i - back.near], DR.shaMix.small1);
      w[i] = (w[i - back.far] + s0 + w[i - back.middle] + s1) | 0;
    }
  }

  // One round: the eight working variables, with `keyed` = K[i] + W[i].
  // uses-cert: stamp GOLD 224F-80CD-4342-81EC
  function round([a, b, c, d, e, f, g, h], keyed) {
    const choose = (e & f) ^ (~e & g);
    const t1 = (h + big(e, DR.shaMix.big1) + choose + keyed) | 0;
    const majority = (a & b) ^ (a & c) ^ (b & c);
    const t2 = (big(a, DR.shaMix.big0) + majority) | 0;
    return [(t1 + t2) | 0, a, b, c, (d + t1) | 0, e, f, g];
  }

  // uses-cert: stamp GOLD A4DD-EB24-E903-E031
  function compress(state, w) {
    let working = Array.from(state);
    for (let i = 0; i < sizes.rounds; i += 1) {
      working = round(working, (DR.shaRounds[i] + w[i]) | 0);
    }
    // uses-cert: stamp GOLD 863D-00C8-646A-18F0
    working.forEach((word, i) => {
      state[i] += word;
    });
  }

  // The padding that closes a message of `length` bytes, `held` of them
  // still waiting for a whole block.
  // uses-cert: stamp GOLD 82DC-2E97-7215-F44D
  function padding(length, held) {
    const spare = sizes.blockBytes - sizes.lengthBytes;
    const blocks = held < spare ? 1 : 2;
    const tail = new Uint8Array(blocks * sizes.blockBytes - held);
    tail[0] = sizes.padMarker;
    const bits = length * sizes.byteBits;
    const view = new DataView(tail.buffer);
    const at = tail.length - sizes.lengthBytes;
    view.setUint32(at, Math.floor(bits / sizes.wordRange));
    view.setUint32(at + sizes.wordBytes, bits >>> 0);
    return tail;
  }

  class Sha256 {
    // uses-cert: stamp GOLD 8EDE-4D10-58D5-8728
    constructor() {
      this.state = new Int32Array(DR.shaInitial);
      this.words = new Int32Array(sizes.rounds);
      this.pending = new Uint8Array(sizes.blockBytes);
      this.held = 0;
      this.length = 0;
    }

    // uses-cert: stamp GOLD 2897-8568-822E-594B
    block(data, offset) {
      schedule(this.words, data, offset);
      compress(this.state, this.words);
    }

    // Takes any Uint8Array, of any length.
    // uses-cert: stamp GOLD 5C98-65A3-90BF-B6BA
    update(data) {
      this.length += data.length;
      let offset = this.held > 0 ? this.fill(data) : 0;
      for (; offset + sizes.blockBytes <= data.length;
        offset += sizes.blockBytes) {
        this.block(data, offset);
      }
      if (offset < data.length) {
        this.pending.set(data.subarray(offset), 0);
        this.held = data.length - offset;
      }
    }

    // uses-cert: stamp GOLD F016-9FE1-2FF4-FC20
    fill(data) {
      const taken = Math.min(sizes.blockBytes - this.held, data.length);
      this.pending.set(data.subarray(0, taken), this.held);
      this.held += taken;
      if (this.held === sizes.blockBytes) {
        this.block(this.pending, 0);
        this.held = 0;
      }
      return taken;
    }

    // Closes the hash: call it once.
    // uses-cert: stamp GOLD 3111-0F61-0DB5-596F
    hex() {
      this.update(padding(this.length, this.held));
      return DR.toHex(new Uint32Array(this.state.buffer),
        sizes.wordHexDigits);
    }
  }

  DR.Sha256 = Sha256;
  // uses-cert: stamp GOLD 237F-C813-B71D-1ADA
  DR.sha256Hex = (data) => {
    const hash = new Sha256();
    hash.update(data);
    return hash.hex();
  };
}
