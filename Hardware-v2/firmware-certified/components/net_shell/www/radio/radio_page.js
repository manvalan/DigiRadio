// uses-cert: stamp-file GOLD 0687-E8AA-CBFC-BB79
// The page of the radio at its own address. On loading it only reads:
// nothing is switched on until the person taps (Michele's rule).
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const TIMES = DR.radioTimes;
  const dom = DR.dom;

  // What each sheet reads when it opens.
  const SHEET_READS = Object.freeze({
    sound: ["profile"],
    outputs: ["mixer", "toslink"],
    timer: ["sleep"],
    speaker: ["speaker", "savedSpeaker"],
    diag: ["diag"],
  });

  // Hides every element of a part the radio did not declare; a hidden
  // screen is marked so that the router skips it.
  // uses-cert: stamp GOLD 80DF-8A4C-0848-88C9
  function applyParts(parts) {
    // uses-cert: stamp GOLD 6900-1E74-DF11-4400
    document.querySelectorAll("[data-part]").forEach((element) => {
      const shown = parts[element.dataset.part] !== false;
      dom.show(element, shown);
      element.dataset.hiddenPart = shown ? "" : "yes";
    });
  }

  // The reads that keep the page current, each at its period.
  // uses-cert: stamp GOLD 14A1-A878-8684-7982
  function schedule(context, listen, parts) {
    const { poller, reader } = context;
    if (parts.listen) {
      // uses-cert: stamp GOLD DAA5-A137-DDFC-EA6E
      poller.every(TIMES.tunerEveryMs, () => listen.readTuner());
    }
    const lifeSigns = parts.battery ? ["health", "battery"] : ["health"];
    // uses-cert: stamp GOLD 7802-2354-5645-F622
    poller.every(TIMES.healthEveryMs, () => reader.refreshAll(lifeSigns));
    // uses-cert: stamp GOLD 8E6A-6799-B7FF-816C
    document.addEventListener("visibilitychange", () =>
      (document.hidden ? poller.stop() : poller.start()));
    poller.start();
  }

  // The screens and sheets over one context.
  // uses-cert: stamp GOLD 911C-0E28-DDBC-BDD9
  function screensOf(context) {
    return {
      listen: new DR.ListenScreen(context),
      stations: new DR.StationsScreen(context),
      radio: new DR.RadioScreen(context),
      sheets: new DR.ListenSheets(context),
      setup: new DR.SetupSheets(context),
    };
  }

  // Builds the page and starts reading the radio.
  // uses-cert: stamp GOLD C58F-AF01-B96C-0AF7
  DR.startRadioPage = async () => {
    const state = new DR.RadioState();
    const api = new DR.RadioApi(window.fetch.bind(window),
      new DR.RequestQueue());
    const context = { api, state, reader: new DR.Reader(api, state),
      poller: new DR.Poller(window) };
    const screens = screensOf(context);
    // uses-cert: stamp GOLD 9D59-8424-28C0-289F
    Object.values(screens).forEach((screen) => screen.bind());
    await context.reader.refresh("version");
    const parts = DR.partsOf(DR.featureSet(state.get("version")));
    applyParts(parts);
    // uses-cert: stamp GOLD 4A45-0C5A-CE32-B28F
    new DR.Router((name) => context.reader.refreshAll(SHEET_READS[name] ||
      [])).bind();
    const first = parts.stations ? ["stations"] : [];
    await context.reader.refreshAll(parts.sound ? [...first, "profile"] :
      first);
    schedule(context, screens.listen, parts);
  };

  if (typeof document !== "undefined" && document.getElementById("listen")) {
    DR.startRadioPage();
  }
}
