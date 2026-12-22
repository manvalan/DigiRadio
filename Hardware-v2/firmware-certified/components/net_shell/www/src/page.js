// uses-cert: stamp-file GOLD DC53-293E-D30D-49BE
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
    // uses-cert: stamp GOLD 4781-68B8-53C2-E7EB
    constructor(win) {
      this.win = win;
      this.view = new DR.View(win.document);
      this.flow = new DR.UpdateFlow(browserDeps(win));
      this.busy = false;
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

    // uses-cert: stamp GOLD D75B-DBBD-7BAC-1844
    async download() {
      this.view.say("Scarico l'aggiornamento…");
      this.view.show("progress");
      // uses-cert: stamp GOLD 1A8C-6C21-9C88-B72A
      await this.flow.download((done, total) => {
        this.view.at("progress").value = done / total;
      });
      this.view.downloaded(this.flow.offer.running.ip);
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

    // uses-cert: stamp GOLD 43F1-5771-28CB-E616
    async install() {
      this.view.installing();
      const lock = await keepAwake(this.win);
      let result = { retry: true };
      try {
        // uses-cert: stamp GOLD 4BA4-B9AB-52B4-453D
        result = await this.flow.install((text) => this.view.say(text));
        this.view.say(result.message);
      } finally {
        if (lock) {
          lock.release();
        }
        this.view.installed(result);
      }
    }

    // Asks before leaving while the radio may be waiting for the file.
    // uses-cert: stamp GOLD D477-2A0E-A630-A86B
    guard(event) {
      if (this.busy && this.flow.image) {
        event.preventDefault();
      }
    }

    // uses-cert: stamp GOLD 0730-2825-BBBD-8123
    wire() {
      // uses-cert: stamp GOLD A3A2-AE1C-7057-51A7
      const on = (id, action) => this.view.at(id)
        .addEventListener("click", action);
      // uses-cert: stamp GOLD 8C60-0E44-E215-E8EB
      on("download", () => this.oneAtATime(this.download));
      // uses-cert: stamp GOLD 7961-9261-7206-DABF
      on("save", () => this.save());
      // uses-cert: stamp GOLD 4065-2ACE-8AFD-9C06
      on("install", () => this.oneAtATime(this.install));
      this.win.addEventListener("beforeunload",
        // uses-cert: stamp GOLD FB4A-FACB-D910-C918
        (event) => this.guard(event));
      return this.oneAtATime(this.open);
    }
  }

  DR.Page = Page;
  if (globalThis.document) {
    new Page(globalThis).wire();
  }
}
