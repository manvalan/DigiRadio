// uses-cert: stamp-file GOLD 9324-75B2-608F-6E3F
// The production image, as the page sees it on the home network.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // The version of this radio's production image in a reply, or null.
  // uses-cert: stamp GOLD 4F83-675A-E220-4173
  function infoOf(reply) {
    const info = reply.status === DR.http.ok && DR.parseJson(reply.bytes);
    return info && info.board === DR.config.board ? info : null;
  }

  // Whether the "recovery" of the health card says that there is no recovery
  // image: the slot is empty, or the installer has still to fill it.
  // uses-cert: stamp GOLD 6FB4-50D7-5C89-7EA7
  const missingIn = (recovery) => Boolean(recovery) &&
    (recovery.slot === "empty" ||
      ["retrying", "restoring"].includes(recovery.stage));

  class Radio {
    // uses-cert: stamp GOLD 374E-6934-0635-E33F
    constructor(fetchImpl) {
      this.fetch = fetchImpl;
    }

    // uses-cert: stamp GOLD 4C70-3155-F05D-3A90
    send(url, options) {
      return DR.exchange(this.fetch, {
        url, timeoutMs: DR.times.requestTimeoutMs,
        limit: DR.limits.replyBytes,
        options: { cache: "no-store", ...options },
      });
    }

    // What /api/system/version says, or null when no production image of
    // this radio answers. `origin` is "" for the page's own one.
    // uses-cert: stamp GOLD 4FB5-BEAF-905E-FDE2
    async version(origin = "") {
      try {
        const reply = await this.send(`${origin}/api/system/version`, {});
        return infoOf(reply);
      } catch (error) {
        return null;
      }
    }

    // True when the radio says its recovery image is missing. A radio that
    // does not say is not held back.
    // uses-cert: stamp GOLD 7D82-0327-7D2A-D402
    async recoveryMissing() {
      try {
        const reply = await this.send("/api/health", {});
        const health = reply.status === DR.http.ok &&
          DR.parseJson(reply.bytes);
        return missingIn(health && health.recovery);
      } catch (error) {
        return false;
      }
    }

    // What answers on the page's own address: { kind: "production", info }
    // for this radio, { kind: "safe" } for a 404 on the version (the safe
    // image has no such route), else { kind: "silent" }. It changes nothing.
    // uses-cert: stamp GOLD BDE7-DAA6-FE81-ACDC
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

    // True when the safe image on the page's own address stored the image.
    // Same origin: the answer can be read and no CORS is needed.
    // uses-cert: stamp GOLD 1208-21E3-C13C-173E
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
    // uses-cert: stamp GOLD D745-1F1B-C428-192D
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
