// uses-cert: stamp-file GOLD 10F3-F9CD-4198-9D20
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
    // The safe image's access point: safe_mode.cpp logs the address and
    // sets the password.
    safeApAddress: "192.168.4.1",
    safeApPassword: "digiradio",
    // What the network is called when the radio did not say its name.
    safeApPrefix: "DigiRadio-SAFE",
    // What /api/health says of a radio without its recovery image: the slot
    // is empty. While the image is being installed (the stages of
    // boot::nameOf, from the download on), tried again, or the old safe
    // written again, no slot is sure either; the radio then refuses with
    // recovery_installing.
    recoveryEmptySlot: "empty",
    recoveryBusyStages: Object.freeze(["fetching", "verified", "erasing",
      "writing", "sealing", "checking", "recording", "retrying",
      "restoring"]),
    recoveryInstallingError: "recovery_installing",
  });

  DR.limits = Object.freeze({
    manifestBytes: 4096,
    // The release tool writes no manifest above this: what is left up to
    // manifestBytes is a margin for a change made by hand.
    manifestToolBytes: 3584,
    // The whole notes, in a file of their own next to the image.
    notesFileBytes: 16 * 1024,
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
    // How long the page looks for the radio back on the home network: a
    // mesh network may take minutes to give it its address again.
    returnWaitMs: 300000,
    secondsPerMinute: 60,
    // The trial a version not yet tried by Michele asks.
    trialHourS: 3600,
    // How often, and how long, the page asks the radio's own address for the
    // safe image after sending it there.
    probeMs: 3000,
    safeWaitMs: 300000,
    // How long the page waits for the home network to be copied.
    copyWaitMs: 300000,
    // How long the phone keeps the record of an update it started.
    attemptMaxAgeMs: 3600000,
  });

  // Where the phone keeps the update it started (localStorage of the
  // radio's address), so that a page opened again knows the outcome.
  DR.storage = Object.freeze({
    attemptKey: "digiradio-update",
  });

  DR.http = Object.freeze({
    ok: 200,
    notFound: 404,
    conflict: 409,
  });

  // ESP-IDF v6.1, components/esp_app_format/include/esp_app_desc.h and
  // components/bootloader_support/include/esp_app_format.h:
  //   esp_image_header_t          24 bytes; magic 0xE9 at 0,
  //                               segment_count at 1, hash_appended at 23
  //   esp_image_segment_header_t   8 bytes, data_len at 4; the data follows
  //   after the last segment, padding and one checksum byte up to a
  //   multiple of 16, then the 32 bytes of the appended digest
  //   esp_app_desc_t at 32 (256 bytes):
  //     +0   magic_word 0xABCD5432, little endian  -> file offset 32
  //     +16  version[32]                           -> file offset 48
  //     +48  project_name[32]                      -> file offset 80
  DR.imageLayout = Object.freeze({
    imageMagic: 0xe9,
    segmentCountAt: 1,
    maxSegments: 16,
    headerBytes: 24,
    segmentHeaderBytes: 8,
    segmentLengthAt: 4,
    checksumAlign: 16,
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
