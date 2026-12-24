// uses-cert: stamp-file GOLD 3371-653B-075D-02BC
// The screen: what each button does. `win` is the browser's window.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD AB7B-1A7D-BE9F-78F1
  const browserDeps = (win) => ({
    // uses-cert: stamp GOLD AD4B-090F-749C-563B
    fetch: (url, options) => win.fetch(url, options),
    // uses-cert: stamp GOLD D776-E222-6F05-FED6
    // uses-cert: stamp GOLD E5FE-7E30-8298-C7AD
    sleep: (ms) => new Promise((done) => win.setTimeout(done, ms)),
    // uses-cert: stamp GOLD 2AC4-5580-988D-5E56
    now: () => win.Date.now(),
  });

  // Safari in private mode may refuse localStorage: then nothing is kept.
  // uses-cert: stamp GOLD E4C5-44A1-8417-5E2A
  function storageOf(win) {
    try {
      return win.localStorage;
    } catch (error) {
      return null;
    }
  }

  // Only secure pages have wakeLock: on the radio it is usually missing.
  // uses-cert: stamp GOLD B129-BB4C-BF87-4DA5
  async function keepAwake(win) {
    try {
      return await win.navigator.wakeLock.request("screen");
    } catch (error) {
      return null;
    }
  }

  class Page {
    // uses-cert: stamp GOLD 7364-E21E-9C97-18E2
    constructor(win) {
      this.win = win;
      this.view = new DR.View(win.document);
      this.flow = new DR.UpdateFlow({ ...browserDeps(win),
        storage: storageOf(win) });
      this.busy = false;
      // True from "Aggiorna" until the radio is back.
      this.away = false;
    }

    // One action at a time; an UpdateError becomes the status line.
    // uses-cert: stamp GOLD AD26-FC42-3352-B4ED
    async oneAtATime(action) {
      if (this.busy) {
        return;
      }
      this.busy = true;
      this.view.lock(true);
      try {
        await action.call(this);
      } catch (error) {
        this.view.say(error instanceof DR.UpdateError ? error.message :
          "Qualcosa è andato storto. Ricarica la pagina.");
      } finally {
        this.busy = false;
        this.view.lock(false);
        this.view.show("progress", false);
      }
    }

    // The first screen: the offer, the end of an update or its next step.
    // uses-cert: stamp GOLD 1667-DBE6-1BC7-8489
    async open() {
      this.view.say("Controllo se c'è una versione nuova…");
      const result = await this.flow.start(this.win.location);
      if (result.status === "redirect") {
        this.win.location.replace(result.url);
      } else if (result.status === "resumable") {
        // uses-cert: stamp GOLD B2CA-341D-7930-E63F
        await this.deliver((onStep, onProgress) =>
          this.flow.resumeAfterReload(onStep, onProgress));
      } else if (result.status === "updated") {
        this.view.result(result);
      } else {
        this.view.offer(result);
      }
    }

    // The one tap.
    // uses-cert: stamp GOLD DCB9-9B97-8D8D-45D6
    update() {
      // uses-cert: stamp GOLD 8A06-168E-DEE1-DAF3
      return this.deliver((onStep, onProgress) =>
        this.flow.update(onStep, onProgress));
    }

    // uses-cert: stamp GOLD 8989-8D6E-616A-EFCD
    save() {
      const link = this.win.document.createElement("a");
      const blob = new this.win.Blob([this.flow.image],
        { type: "application/octet-stream" });
      link.href = this.win.URL.createObjectURL(blob);
      link.download = this.flow.offer.manifest.url.split("/").pop();
      link.click();
    }

    // Runs the delivery with the screen kept on, then shows how it ended.
    // uses-cert: stamp GOLD 5787-FE07-00BC-FC8C
    async deliver(step) {
      this.away = true;
      const lock = await keepAwake(this.win);
      try {
        // uses-cert: stamp GOLD 326A-FF4E-E93C-7A60
        const result = await step((text) => this.view.working(text),
          // uses-cert: stamp GOLD 3D64-59E2-7103-3B24
          (done, total) => this.view.progressTo(done / total));
        this.away = !["updated", "failed"].includes(result.status);
        this.view.result(result);
      } finally {
        if (lock) {
          lock.release();
        }
      }
    }

    // "Continua", after the phone joined the radio's own network.
    // uses-cert: stamp GOLD 700D-BB22-C571-5FBE
    resume() {
      // uses-cert: stamp GOLD B3FF-FAB8-82C1-99B7
      return this.deliver((onStep) => this.flow.resume(onStep));
    }

    // Asks before leaving while the radio may be waiting for the file.
    // uses-cert: stamp GOLD 9B8A-8AD1-1312-3383
    guard(event) {
      if (this.away) {
        event.preventDefault();
      }
    }

    // uses-cert: stamp GOLD 8E87-E149-608C-26CE
    wire() {
      // uses-cert: stamp GOLD A3A2-AE1C-7057-51A7
      const on = (id, action) => this.view.at(id)
        .addEventListener("click", action);
      // uses-cert: stamp GOLD 548C-F08B-BA16-EA53
      on("save", () => this.save());
      // uses-cert: stamp GOLD 32AD-1286-DDC5-8C8F
      on("install", () => this.oneAtATime(this.update));
      // uses-cert: stamp GOLD 2FC5-1EBF-A98B-9541
      on("resume", () => this.oneAtATime(this.resume));
      this.win.addEventListener("beforeunload",
        // uses-cert: stamp GOLD B75A-360A-D603-AEF8
        (event) => this.guard(event));
      return this.oneAtATime(this.open);
    }
  }

  DR.Page = Page;
  if (globalThis.document) {
    new Page(globalThis).wire();
  }
}
