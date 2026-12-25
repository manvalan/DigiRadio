// uses-cert: stamp-file GOLD 1A3B-D1EE-6CD7-A449
// The steps of an update, without the screen. Every dependency is given to
// the constructor: fetch, sleep(ms) and now().
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const ipv4 = /^\d{1,3}(\.\d{1,3}){3}$/;

  // uses-cert: stamp GOLD CA9D-A8A6-FF8E-E491
  const isAddress = (host) => ipv4.test(host) || host.startsWith("[");

  // Why a radio in this state of its recovery image is not updated.
  const recoveryReasons = Object.freeze({
    absent: DR.messages.noRecovery,
    installing: DR.messages.recoveryBusy,
  });

  // Why the announced version is not installed, or null when it is newer.
  // uses-cert: stamp GOLD 30A4-58E7-21B7-09BD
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
  // uses-cert: stamp GOLD 9163-9025-F402-5183
  function homeOrigin(running, port) {
    const address = String(running.ip);
    const suffix = port ? `:${port}` : "";
    return isAddress(address) ? `http://${address}${suffix}` : "";
  }

  // What to say when there is nothing to install.
  // uses-cert: stamp GOLD 6277-7C0A-0061-EECB
  function stopMessage(reason, manifest, running) {
    const onTrial = running.trial && manifest.version === running.version;
    return onTrial ? `${reason} ${DR.messages.trialText(running)}` : reason;
  }

  class UpdateFlow {
    // uses-cert: stamp GOLD 865D-C80C-240A-82B5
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
    // uses-cert: stamp GOLD E09B-8663-B8A2-6C60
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
      return this.settle(running) ||
        this.consider(running, await this.site.manifest(),
          await this.delivery.radio.recoveryState());
    }

    // A radio that is not in production now: an update this phone started
    // goes on while it is in the safe image; anything else is silence.
    // uses-cert: stamp GOLD 9F3F-3359-22FC-CF8E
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
    // uses-cert: stamp GOLD 8F41-176C-79F1-417C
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

    // Offers the release, unless it is not newer or the radio could not be
    // brought back without its recovery image, missing or being written.
    // uses-cert: stamp GOLD 653D-9ADF-9BF7-6C36
    consider(running, manifest, recovery = "ready") {
      const reason = reasonToStop(manifest, running) ||
        recoveryReasons[recovery] || null;
      this.offer = reason ? null : { running, manifest };
      return reason ? { status: "stop", running, manifest,
        message: stopMessage(reason, manifest, running) } :
        { status: "available", running, manifest, note: this.note };
    }

    // The person's tap on "Aggiorna".
    // uses-cert: stamp GOLD E246-CD1A-BF15-DAAB
    accept() {
      this.accepted = true;
    }

    // Keeps the image only when every check passes.
    // uses-cert: stamp GOLD AF65-946A-A9DD-43A4
    // uses-cert: stamp GOLD E502-57B9-9224-3FB0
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
    // uses-cert: stamp GOLD 5EEB-D7D5-6D60-1891
    // uses-cert: stamp GOLD 5659-79A1-61F6-CD6C
    async update(onStep, onProgress, onAway = () => {}) {
      this.accept();
      onStep(DR.messages.downloading);
      await this.download(onProgress);
      this.release = this.releaseOf(this.offer);
      const { running } = this.offer;
      return this.delivery.run(this.release, { onStep,
        // uses-cert: stamp GOLD 219F-D16D-4341-30AF
        onLeave: () => {
          this.attempt.save(this.release.version, running);
          onAway();
        } });
    }

    // What the delivery needs of the offer and the checked image.
    // uses-cert: stamp GOLD 5829-C0D7-278B-4DB8
    releaseOf({ manifest, running }) {
      return { version: manifest.version, image: this.image,
        network: running.safe_ap || DR.config.safeApPrefix,
        origin: homeOrigin(running, this.port) };
    }

    // The page opened again while the radio waits in the safe image: the
    // release is downloaded and checked again, then handed over.
    // uses-cert: stamp GOLD C219-72C9-0C58-943A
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
    // uses-cert: stamp GOLD 4995-B39E-B470-A426
    // uses-cert: stamp GOLD 4406-FDCB-5388-6E67
    async resume(onStep = () => {}) {
      if (!this.release) {
        throw new DR.UpdateError("Prima scarica l'aggiornamento.");
      }
      return this.delivery.carry(this.release, onStep);
    }
  }

  DR.UpdateFlow = UpdateFlow;
}
