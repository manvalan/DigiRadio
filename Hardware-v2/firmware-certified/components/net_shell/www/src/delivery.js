// uses-cert: stamp-file GOLD B65C-5BC2-808B-448B
// The way of an image into the radio: to the safe image, through its
// access point into the other slot, then back to the home network.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // A release holds version, image, network (the safe access point's
  // name) and origin (of the radio on the home network).
  class Delivery {
    // uses-cert: stamp GOLD B2C6-04D5-DAFB-CFDB
    constructor(fetchImpl, { sleep, now }) {
      this.radio = new DR.Radio(fetchImpl);
      this.safeAp = new DR.SafeAccessPoint(fetchImpl);
      this.clock = { sleep, now };
    }

    // Why the radio must not leave for the safe image now, or null. It is
    // asked again here: the copy is made while the page is open.
    // uses-cert: stamp GOLD 9D69-C7E3-8A64-635E
    async unready() {
      const info = await this.radio.version();
      if (!info) {
        return DR.messages.unheard();
      }
      return info.safe_network === "copied" ? null :
        DR.messages.notCopied(info.safe_network_reason);
    }

    // Waits, at most copyWaitMs, for the home network to be copied into the
    // safe image; null when it is, else why the radio must stay.
    // uses-cert: stamp GOLD 188E-1F48-AA87-BCB0
    async copied() {
      const deadline = this.clock.now() + DR.times.copyWaitMs;
      let reason = await this.unready();
      while (reason && reason.retry && this.clock.now() < deadline) {
        await this.clock.sleep(DR.times.probeMs);
        reason = await this.unready();
      }
      return reason;
    }

    // The one tap: the radio goes to the safe image, which joins the home
    // network on the same address and gets the image there. `hooks` holds
    // onStep(text) and onLeave(), called just before the radio is moved.
    // uses-cert: stamp GOLD 6581-4072-D5DB-B11C
    async run(release, hooks) {
      hooks.onStep(DR.messages.preparing);
      const stop = await this.copied();
      if (stop) {
        return stop;
      }
      hooks.onLeave();
      const left = await this.depart(release);
      if (left.status !== "left") {
        return left;
      }
      hooks.onStep(DR.messages.restarting);
      return this.meetSafe(release, hooks.onStep);
    }

    // Hands the image over once the safe image answers on the same address.
    // uses-cert: stamp GOLD 1E52-7C24-355D-774F
    async meetSafe(release, onStep) {
      const seen = await this.awaitSafe();
      if (seen === "safe") {
        return this.handOver(release, onStep);
      }
      return seen === "production" ? DR.messages.stayed() :
        DR.messages.elsewhere(release.network);
    }

    // What answered last on the page's own address, asked every probeMs for
    // at most safeWaitMs: "safe" as soon as the safe image does.
    // uses-cert: stamp GOLD 032D-F032-FA34-6230
    async awaitSafe() {
      const deadline = this.clock.now() + DR.times.safeWaitMs;
      let seen = "silent";
      while (seen !== "safe" && this.clock.now() < deadline) {
        await this.clock.sleep(DR.times.probeMs);
        seen = (await this.radio.probe()).kind;
      }
      return seen;
    }

    // One POST of the image to the safe image on the same address, then the
    // wait for the new version.
    // uses-cert: stamp GOLD 3BD9-D3CC-851A-1931
    async handOver(release, onStep) {
      onStep(DR.messages.sending);
      const answered = await this.radio.deliver(release.image);
      onStep(answered ? DR.messages.installing : DR.messages.checking);
      return this.comeBack(release);
    }

    // The one request that moves the radio.
    // uses-cert: stamp GOLD 9360-B18D-E495-8DFA
    async depart(release) {
      const answer = await this.radio.enterSafe();
      if (answer === "refused") {
        return DR.messages.refused();
      }
      if (answer === "error") {
        return DR.messages.error();
      }
      // A lost answer may still have moved it: the wait tells.
      return { status: "left", sure: answer === "ok",
        network: release.network };
    }

    // One POST of the image for each call, never more.
    // uses-cert: stamp GOLD 16A3-26DC-A204-9A34
    async carry(release, onStep) {
      if (!await this.safeAp.answers()) {
        return DR.messages.notFound(release.network);
      }
      onStep("Invio l'aggiornamento alla radio…");
      const answered = await this.safeAp.send(release.image);
      onStep(answered ? DR.messages.sent : DR.messages.interrupted);
      return this.comeBack(release);
    }

    // Looks for the radio on the home network until time is up.
    // uses-cert: stamp GOLD 732B-ADB2-90B7-E433
    async comeBack(release) {
      const deadline = this.clock.now() + DR.times.returnWaitMs;
      do {
        await this.clock.sleep(DR.times.pollMs);
        const info = await this.radio.version(release.origin);
        if (info) {
          return info.version === release.version ?
            DR.messages.updated(info) : DR.messages.oldVersion(info);
        }
      } while (this.clock.now() < deadline);
      return DR.messages.gone();
    }
  }

  DR.Delivery = Delivery;
}
