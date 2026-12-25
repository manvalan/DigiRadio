// uses-cert: stamp-file GOLD F891-2C69-4B8A-5331
// The Wi-Fi part of the Radio screen. Network names are written by
// strangers: they are only ever shown as text. Pure functions.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const LIMITS = DR.radioLimits;

  // The networks of a scan, one per name, the strongest first.
  // uses-cert: stamp GOLD B854-73AC-0533-5CAD
  DR.scannedNetworks = (scan) => {
    const best = new Map();
    // uses-cert: stamp GOLD BA9F-34B2-1322-CD82
    ((scan && scan.networks) || []).forEach((network) => {
      const ssid = String(network.ssid || "");
      const kept = best.get(ssid);
      if (ssid && (!kept || network.rssi_dbm > kept.rssi)) {
        best.set(ssid, { ssid, rssi: Number(network.rssi_dbm) });
      }
    });
    // uses-cert: stamp GOLD 8E22-2A40-843E-0236
    return [...best.values()].sort((a, b) => b.rssi - a.rssi);
  };

  // True for the password of an open network (empty) or of a WPA one.
  // uses-cert: stamp GOLD 58AE-97F8-C29D-D87A
  DR.wifiPasswordFits = (password) => password === "" ||
    (password.length >= LIMITS.wifiPasswordMin &&
      password.length <= LIMITS.wifiPasswordMax);

  // The body of POST /api/wifi.
  // uses-cert: stamp GOLD 6F9C-9C95-85EA-2B2C
  DR.wifiBody = (ssid, password) => ({ ssid, password });
}
