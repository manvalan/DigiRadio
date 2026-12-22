// uses-cert: stamp-file GOLD 9053-902B-7134-4D5C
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

    // Sends the radio to the safe image.
    // uses-cert: stamp GOLD FF7C-93B4-0397-E90E
    async leave(release) {
      const answer = await this.radio.enterSafe();
      if (answer === "refused") {
        return DR.messages.refused();
      }
      if (answer === "error") {
        return DR.messages.error();
      }
      return answer === "ok" ? DR.messages.join(release.network) :
        DR.messages.joinUnsure(release.network);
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
