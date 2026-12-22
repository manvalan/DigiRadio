// uses-cert: stamp-file GOLD 9CC3-35C7-7D56-FFF8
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
    // uses-cert: stamp GOLD E2D7-73A1-D804-DF82
    constructor(win) {
      this.win = win;
      this.view = new DR.View(win.document);
      this.flow = new DR.UpdateFlow(browserDeps(win));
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

    // uses-cert: stamp GOLD CB4B-663D-ECBB-91F3
    async open() {
      this.view.say("Controllo se c'è una versione nuova…");
      const result = await this.flow.start(this.win.location);
      if (result.status === "redirect") {
        this.win.location.replace(result.url);
        return;
      }
      this.view.offer(result);
    }

    // uses-cert: stamp GOLD 837B-9E21-1A59-AF78
    accept() {
      this.flow.accept();
      this.view.accepted();
    }

    // uses-cert: stamp GOLD 39E4-D269-3186-C51A
    async download() {
      this.view.say("Scarico l'aggiornamento…");
      this.view.show("progress");
      // uses-cert: stamp GOLD 1A8C-6C21-9C88-B72A
      await this.flow.download((done, total) => {
        this.view.at("progress").value = done / total;
      });
      this.view.downloaded(this.flow.offer.running.safe_ap ||
        DR.config.safeApPrefix, this.flow.imageDigest);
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

    // Runs a step of the delivery with the screen kept on.
    // uses-cert: stamp GOLD DC99-638E-7F6B-C432
    async deliver(step) {
      this.away = true;
      this.view.working();
      const lock = await keepAwake(this.win);
      try {
        const result = await step();
        this.away = result.status !== "updated";
        this.view.result(result);
      } finally {
        if (lock) {
          lock.release();
        }
      }
    }

    // uses-cert: stamp GOLD C9A9-5821-6358-55F6
    install() {
      // uses-cert: stamp GOLD 41FE-7AAB-F53B-760A
      return this.deliver(() => this.flow.install());
    }

    // uses-cert: stamp GOLD 636B-DE6A-0AB4-EFCA
    resume() {
      return this.deliver(
        // uses-cert: stamp GOLD F10A-7508-7D3E-3ED9
        // uses-cert: stamp GOLD 9DC7-EE07-FF4E-98B1
        () => this.flow.resume((text) => this.view.say(text)));
    }

    // Asks before leaving while the radio may be waiting for the file.
    // uses-cert: stamp GOLD 9B8A-8AD1-1312-3383
    guard(event) {
      if (this.away) {
        event.preventDefault();
      }
    }

    // uses-cert: stamp GOLD 04E5-DBEF-3F6F-BBC3
    wire() {
      // uses-cert: stamp GOLD A3A2-AE1C-7057-51A7
      const on = (id, action) => this.view.at(id)
        .addEventListener("click", action);
      // uses-cert: stamp GOLD FE1B-3788-453E-6DBF
      on("accept", () => this.accept());
      // uses-cert: stamp GOLD 548C-F08B-BA16-EA53
      on("save", () => this.save());
      // uses-cert: stamp GOLD B6F7-D881-F016-32E2
      ["download", "install", "resume"].forEach((name) =>
        // uses-cert: stamp GOLD DA5F-5C88-006B-6FCC
        on(name, () => this.oneAtATime(this[name])));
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
