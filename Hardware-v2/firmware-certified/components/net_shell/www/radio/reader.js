// uses-cert: stamp-file GOLD 68BB-95E7-ACA6-4C9D
// Reads a value of the radio into the page's state. Health is the sign of
// life: a failed read of it means the radio is lost, so it becomes null.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // GETs of DR.readPaths, kept in a RadioState.
  DR.Reader = class Reader {
    // Reads through api into state.
    // uses-cert: stamp GOLD B1E1-D915-E50E-FC54
    constructor(api, state) {
      this.api = api;
      this.state = state;
    }

    // Reads one value and keeps it; resolves to the answer. Only health
    // is cleared by a failure: the other values keep the last good one.
    // uses-cert: stamp GOLD 51D8-89A0-90B5-91CC
    async refresh(name) {
      const answer = await this.api.get(DR.readPaths[name]);
      if (answer.ok) {
        this.state.set(name, answer.data);
      } else if (name === "health") {
        this.state.set(name, null);
      }
      return answer;
    }

    // Reads the values one after the other.
    // uses-cert: stamp GOLD 6C1D-2735-25B3-C5D8
    async refreshAll(names) {
      for (const name of names) {
        await this.refresh(name);
      }
    }
  };
}
