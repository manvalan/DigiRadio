// uses-cert: stamp-file GOLD 46C4-CA9A-40C9-4103
// SHA-256 (FIPS 180-4) in plain JavaScript: crypto.subtle does not exist on
// an http page.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});
  const sizes = DR.shaNumbers;

  // uses-cert: stamp GOLD BE82-1F86-6B24-CE6A
  const rotate = (x, n) => (x >>> n) | (x << (sizes.wordBits - n));

  // uses-cert: stamp GOLD FE57-3F41-3755-4437
  const small = (x, mix) =>
    rotate(x, mix.first) ^ rotate(x, mix.second) ^ (x >>> mix.shift);

  // uses-cert: stamp GOLD 4928-EDFD-3E24-974A
  const big = (x, mix) =>
    rotate(x, mix.first) ^ rotate(x, mix.second) ^ rotate(x, mix.third);

  // The big-endian word that starts at `at`.
  // uses-cert: stamp GOLD B96E-0743-E6A6-07D2
  const wordAt = (data, at) => new DataView(data.buffer,
    data.byteOffset + at, sizes.wordBytes).getInt32(0);

  // uses-cert: stamp GOLD 2F07-F5BF-4A23-5FF8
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
  // uses-cert: stamp GOLD BC50-95BA-20DA-E917
  function round([a, b, c, d, e, f, g, h], keyed) {
    const choose = (e & f) ^ (~e & g);
    const t1 = (h + big(e, DR.shaMix.big1) + choose + keyed) | 0;
    const majority = (a & b) ^ (a & c) ^ (b & c);
    const t2 = (big(a, DR.shaMix.big0) + majority) | 0;
    return [(t1 + t2) | 0, a, b, c, (d + t1) | 0, e, f, g];
  }

  // uses-cert: stamp GOLD 161B-88A9-B822-3F5E
  function compress(state, w) {
    let working = Array.from(state);
    for (let i = 0; i < sizes.rounds; i += 1) {
      working = round(working, (DR.shaRounds[i] + w[i]) | 0);
    }
    // uses-cert: stamp GOLD C0E3-E5F3-7DE0-3F05
    working.forEach((word, i) => {
      state[i] += word;
    });
  }

  // The padding that closes a message of `length` bytes, `held` of them
  // still waiting for a whole block.
  // uses-cert: stamp GOLD 9F24-E25D-9D39-D652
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
    // uses-cert: stamp GOLD 95B1-EDAD-07C0-17BC
    constructor() {
      this.state = new Int32Array(DR.shaInitial);
      this.words = new Int32Array(sizes.rounds);
      this.pending = new Uint8Array(sizes.blockBytes);
      this.held = 0;
      this.length = 0;
    }

    // uses-cert: stamp GOLD 5122-D6D2-6D19-53C7
    block(data, offset) {
      schedule(this.words, data, offset);
      compress(this.state, this.words);
    }

    // Takes any Uint8Array, of any length.
    // uses-cert: stamp GOLD 183E-AF93-3A8D-7207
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

    // uses-cert: stamp GOLD 4B59-2393-D939-8EA0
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
    // uses-cert: stamp GOLD 230E-2D9D-C0A9-B3CB
    hex() {
      this.update(padding(this.length, this.held));
      return DR.toHex(new Uint32Array(this.state.buffer),
        sizes.wordHexDigits);
    }
  }

  DR.Sha256 = Sha256;
  // uses-cert: stamp GOLD ADB8-FBC9-B147-EC20
  DR.sha256Hex = (data) => {
    const hash = new Sha256();
    hash.update(data);
    return hash.hex();
  };
}
