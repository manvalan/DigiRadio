// uses-cert: stamp-file GOLD AD05-C428-F7FA-0F0D
// The safe image on its own access point. It sends no CORS headers, so
// every request is a "simple" no-cors one and its answer is opaque.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD 5462-BA4F-B53E-39AF
  const simple = (options) => ({
    mode: "no-cors",
    cache: "no-store",
    headers: { "Content-Type": "text/plain" },
    ...options,
  });

  class SafeAccessPoint {
    // uses-cert: stamp GOLD 7567-2F41-08B4-50B9
    constructor(fetchImpl) {
      this.fetch = fetchImpl;
    }

    // uses-cert: stamp GOLD BC53-33D4-202F-B9A0
    reach(path, options, timeoutMs) {
      return DR.reach(this.fetch, { timeoutMs, options: simple(options),
        url: `http://${DR.config.safeApAddress}${path}` });
    }

    // True when the phone is on the radio's network.
    // uses-cert: stamp GOLD 3D78-341C-971C-3962
    answers() {
      return this.reach("/", {}, DR.times.requestTimeoutMs);
    }

    // False when the request broke off. True says only that the safe
    // image answered: not whether it stored the image.
    // uses-cert: stamp GOLD 936D-6649-7DED-28B5
    send(image) {
      return this.reach("/api/system/ota",
        { method: "POST", body: image.slice().buffer },
        DR.times.deliveryTimeoutMs);
    }
  }

  DR.SafeAccessPoint = SafeAccessPoint;
}
