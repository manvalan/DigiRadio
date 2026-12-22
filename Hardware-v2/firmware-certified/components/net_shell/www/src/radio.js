// uses-cert: stamp-file GOLD CDDD-EE37-F5A0-1C2A
// The production image, as the page sees it on the home network.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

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
    // uses-cert: stamp GOLD F13F-4794-9699-A752
    async version(origin = "") {
      try {
        const reply = await this.send(`${origin}/api/system/version`, {});
        const info = reply.status === DR.http.ok &&
          DR.parseJson(reply.bytes);
        return info && info.board === DR.config.board ? info : null;
      } catch (error) {
        return null;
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
