// uses-cert: stamp-file GOLD 0942-994F-483C-D11E
// The screen: what each button does. `win` is the browser's window.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD B098-3A0F-CF71-7839
  const browserDeps = (win) => ({
    // uses-cert: stamp GOLD D399-6729-D70B-3F75
    fetch: (url, options) => win.fetch(url, options),
    // uses-cert: stamp GOLD 5E06-7257-0961-5403
    // uses-cert: stamp GOLD B21B-5587-D7CA-9F5C
    sleep: (ms) => new Promise((done) => win.setTimeout(done, ms)),
    // uses-cert: stamp GOLD 2A0B-3FAB-B94A-9AEF
    now: () => win.Date.now(),
  });

  // Safari in private mode may refuse localStorage: then nothing is kept.
  // uses-cert: stamp GOLD 0F77-42C9-8B1F-9034
  function storageOf(win) {
    try {
      return win.localStorage;
    } catch (error) {
      return null;
    }
  }

  // Only secure pages have wakeLock: on the radio it is usually missing.
  // uses-cert: stamp GOLD 1A0C-558A-8EF2-3B17
  async function keepAwake(win) {
    try {
      return await win.navigator.wakeLock.request("screen");
    } catch (error) {
      return null;
    }
  }

  class Page {
    // uses-cert: stamp GOLD 5D10-CA09-020E-6217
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
    // uses-cert: stamp GOLD EC52-EC01-E4A3-7808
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
    // uses-cert: stamp GOLD 4E0E-7C0E-3428-43CF
    async open() {
      this.view.say("Controllo se c'è una versione nuova…");
      const result = await this.flow.start(this.win.location);
      if (result.status === "redirect") {
        this.win.location.replace(result.url);
      } else if (result.status === "resumable") {
        this.leave();
        // uses-cert: stamp GOLD 95E0-6C96-64CF-F094
        await this.deliver((onStep, onProgress) =>
          this.flow.resumeAfterReload(onStep, onProgress));
      } else if (result.status === "updated") {
        this.view.result(result);
      } else {
        this.view.offer(result);
      }
    }

    // The one tap.
    // uses-cert: stamp GOLD 1BA4-C645-7733-9293
    update() {
      // uses-cert: stamp GOLD BCDA-6FC1-CBEB-5567
      return this.deliver((onStep, onProgress) =>
        // uses-cert: stamp GOLD AEB6-DD8D-67EC-CC44
        this.flow.update(onStep, onProgress, () => this.leave()));
    }

    // The radio has left for the safe image.
    // uses-cert: stamp GOLD 60EE-84F1-A70F-A4D0
    leave() {
      this.away = true;
      this.view.away();
    }

    // uses-cert: stamp GOLD ADBB-010E-74D4-1514
    save() {
      const link = this.win.document.createElement("a");
      const blob = new this.win.Blob([this.flow.image],
        { type: "application/octet-stream" });
      link.href = this.win.URL.createObjectURL(blob);
      link.download = this.flow.offer.manifest.url.split("/").pop();
      link.click();
    }

    // Runs the delivery with the screen kept on, then shows how it ended.
    // uses-cert: stamp GOLD A6DC-F279-A9BC-2E4A
    async deliver(step) {
      const lock = await keepAwake(this.win);
      try {
        // uses-cert: stamp GOLD 330F-8B25-9F70-C477
        const result = await step((text) => this.view.working(text),
          // uses-cert: stamp GOLD 4480-C53A-5111-41E6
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
    // uses-cert: stamp GOLD C624-04D4-BE57-946F
    resume() {
      this.leave();
      // uses-cert: stamp GOLD 4D1B-39CC-4269-B581
      return this.deliver((onStep) => this.flow.resume(onStep));
    }

    // Asks before leaving while the radio may be waiting for the file.
    // uses-cert: stamp GOLD 206F-C8B8-EADF-B2ED
    guard(event) {
      if (this.away) {
        event.preventDefault();
        event.returnValue = "";
      }
    }

    // uses-cert: stamp GOLD 991D-946E-24B5-3257
    wire() {
      // uses-cert: stamp GOLD 22E6-D365-8C04-39EA
      const on = (id, action) => this.view.at(id)
        .addEventListener("click", action);
      // uses-cert: stamp GOLD A43E-0661-4487-6A3F
      on("save", () => this.save());
      // uses-cert: stamp GOLD EF8D-1F8F-4684-CF72
      on("install", () => this.oneAtATime(this.update));
      // uses-cert: stamp GOLD 7654-55EA-A575-610B
      on("resume", () => this.oneAtATime(this.resume));
      this.win.addEventListener("beforeunload",
        // uses-cert: stamp GOLD 47EB-3261-CC63-C663
        (event) => this.guard(event));
      return this.oneAtATime(this.open);
    }
  }

  DR.Page = Page;
  if (globalThis.document) {
    new Page(globalThis).wire();
  }
}
