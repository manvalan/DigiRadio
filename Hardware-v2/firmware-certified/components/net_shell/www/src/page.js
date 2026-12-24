// uses-cert: stamp-file GOLD 1A0A-933F-D4BB-229B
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
    // uses-cert: stamp GOLD A6CF-C123-93C7-C706
    constructor(win) {
      this.win = win;
      this.view = new DR.View(win.document);
      this.flow = new DR.UpdateFlow({ ...browserDeps(win),
        storage: storageOf(win) });
      this.busy = false;
      // True while the radio is in the safe image, which does not serve
      // this page: closing it then leaves the radio there.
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
    // uses-cert: stamp GOLD 2761-23F3-96E4-0448
    async open() {
      this.view.say("Controllo se c'è una versione nuova…");
      const result = await this.flow.start(this.win.location);
      if (result.status === "redirect") {
        this.win.location.replace(result.url);
      } else if (result.status === "resumable") {
        this.leave();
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
    // uses-cert: stamp GOLD 5ECC-AD3A-4D5C-76FB
    update() {
      // uses-cert: stamp GOLD 9E63-1427-1F45-154F
      return this.deliver((onStep, onProgress) =>
        // uses-cert: stamp GOLD 6950-B321-676D-A1B1
        this.flow.update(onStep, onProgress, () => this.leave()));
    }

    // The radio has left for the safe image.
    // uses-cert: stamp GOLD E2F3-7456-CBD2-886F
    leave() {
      this.away = true;
      this.view.away();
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
    // uses-cert: stamp GOLD 06EE-150D-FC8B-C5DA
    async deliver(step) {
      const lock = await keepAwake(this.win);
      try {
        // uses-cert: stamp GOLD F53D-43DB-5580-B0FD
        const result = await step((text) => this.view.working(text),
          // uses-cert: stamp GOLD 69D5-3CFA-C4BF-300F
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
    // uses-cert: stamp GOLD EC1C-E274-066C-C5D0
    resume() {
      this.leave();
      // uses-cert: stamp GOLD DE68-421F-1D27-B76B
      return this.deliver((onStep) => this.flow.resume(onStep));
    }

    // Asks before leaving while the radio may be waiting for the file.
    // uses-cert: stamp GOLD FC0F-5880-30C8-6485
    guard(event) {
      if (this.away) {
        event.preventDefault();
        event.returnValue = "";
      }
    }

    // uses-cert: stamp GOLD 8E87-E149-608C-26CE
    wire() {
      // uses-cert: stamp GOLD A3A2-AE1C-7057-51A7
      const on = (id, action) => this.view.at(id)
        .addEventListener("click", action);
      // uses-cert: stamp GOLD 005F-9F15-CE25-1744
      on("save", () => this.save());
      // uses-cert: stamp GOLD 830F-FAC8-C2AC-CF87
      on("install", () => this.oneAtATime(this.update));
      // uses-cert: stamp GOLD B288-AB50-973D-C913
      on("resume", () => this.oneAtATime(this.resume));
      this.win.addEventListener("beforeunload",
        // uses-cert: stamp GOLD DB58-FA57-B454-BE23
        (event) => this.guard(event));
      return this.oneAtATime(this.open);
    }
  }

  DR.Page = Page;
  if (globalThis.document) {
    new Page(globalThis).wire();
  }
}
