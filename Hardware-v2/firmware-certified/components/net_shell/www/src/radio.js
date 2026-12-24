// uses-cert: stamp-file GOLD 000B-CC32-B101-155D
// The production image, as the page sees it on the home network.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // The version of this radio's production image in a reply, or null.
  // uses-cert: stamp GOLD 586C-497C-7548-1CAB
  function infoOf(reply) {
    const info = reply.status === DR.http.ok && DR.parseJson(reply.bytes);
    return info && info.board === DR.config.board ? info : null;
  }

  class Radio {
    // uses-cert: stamp GOLD 3EA7-8752-256D-0598
    constructor(fetchImpl) {
      this.fetch = fetchImpl;
    }

    // uses-cert: stamp GOLD 682B-AE0E-A4F7-4430
    send(url, options) {
      return DR.exchange(this.fetch, {
        url, timeoutMs: DR.times.requestTimeoutMs,
        limit: DR.limits.replyBytes,
        options: { cache: "no-store", ...options },
      });
    }

    // What /api/system/version says, or null when no production image of
    // this radio answers. `origin` is "" for the page's own one.
    // uses-cert: stamp GOLD 9C67-EBFD-F7B5-868F
    async version(origin = "") {
      try {
        const reply = await this.send(`${origin}/api/system/version`, {});
        return infoOf(reply);
      } catch (error) {
        return null;
      }
    }

    // What answers on the page's own address: { kind: "production", info }
    // for this radio, { kind: "safe" } for a 404 on the version (the safe
    // image has no such route), else { kind: "silent" }. It changes nothing.
    // uses-cert: stamp GOLD 618B-CA05-CA82-B5EB
    async probe() {
      try {
        const reply = await this.send("/api/system/version", {});
        if (reply.status === DR.http.notFound) {
          return { kind: "safe" };
        }
        const info = infoOf(reply);
        return info ? { kind: "production", info } : { kind: "silent" };
      } catch (error) {
        return { kind: "silent" };
      }
    }

    // Whether the radio can be brought back if the update goes wrong: false
    // when /api/health says the recovery slot is empty or its installation
    // is being retried. A radio whose card has no such member, or that does
    // not answer, is not refused here: its other steps decide.
    // uses-cert: stamp GOLD 470C-F457-4273-6D00
    async hasRecovery() {
      try {
        const reply = await this.send("/api/health", {});
        const health = reply.status === DR.http.ok &&
          DR.parseJson(reply.bytes);
        const recovery = (health && health.recovery) || {};
        return recovery.slot !== DR.config.recoveryEmptySlot &&
          recovery.stage !== DR.config.recoveryRetryingStage;
      } catch (error) {
        return true;
      }
    }

    // True when the safe image on the page's own address stored the image.
    // Same origin: the answer can be read and no CORS is needed.
    // uses-cert: stamp GOLD EC6C-DEAB-15F3-4D55
    async deliver(image) {
      try {
        const reply = await DR.exchange(this.fetch, {
          url: "/api/system/ota", timeoutMs: DR.times.deliveryTimeoutMs,
          limit: DR.limits.replyBytes,
          options: { method: "POST", cache: "no-store",
            headers: { "Content-Type": "application/octet-stream" },
            body: image.slice().buffer },
        });
        return reply.status === DR.http.ok;
      } catch (error) {
        return false;
      }
    }

    // "ok", "refused" (409), "error" or "lost" (no answer).
    // uses-cert: stamp GOLD 9D72-0A0F-CFA0-4C30
    async enterSafe() {
      try {
        const { status } = await this.send("/api/recovery/safe", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: "{}",
        });
        if (status === DR.http.ok) {
          return "ok";
        }
        return status === DR.http.conflict ? "refused" : "error";
      } catch (error) {
        return "lost";
      }
    }
  }

  DR.Radio = Radio;
}
