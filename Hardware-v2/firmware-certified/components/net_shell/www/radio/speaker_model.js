// uses-cert: stamp-file GOLD A235-1CD3-227F-BE43
// The speaker part of the Radio screen: the Bluetooth speaker of the
// feature "speaker". Pure functions over its JSON.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const TEXT = DR.setupText;
  const LIMITS = DR.radioLimits;
  const TIMES = DR.radioTimes;

  // The state line of GET /api/bluetooth/status.
  // uses-cert: stamp GOLD 1377-2325-69B1-90D6
  DR.speakerState = (status) => {
    if (!status || status.booted !== true) {
      return TEXT.btOff;
    }
    const state = TEXT.a2dp[status.a2dp] || String(status.a2dp);
    return status.device_name ? `${state}: ${status.device_name}` : state;
  };

  // The saved speaker of GET /api/bluetooth/speaker, or null.
  // uses-cert: stamp GOLD 089D-61EF-04AA-35CC
  DR.savedSpeaker = (speaker) => (speaker && speaker.configured === true ?
    { name: String(speaker.name || speaker.mac), mac: String(speaker.mac) } :
    null);

  // A MAC as the radio wants it: 12 upper hex digits, no colons; null
  // when it is not a MAC.
  // uses-cert: stamp GOLD 40C9-E4A1-5AFF-EB9A
  DR.macOf = (text) => {
    const digits = String(text).replace(/[:-]/g, "").toUpperCase();
    const hex = /^[0-9A-F]+$/.test(digits);
    return hex && digits.length === LIMITS.macHexDigits ? digits : null;
  };

  // The speakers of a scan, the strongest first, without a bad MAC.
  // uses-cert: stamp GOLD 1042-3291-C61C-754F
  DR.scannedSpeakers = (scan) => ((scan && scan.devices) || [])
    // uses-cert: stamp GOLD 015B-0B90-B4F1-C6A9
    .map((device) => ({ name: String(device.name || device.mac),
      mac: DR.macOf(device.mac), rssi: Number(device.rssi_dbm) }))
    // uses-cert: stamp GOLD AA21-48C0-E123-0A60
    .filter((device) => device.mac !== null)
    // uses-cert: stamp GOLD 0482-F90F-2D0C-5A6E
    .sort((a, b) => b.rssi - a.rssi);

  // The body of POST /api/bluetooth/scan.
  // uses-cert: stamp GOLD F2BD-529E-4D7F-B737
  DR.speakerScanBody = () => ({ seconds: TIMES.btScanSeconds });

  // The body of POST /api/bluetooth/connect: the speaker is saved.
  // uses-cert: stamp GOLD 9145-E982-80AF-8119
  DR.speakerConnectBody = (device) =>
    ({ mac: device.mac, name: device.name, save: true });
}
