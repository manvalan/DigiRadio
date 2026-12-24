// uses-cert: stamp-file GOLD 3C30-6644-8B63-E7FE
// The update the phone started, kept in the localStorage of the radio's
// address. The radio writes nothing: a page opened again reads it to say
// how the update ended.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  class Attempt {
    // `storage` is the window's localStorage, or null when there is none.
    // uses-cert: stamp GOLD 01E8-D63A-1754-79D5
    constructor(storage, now) {
      this.storage = storage;
      this.now = now;
    }

    // Keeps the target version and the image that ran before it.
    // uses-cert: stamp GOLD CCD5-6D0A-179B-CB24
    save(target, running) {
      this.write(JSON.stringify({ target, from: running.version,
        fromSha: running.sha256, at: this.now() }));
    }

    // The record, or null when there is none or it is older than an hour.
    // uses-cert: stamp GOLD 8FE5-B17C-0D8D-8A9B
    load() {
      try {
        const record = JSON.parse(this.storage.getItem(
          DR.storage.attemptKey));
        const fresh = record && typeof record.target === "string" &&
          this.now() - record.at < DR.times.attemptMaxAgeMs;
        return fresh ? record : null;
      } catch (error) {
        return null;
      }
    }

    // uses-cert: stamp GOLD 1E03-46B0-E4A5-7C30
    clear() {
      try {
        this.storage.removeItem(DR.storage.attemptKey);
      } catch (error) {
        // A phone without storage keeps nothing to clear.
      }
    }

    // A phone in private mode may refuse: the update goes on without it.
    // uses-cert: stamp GOLD 33E8-41BA-CE8F-9D15
    write(text) {
      try {
        this.storage.setItem(DR.storage.attemptKey, text);
      } catch (error) {
        // Only the outcome after a reload is lost.
      }
    }
  }

  DR.Attempt = Attempt;
}
