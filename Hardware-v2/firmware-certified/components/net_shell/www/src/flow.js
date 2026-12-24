// uses-cert: stamp-file GOLD 75B6-E352-CC3C-42EC
// The steps of an update, without the screen. Every dependency is given to
// the constructor: fetch, sleep(ms) and now().
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const ipv4 = /^\d{1,3}(\.\d{1,3}){3}$/;

  // uses-cert: stamp GOLD 0DE3-498D-C23B-0AB5
  const isAddress = (host) => ipv4.test(host) || host.startsWith("[");

  // Why the announced version is not installed, or null when it is newer.
  // uses-cert: stamp GOLD ED27-CF26-5A25-C90A
  function reasonToStop(manifest, running) {
    const order = DR.compareVersions(manifest.version, running.version);
    if (order === null) {
      return "Versione non riconosciuta: non aggiorno.";
    }
    if (order === 0) {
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
  // uses-cert: stamp GOLD 51AE-43B9-81B6-8808
  function stopMessage(reason, manifest, running) {
    const onTrial = running.trial && manifest.version === running.version &&
      reason !== DR.messages.noRecovery;
    return onTrial ? `${reason} ${DR.messages.trialText(running)}` : reason;
  }

  class UpdateFlow {
    // uses-cert: stamp GOLD 0730-9FCE-EA82-674A
    constructor({ fetch: fetchImpl, sleep, now, storage = null }) {
      this.site = new DR.Site(fetchImpl);
      this.delivery = new DR.Delivery(fetchImpl, { sleep, now });
      this.attempt = new DR.Attempt(storage, now);
      this.port = "";
      this.offer = null;
      this.accepted = false;
      this.image = null;
      this.imageDigest = null;
      this.release = null;
    }

    // { status: "redirect", url }, { status: "stop", message, ... },
    // { status: "updated", message } after an update this phone started,
    // { status: "resumable" } while it is still in the safe image, or
    // { status: "available", running, manifest, note }.
    // uses-cert: stamp GOLD 2913-BA3A-C616-703D
    async start({ hostname, port }) {
      const answer = await this.delivery.radio.probe();
      if (answer.kind !== "production") {
        return this.whileAway(answer);
      }
      const running = answer.info;
      this.port = port;
      const origin = homeOrigin(running, port);
      if (!isAddress(hostname) && origin) {
        return { status: "redirect", url: `${origin}/update` };
      }
      return this.settle(running) || this.judge(running);
    }

    // A radio that is not in production now: an update this phone started
    // goes on while it is in the safe image; anything else is silence.
    // uses-cert: stamp GOLD A53B-1175-0E62-D36A
    whileAway(answer) {
      this.pending = this.attempt.load();
      if (answer.kind === "safe" && this.pending) {
        return { status: "resumable" };
      }
      throw new DR.UpdateError(DR.messages.silentRadio);
    }

    // The end of an update this phone started: the final screen when the
    // radio runs its version, else null with a note when it runs the one
    // from before. The record goes once nothing is left to say.
    // uses-cert: stamp GOLD 53B9-F4AB-4433-70DC
    settle(running) {
      const record = this.attempt.load();
      if (record && running.version === record.target) {
        if (!running.trial) {
          this.attempt.clear();
        }
        return DR.messages.updated(running);
      }
      if (record) {
        this.attempt.clear();
        this.note = running.version === record.from ?
          DR.messages.notApplied(running) : null;
      }
      return null;
    }

    // Without a recovery image nothing is installed, whatever the site has.
    // uses-cert: stamp GOLD 8E60-8AEF-69B1-E2A5
    async judge(running) {
      const manifest = await this.site.manifest();
      const held = await this.delivery.radio.recoveryMissing();
      const reason = held ? DR.messages.noRecovery :
        reasonToStop(manifest, running);
      return this.consider(running, manifest, reason);
    }

    // uses-cert: stamp GOLD ED69-522C-D44D-E6AC
    consider(running, manifest, reason) {
      this.offer = reason ? null : { running, manifest };
      return reason ? { status: "stop", running, manifest,
        message: stopMessage(reason, manifest, running) } :
        { status: "available", running, manifest, note: this.note };
    }

    // The person's tap on "Aggiorna".
    // uses-cert: stamp GOLD 7043-3047-0D97-1C6E
    accept() {
      this.accepted = true;
    }

    // Keeps the image only when every check passes.
    // uses-cert: stamp GOLD 103D-C5A0-18A1-2489
    // uses-cert: stamp GOLD 2044-B761-E9A1-8830
    async download(onProgress = () => {}) {
      if (!this.offer || !this.accepted) {
        throw new DR.UpdateError("Non c'è nulla da scaricare.");
      }
      const { manifest, running } = this.offer;
      const bytes = await this.site.image(manifest, onProgress);
      this.imageDigest = DR.checkImage(bytes, manifest, running);
      this.image = bytes;
      return bytes;
    }

    // The one tap: download and check, then the radio goes to the safe
    // image and comes back with the new version. onStep(text) says each
    // phase, onProgress(done, total) the download, onAway() the moment
    // the radio leaves for the safe image.
    // uses-cert: stamp GOLD A14B-CD47-0DDA-5DD9
    // uses-cert: stamp GOLD 7C86-0F8B-05FD-3754
    async update(onStep, onProgress, onAway = () => {}) {
      this.accept();
      onStep(DR.messages.downloading);
      await this.download(onProgress);
      this.release = this.releaseOf(this.offer);
      const { running } = this.offer;
      return this.delivery.run(this.release, { onStep,
        // uses-cert: stamp GOLD BE88-7B9A-2712-E894
        onLeave: () => {
          this.attempt.save(this.release.version, running);
          onAway();
        } });
    }

    // What the delivery needs of the offer and the checked image.
    // uses-cert: stamp GOLD 976E-EB48-576E-E3FC
    releaseOf({ manifest, running }) {
      return { version: manifest.version, image: this.image,
        network: running.safe_ap || DR.config.safeApPrefix,
        origin: homeOrigin(running, this.port) };
    }

    // The page opened again while the radio waits in the safe image: the
    // release is downloaded and checked again, then handed over.
    // uses-cert: stamp GOLD 7859-471A-AE71-B904
    async resumeAfterReload(onStep, onProgress) {
      onStep(DR.messages.resuming);
      const record = this.pending;
      const manifest = await this.site.manifest();
      if (manifest.version !== record.target) {
        throw new DR.UpdateError(DR.messages.silentRadio);
      }
      this.offer = { manifest,
        running: { version: record.from, sha256: record.fromSha } };
      this.accept();
      await this.download(onProgress);
      this.release = this.releaseOf(this.offer);
      return this.delivery.handOver(this.release, onStep);
    }

    // The person's "Continua", on the radio's network.
    // uses-cert: stamp GOLD 4169-2489-7C5E-1E66
    // uses-cert: stamp GOLD 6161-5D37-A6B9-6822
    async resume(onStep = () => {}) {
      if (!this.release) {
        throw new DR.UpdateError("Prima scarica l'aggiornamento.");
      }
      return this.delivery.carry(this.release, onStep);
    }
  }

  DR.UpdateFlow = UpdateFlow;
}
