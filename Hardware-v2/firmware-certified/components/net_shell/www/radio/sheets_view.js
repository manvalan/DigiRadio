// uses-cert: stamp-file GOLD D3B8-9960-6D0A-9FCF
// The sheets of the Listen screen: Sound (source and equaliser), Outputs
// (the mixer) and Timer (sleep).
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const PATHS = DR.paths;
  const LIMITS = DR.radioLimits;
  const TEXT = DR.sheetText;
  const dom = DR.dom;

  // A labelled slider that calls onChange with its value when let go.
  // uses-cert: stamp GOLD 8BF4-7BA4-1CEA-9B33
  function slider(name, range, onChange) {
    const label = dom.make("label", name);
    const input = document.createElement("input");
    Object.assign(input, { type: "range", min: range.min, max: range.max,
      step: range.step, value: range.value, disabled: range.locked });
    // uses-cert: stamp GOLD 6D42-CCB7-4A32-5541
    input.addEventListener("change", () => onChange(Number(input.value)));
    label.append(input);
    return label;
  }

  // "Radio (-3 dB)": a name with its level.
  // uses-cert: stamp GOLD DCD4-0CF8-2839-A8E5
  const levelName = (name, db) => `${name} (${db} ${TEXT.db})`;

  // Draws the three sheets and sends their changes.
  DR.ListenSheets = class ListenSheets {
    // context holds api, reader and state.
    // uses-cert: stamp GOLD A30C-19C5-D1A8-A2FF
    constructor(context) {
      this.context = context;
    }

    // Draws each sheet on a change of what it shows.
    // uses-cert: stamp GOLD 2E47-4E0B-621A-0C32
    bind() {
      const { state } = this.context;
      // uses-cert: stamp GOLD 2CAC-26F3-92EE-1BE9
      state.on(["profile"], () => this.drawSound());
      // uses-cert: stamp GOLD CA51-510D-BC32-533E
      state.on(["mixer"], () => this.drawMixer());
      // uses-cert: stamp GOLD CB79-D726-D33D-5DAB
      state.on(["sleep"], () => this.drawTimer());
    }

    // Writes a change, says its outcome and reads the value back.
    // uses-cert: stamp GOLD 4B91-6605-2FC1-6372
    async write(change) {
      const { api, reader } = this.context;
      const answer = change.method === "PUT" ?
        await api.put(change.path, change.body) :
        await api.post(change.path, change.body);
      dom.say(change.status, answer.ok ? "" : DR.reasonOf(answer));
      await reader.refresh(change.read);
    }

    // The source buttons and one slider per band.
    // uses-cert: stamp GOLD 3F04-9582-A283-E64C
    drawSound() {
      const profile = this.context.state.get("profile");
      if (!profile) {
        return;
      }
      // uses-cert: stamp GOLD 9C68-5EFC-475B-E875
      const put = (body) => this.write({ method: "PUT", path: PATHS.profile,
        body, status: "sound-status", read: "profile" });
      // uses-cert: stamp GOLD 6100-234B-58FB-43AF
      dom.fill(dom.byId("sound-sources"), DR.soundSources().map((source) => {
        const button = dom.button(TEXT.sources[source],
          // uses-cert: stamp GOLD C31B-B92B-4D86-8DE1
          () => put(DR.withSource(profile, source)));
        button.setAttribute("aria-pressed",
          String(profile.active_source === source));
        return button;
      }));
      // uses-cert: stamp GOLD 5F0F-6A61-2B8F-4814
      dom.fill(dom.byId("sound-eq"), DR.eqBands(profile).map((band) =>
        slider(levelName(band.name, band.gain), { min: LIMITS.eqMinDb,
          max: LIMITS.eqMaxDb, step: LIMITS.eqStepDb, value: band.gain,
          locked: band.locked },
        // uses-cert: stamp GOLD 2EA1-F323-547E-1086
        (db) => put(DR.withBandGain(profile, band.index, db)))));
    }

    // One block per strip: its level, and its mute when it has one.
    // uses-cert: stamp GOLD 891D-FA51-4660-4AE3
    drawMixer() {
      // uses-cert: stamp GOLD 6D59-7432-1529-FFB6
      const put = (strip, change) => this.write({ method: "PUT",
        path: PATHS.mixer, body: DR.mixerChange(strip, change),
        status: "outputs-status", read: "mixer" });
      const strips = DR.mixerStrips(this.context.state.get("mixer"));
      // uses-cert: stamp GOLD 1FAA-5FA0-8BA4-1B7E
      dom.fill(dom.byId("mixer-strips"), strips.map((strip) => {
        const block = dom.make("div", "", "card");
        block.append(strip.adjustable ? slider(levelName(strip.name,
          strip.level), { min: strip.min, max: strip.max,
          step: LIMITS.mixerStepDb, value: strip.level, locked: false },
        // uses-cert: stamp GOLD 6893-9C48-9F55-F31F
        (db) => put(strip, { level_db: db })) :
          dom.make("p", `${strip.name}: ${TEXT.fixed}`));
        if (strip.mutable) {
          // uses-cert: stamp GOLD 65DA-0DCB-D8D5-1246
          block.append(dom.button(TEXT.mute, () => put(strip,
            { muted: !strip.muted }), strip.muted ? "on-air" : ""));
        }
        return block;
      }));
    }

    // The time left and one row per length, then cancel.
    // uses-cert: stamp GOLD 8724-9C34-4EAE-6B40
    drawTimer() {
      // uses-cert: stamp GOLD 1DAF-F554-843A-F4F0
      const post = (body) => this.write({ path: PATHS.sleep, body,
        status: "timer-status", read: "sleep" });
      dom.say("timer-state", DR.sleepText(this.context.state.get("sleep")));
      // uses-cert: stamp GOLD 7319-D253-A99D-B27A
      const rows = DR.sleepChoices().map((minutes) => dom.button(
        // uses-cert: stamp GOLD 6AA1-DF0C-D123-F8A8
        `${minutes} ${TEXT.minutes}`, () => post(DR.sleepBody(minutes)),
        "row-button"));
      // uses-cert: stamp GOLD 44DF-A758-F440-ED6D
      rows.push(dom.button(TEXT.cancel, () => post(DR.sleepCancelBody()),
        "row-button danger"));
      // uses-cert: stamp GOLD 5544-E443-8C66-2EFF
      dom.fill(dom.byId("timer-choices"), rows.map((button) => {
        const item = dom.make("li");
        item.append(button);
        return item;
      }));
    }
  };
}
