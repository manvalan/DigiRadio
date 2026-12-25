// uses-cert: stamp-file GOLD DD0C-A734-654C-1C86
// What the Radio screen shows about the apparatus, from the radio's JSON:
// pure functions, no request and no document.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const TEXT = DR.radioText;
  const LIMITS = DR.radioLimits;

  // "copia interna (U3 assente)" from page_source and page_source_reason
  // of the version; empty when the firmware does not say.
  // uses-cert: stamp GOLD 3A19-691C-AD35-1252
  function pageLine(version) {
    const source = TEXT.pageSources[version.page_source];
    if (!source) {
      return "";
    }
    const reason = TEXT.pageReasons[version.page_source_reason];
    return reason ? `${source} (${reason})` : source;
  }

  // Name, state and the lines of the radio's card.
  // uses-cert: stamp GOLD 25C8-A830-3F09-E476
  DR.radioSummary = (version, health) => {
    const known = version || {};
    const alive = Boolean(health);
    return {
      name: TEXT.name,
      state: alive ? TEXT.connected : TEXT.unreachable,
      trial: known.trial === true,
      rows: [[TEXT.version, known.version], [TEXT.address, known.ip],
        [TEXT.serial, alive ? health.serialNumber : undefined],
        [TEXT.page, pageLine(known)]]
        // uses-cert: stamp GOLD 4EB9-8474-E94C-DC11
        .filter(([, value]) => typeof value === "string" && value !== ""),
    };
  };

  // The charge to show: the firmware's display value, else the raw one,
  // never above 100.
  // uses-cert: stamp GOLD D3D7-9238-29CE-822E
  function percentOf(battery) {
    const shown = Number.isInteger(battery.percent_display) ?
      battery.percent_display : battery.percent;
    return Math.min(shown, LIMITS.percentMax);
  }

  // How the cell is being fed, in words.
  // uses-cert: stamp GOLD A972-AC1C-546F-7932
  function chargeWords(battery) {
    if (!battery.charger_valid) {
      return "";
    }
    const onBattery = battery.usb === false;
    return onBattery ? TEXT.onBattery : TEXT.charge[battery.charge] || "";
  }

  // "82% · in carica", or why there is no number.
  // uses-cert: stamp GOLD 73C3-F291-2E0F-7CFE
  DR.batteryText = (battery) => {
    if (!battery || battery.fitted !== true) {
      return TEXT.noBattery;
    }
    if (battery.valid !== true || !Number.isInteger(battery.percent)) {
      return TEXT.batteryUnknown;
    }
    const words = chargeWords(battery);
    const percent = `${percentOf(battery)}${TEXT.percent}`;
    return words ? percent + DR.listenText.separator + words : percent;
  };

  // One check of GET /api/diag as name, state and detail.
  // uses-cert: stamp GOLD 1378-620E-B326-B03D
  function rowOf(check) {
    return {
      name: String(check.name),
      state: TEXT.checks[check.status] || String(check.status),
      failed: check.status === "fail",
      detail: String(check.detail || ""),
    };
  }

  // The checks of GET /api/diag, in the radio's order.
  // uses-cert: stamp GOLD 418E-68FB-7C6F-F6DD
  DR.diagRows = (diag) => ((diag && diag.checks) || []).map(rowOf);

  // "12 / 14" of the checks passed.
  // uses-cert: stamp GOLD B666-04D3-DADD-63B8
  DR.diagSummary = (diag) => {
    const known = diag || {};
    const counted = [known.passed, known.failed, known.skipped]
      // uses-cert: stamp GOLD 9C53-CEC1-3B58-234D
      .map((value) => (Number.isInteger(value) ? value : 0));
    // uses-cert: stamp GOLD 5FE1-DD66-D3B6-55A2
    const total = counted.reduce((sum, value) => sum + value, 0);
    return `${TEXT.diagSummary}: ${counted[0]} / ${total}`;
  };
}
