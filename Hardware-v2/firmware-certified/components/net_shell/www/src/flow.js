// uses-cert: stamp-file GOLD 6C0C-5C46-E900-1779
// The steps of an update, without the screen. Every dependency is given to
// the constructor: fetch, sleep(ms) and now().
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const ipv4 = /^\d{1,3}(\.\d{1,3}){3}$/;

  // uses-cert: stamp GOLD 0DE3-498D-C23B-0AB5
  const isAddress = (host) => ipv4.test(host) || host.startsWith("[");

  // Why the announced version is not installed, or null when it is newer.
  // uses-cert: stamp GOLD 6CDC-F567-FB9C-6224
  function reasonToStop(manifest, running) {
    const order = DR.compareVersions(manifest.version, running.version);
    if (order === null) {
      return "Versione non riconosciuta: non aggiorno.";
    }
    if (manifest.sha256 === String(running.sha256).toLowerCase() ||
        order === 0) {
      return `La radio è già aggiornata (versione ${running.version}).`;
    }
    return order < 0 ? "La versione sul sito è più vecchia di quella " +
      "installata: non la installo." : null;
  }

  class UpdateFlow {
    // uses-cert: stamp GOLD C0FD-1541-E6A0-A17C
    constructor({ fetch: fetchImpl, sleep, now }) {
      this.site = new DR.Site(fetchImpl);
      this.radio = new DR.Radio(fetchImpl);
      this.delivery = new DR.Delivery(this.radio, { sleep, now });
      this.offer = null;
      this.image = null;
    }

    // { status: "redirect", url }, { status: "stop", message, ... } or
    // { status: "available", running, manifest }.
    // uses-cert: stamp GOLD D1BE-1D17-8B6B-0A84
    async start({ hostname, port }) {
      const state = await this.radio.probe();
      if (state.kind !== "production") {
        throw new DR.UpdateError(DR.silentRadio);
      }
      const running = state.info;
      if (!isAddress(hostname) && isAddress(String(running.ip))) {
        const at = running.ip + (port ? `:${port}` : "");
        return { status: "redirect", url: `http://${at}/update` };
      }
      return this.consider(running, await this.site.manifest());
    }

    // uses-cert: stamp GOLD B2BC-4F74-AF94-C25E
    consider(running, manifest) {
      const message = reasonToStop(manifest, running);
      this.offer = message ? null : { running, manifest };
      return message ? { status: "stop", message, running, manifest } :
        { status: "available", running, manifest };
    }

    // Keeps the image only when every check passes.
    // uses-cert: stamp GOLD C833-DF4C-434A-94B4
    // uses-cert: stamp GOLD 2044-B761-E9A1-8830
    async download(onProgress = () => {}) {
      if (!this.offer) {
        throw new DR.UpdateError("Non c'è nulla da scaricare.");
      }
      const { manifest, running } = this.offer;
      const bytes = await this.site.image(manifest, onProgress);
      DR.checkImage(bytes, manifest, running);
      this.image = bytes;
      return bytes;
    }

    // Also the retry: it first looks at where the radio is.
    // uses-cert: stamp GOLD F3A4-5DCB-469F-822D
    // uses-cert: stamp GOLD A1E9-9DD2-0B6F-635D
    async install(onStep = () => {}) {
      if (!this.image) {
        throw new DR.UpdateError("Prima scarica l'aggiornamento.");
      }
      return this.delivery.carry(
        { version: this.offer.manifest.version, image: this.image }, onStep);
    }
  }

  DR.UpdateFlow = UpdateFlow;
}
