// uses-cert: stamp-file GOLD EA19-6F97-CE2F-D7C5
// The radio, as the page sees it from its own origin.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // What the safe image's answer to the image means.
  // uses-cert: stamp GOLD 188B-28AB-5EB7-22A5
  function verdict(status, body) {
    if (status === DR.http.ok && body.status === "stored") {
      return { kind: "stored" };
    }
    const refused = status === DR.http.badRequest ||
      status === DR.http.serverError;
    return refused ?
      { kind: "rejected", reason: String(body.error || status) } :
      { kind: "lost" };
  }

  class Radio {
    // uses-cert: stamp GOLD 3EA7-8752-256D-0598
    constructor(fetchImpl) {
      this.fetch = fetchImpl;
    }

    // uses-cert: stamp GOLD 42DD-07DF-EBCD-91FA
    send(url, options, timeoutMs = DR.times.requestTimeoutMs) {
      return DR.exchange(this.fetch, {
        url, timeoutMs, limit: DR.limits.replyBytes,
        options: { cache: "no-store", ...options },
      });
    }

    // { kind: "production", info }, { kind: "safe" } or { kind: "none" }.
    // Only GETs: it changes nothing.
    // uses-cert: stamp GOLD 24F8-EBE6-3E61-6998
    async probe() {
      try {
        const reply = await this.send("/api/system/version", {});
        const info = reply.status === DR.http.ok &&
          DR.parseJson(reply.bytes);
        if (info && info.board === DR.config.board) {
          return { kind: "production", info };
        }
        return reply.status === DR.http.notFound ?
          await this.probeSafe() : { kind: "none" };
      } catch (error) {
        return { kind: "none" };
      }
    }

    // uses-cert: stamp GOLD A2AD-9390-131A-08CC
    async probeSafe() {
      const page = await this.send("/", {});
      const safe = page.status === DR.http.ok &&
        new TextDecoder().decode(page.bytes).includes(DR.config.safeMarker);
      return { kind: safe ? "safe" : "none" };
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

    // { kind: "stored" }, { kind: "rejected", reason } or { kind: "lost" }.
    // uses-cert: stamp GOLD 6508-F84D-812D-827A
    async deliver(image) {
      try {
        const reply = await this.send("/api/system/ota", {
          method: "POST",
          headers: { "Content-Type": "application/octet-stream" },
          body: image.slice().buffer,
        }, DR.times.deliveryTimeoutMs);
        return verdict(reply.status, DR.parseJson(reply.bytes) || {});
      } catch (error) {
        return { kind: "lost" };
      }
    }
  }

  DR.Radio = Radio;
}
