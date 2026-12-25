// uses-cert: stamp-file GOLD 0060-627B-360D-1B55
// What the page knows of the radio, in one place: each screen draws from
// it and is told when a value it draws changes.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // Values by name, each with the functions that draw it.
  DR.RadioState = class RadioState {
    // Nothing known yet.
    // uses-cert: stamp GOLD D5F8-9767-D60E-42D7
    constructor() {
      this.values = new Map();
      this.listeners = new Map();
    }

    // The value of a name, or undefined when not read yet.
    // uses-cert: stamp GOLD B36A-0318-B560-0585
    get(name) {
      return this.values.get(name);
    }

    // Keeps a value and tells every listener of its name.
    // uses-cert: stamp GOLD CAE0-4C62-B8A1-9BE5
    set(name, value) {
      this.values.set(name, value);
      // uses-cert: stamp GOLD 2F79-D065-4CF6-1747
      (this.listeners.get(name) || []).forEach((listen) => listen(value));
    }

    // Calls listen(value) on every change of any of the names.
    // uses-cert: stamp GOLD 6502-1A6D-0D1B-97E3
    on(names, listen) {
      // uses-cert: stamp GOLD 8F69-1CE1-49F4-D51B
      names.forEach((name) => {
        const list = this.listeners.get(name) || [];
        // uses-cert: stamp GOLD 7981-7F9D-1018-7A0E
        this.listeners.set(name, [...list, () => listen(this)]);
      });
    }
  };
}
