// uses-cert: stamp-file GOLD 9A13-5267-DA4B-B95E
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

  // What a 409 of /api/recovery/safe means: "installing" while the recovery
  // image is being written, "refused" for any other reason.
  // uses-cert: stamp GOLD AF07-8BB8-C365-A0C1
  function conflictOf(reply) {
    const answer = DR.parseJson(reply.bytes);
    return answer && answer.error === DR.config.recoveryInstallingError ?
      "installing" : "refused";
  }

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

    // Whether the radio can be brought back if the update goes wrong, as
    // /api/health says: "absent" when the recovery slot is empty,
    // "installing" while the recovery image is being written, and "ready"
    // otherwise. A radio whose card has no such member, or that does not
    // answer, is "ready" here: its other steps decide.
    // uses-cert: stamp GOLD F083-4A30-19D1-A7AC
    async recoveryState() {
      try {
        const reply = await this.send("/api/health", {});
        const health = reply.status === DR.http.ok &&
          DR.parseJson(reply.bytes);
        const recovery = (health && health.recovery) || {};
        if (recovery.slot === DR.config.recoveryEmptySlot) {
          return "absent";
        }
        return DR.config.recoveryBusyStages.includes(recovery.stage) ?
          "installing" : "ready";
      } catch (error) {
        return "ready";
      }
    }

    // What the image on the page's own address said of the image: "ok" when
    // it stored it, "installing" for a 409 recovery_installing (nothing
    // written), "unsure" for any other answer or none. Same origin: the
    // answer can be read and no CORS is needed.
    // uses-cert: stamp GOLD BF35-5A77-3F9D-9D67
    async deliver(image) {
      try {
        const reply = await DR.exchange(this.fetch, {
          url: "/api/system/ota", timeoutMs: DR.times.deliveryTimeoutMs,
          limit: DR.limits.replyBytes,
          options: { method: "POST", cache: "no-store",
            headers: { "Content-Type": "application/octet-stream" },
            body: image.slice().buffer },
        });
        if (reply.status === DR.http.ok) {
          return "ok";
        }
        return reply.status === DR.http.conflict &&
          conflictOf(reply) === "installing" ? "installing" : "unsure";
      } catch (error) {
        return "unsure";
      }
    }

    // "ok", "installing" (409 recovery_installing), "refused" (any other
    // 409), "error" or "lost" (no answer).
    // uses-cert: stamp GOLD 3B8A-D683-8B68-BDE0
    async enterSafe() {
      try {
        const reply = await this.send("/api/recovery/safe", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: "{}",
        });
        if (reply.status === DR.http.ok) {
          return "ok";
        }
        return reply.status === DR.http.conflict ? conflictOf(reply) :
          "error";
      } catch (error) {
        return "lost";
      }
    }
  }

  DR.Radio = Radio;
}
