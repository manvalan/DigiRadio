// uses-cert: stamp-file GOLD 2251-EEB2-EE93-D0D1
// The safe image on its own access point. It sends no CORS headers, so
// every request is a "simple" no-cors one and its answer is opaque.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD 2913-5681-660F-52C8
  const simple = (options) => ({
    mode: "no-cors",
    cache: "no-store",
    headers: { "Content-Type": "text/plain" },
    ...options,
  });

  class SafeAccessPoint {
    // uses-cert: stamp GOLD 07FE-1376-83D1-5FE6
    constructor(fetchImpl) {
      this.fetch = fetchImpl;
    }

    // uses-cert: stamp GOLD 3842-032F-835C-FD72
    reach(path, options, timeoutMs) {
      return DR.reach(this.fetch, { timeoutMs, options: simple(options),
        url: `http://${DR.config.safeApAddress}${path}` });
    }

    // True when the phone is on the radio's network.
    // uses-cert: stamp GOLD C45E-EE34-46E6-3EB1
    answers() {
      return this.reach("/", {}, DR.times.requestTimeoutMs);
    }

    // False when the request broke off. True says only that the safe
    // image answered: not whether it stored the image.
    // uses-cert: stamp GOLD 0DA1-4AAB-C674-02AD
    send(image) {
      return this.reach("/api/system/ota",
        { method: "POST", body: image.slice().buffer },
        DR.times.deliveryTimeoutMs);
    }
  }

  DR.SafeAccessPoint = SafeAccessPoint;
}
