// uses-cert: stamp-file GOLD 8747-87A7-CC57-4DC1
// Every address, limit, time and offset of the update page: no code here.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  DR.config = Object.freeze({
    // The only site the page reads from. Tests replace it.
    siteBase: "https://digiradio.michelebigi.it",
    firmwarePath: "/firmware/v2/",
    manifestName: "manifest.json",
    board: "digiradio-v2",
    project: "digiradio_certified",
    safeMarker: "DigiRadio v2",
    // Where the safe image answers on its own access point.
    safeApAddress: "192.168.4.1",
  });

  DR.limits = Object.freeze({
    manifestBytes: 4096,
    imageBytes: 4 * 1024 * 1024,
    replyBytes: 64 * 1024,
    approvedEntries: 16,
    versionTextLength: 31,
    digestHexDigits: 64,
  });

  DR.times = Object.freeze({
    requestTimeoutMs: 4000,
    siteTimeoutMs: 15000,
    stallTimeoutMs: 30000,
    deliveryTimeoutMs: 180000,
    pollMs: 2000,
    safeWaitMs: 120000,
    productionWaitMs: 180000,
    safeSettleMs: 30000,
  });

  DR.http = Object.freeze({
    ok: 200,
    badRequest: 400,
    notFound: 404,
    conflict: 409,
    serverError: 500,
  });

  // ESP-IDF v6.1, components/esp_app_format/include/esp_app_desc.h and
  // components/bootloader_support/include/esp_app_format.h:
  //   esp_image_header_t          24 bytes; magic 0xE9 at 0,
  //                               hash_appended at 23
  //   esp_image_segment_header_t   8 bytes
  //   esp_app_desc_t at 32 (256 bytes):
  //     +0   magic_word 0xABCD5432, little endian  -> file offset 32
  //     +16  version[32]                           -> file offset 48
  //     +48  project_name[32]                      -> file offset 80
  DR.imageLayout = Object.freeze({
    imageMagic: 0xe9,
    hashAppendedAt: 23,
    hashAppendedYes: 1,
    descriptorAt: 32,
    descriptorBytes: 256,
    descriptorMagic: 0xabcd5432,
    versionAt: 48,
    projectAt: 80,
    textBytes: 32,
    digestBytes: 32,
  });
}
