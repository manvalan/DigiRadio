// uses-cert: stamp-file GOLD F5A7-BFB5-AD14-F0AB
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

  // The radio's origin on the home network, "" when it has no address.
  // uses-cert: stamp GOLD E138-FC98-1A01-3372
  function homeOrigin(running, port) {
    const address = String(running.ip);
    const suffix = port ? `:${port}` : "";
    return isAddress(address) ? `http://${address}${suffix}` : "";
  }

  // What to say when there is nothing to install.
  // uses-cert: stamp GOLD 070B-F353-0800-1465
  function stopMessage(reason, manifest, running) {
    const onTrial = running.trial && manifest.version === running.version;
    return onTrial ? `${reason} ${DR.messages.trialText(running)}` : reason;
  }

  class UpdateFlow {
    // uses-cert: stamp GOLD 80EB-AC82-536A-FCA7
    constructor({ fetch: fetchImpl, sleep, now }) {
      this.site = new DR.Site(fetchImpl);
      this.delivery = new DR.Delivery(fetchImpl, { sleep, now });
      this.port = "";
      this.offer = null;
      this.accepted = false;
      this.image = null;
      this.release = null;
    }

    // { status: "redirect", url }, { status: "stop", message, ... } or
    // { status: "available", running, manifest }.
    // uses-cert: stamp GOLD 05F9-40D6-2072-2CB9
    async start({ hostname, port }) {
      const running = await this.delivery.radio.version();
      if (!running) {
        throw new DR.UpdateError(DR.messages.silentRadio);
      }
      this.port = port;
      const origin = homeOrigin(running, port);
      if (!isAddress(hostname) && origin) {
        return { status: "redirect", url: `${origin}/update` };
      }
      return this.consider(running, await this.site.manifest());
    }

    // uses-cert: stamp GOLD 92C0-16A9-D6BF-56D5
    consider(running, manifest) {
      const reason = reasonToStop(manifest, running);
      this.offer = reason ? null : { running, manifest };
      return reason ? { status: "stop", running, manifest,
        message: stopMessage(reason, manifest, running) } :
        { status: "available", running, manifest };
    }

    // The person's yes to the trial hour and the change of network.
    // uses-cert: stamp GOLD 7043-3047-0D97-1C6E
    accept() {
      this.accepted = true;
    }

    // Keeps the image only when every check passes.
    // uses-cert: stamp GOLD D186-6CAE-EBD8-6B24
    // uses-cert: stamp GOLD 2044-B761-E9A1-8830
    async download(onProgress = () => {}) {
      if (!this.offer || !this.accepted) {
        throw new DR.UpdateError("Non c'è nulla da scaricare.");
      }
      const { manifest, running } = this.offer;
      const bytes = await this.site.image(manifest, onProgress);
      DR.checkImage(bytes, manifest, running);
      this.image = bytes;
      return bytes;
    }

    // Sends the radio to the safe image: see Delivery.leave.
    // uses-cert: stamp GOLD BD30-89ED-22CD-785C
    async install() {
      if (!this.image) {
        throw new DR.UpdateError("Prima scarica l'aggiornamento.");
      }
      const { manifest, running } = this.offer;
      this.release = {
        version: manifest.version,
        image: this.image,
        network: running.safe_ap || DR.config.safeApPrefix,
        origin: homeOrigin(running, this.port),
      };
      return this.delivery.leave(this.release);
    }

    // The person's "Continua", on the radio's network.
    // uses-cert: stamp GOLD 4169-2489-7C5E-1E66
    // uses-cert: stamp GOLD 4C16-4C66-2050-E835
    async resume(onStep = () => {}) {
      if (!this.release) {
        throw new DR.UpdateError("Prima scarica l'aggiornamento.");
      }
      return this.delivery.carry(this.release, onStep);
    }
  }

  DR.UpdateFlow = UpdateFlow;
}
