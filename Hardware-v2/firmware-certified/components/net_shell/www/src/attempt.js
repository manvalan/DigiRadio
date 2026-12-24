// uses-cert: stamp-file GOLD 7AF0-EF0E-2F34-F106
// The update the phone started, kept in the localStorage of the radio's
// address. The radio writes nothing: a page opened again reads it to say
// how the update ended.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  class Attempt {
    // `storage` is the window's localStorage, or null when there is none.
    // uses-cert: stamp GOLD 7B7A-02FF-2878-89E7
    constructor(storage, now) {
      this.storage = storage;
      this.now = now;
    }

    // Keeps the target version and the image that ran before it.
    // uses-cert: stamp GOLD 3E08-3B96-C82B-7236
    save(target, running) {
      this.write(JSON.stringify({ target, from: running.version,
        fromSha: running.sha256, at: this.now() }));
    }

    // The record, or null when there is none or it is older than an hour.
    // uses-cert: stamp GOLD 1D9C-9041-83CF-1705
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

    // uses-cert: stamp GOLD 308B-811D-AFB4-46F5
    clear() {
      try {
        this.storage.removeItem(DR.storage.attemptKey);
      } catch (error) {
        // A phone without storage keeps nothing to clear.
      }
    }

    // A phone in private mode may refuse: the update goes on without it.
    // uses-cert: stamp GOLD A4C9-62FE-7F80-D0E0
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
