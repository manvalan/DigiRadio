// uses-cert: stamp-file GOLD BA5D-4D8E-EAFA-FBCD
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

  // The switch of the optical output: one button per choice.
  // uses-cert: stamp GOLD 9757-9C1E-6504-ECB4
  function powerSwitch(choices, onPick) {
    const group = dom.make("div", "", "switch");
    // uses-cert: stamp GOLD C353-CA53-9B3A-21AC
    group.append(...choices.map((choice) => {
      // uses-cert: stamp GOLD C8C2-35FD-E24D-3B52
      const button = dom.button(choice.name, () => onPick(choice.power));
      button.setAttribute("aria-pressed", String(choice.pressed));
      return button;
    }));
    return group;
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
    // uses-cert: stamp GOLD F5D3-47C3-6210-E4B7
    bind() {
      const { state } = this.context;
      // uses-cert: stamp GOLD 987F-4DC8-162B-D99B
      state.on(["profile"], () => this.drawSound());
      // uses-cert: stamp GOLD B158-8FBA-ADE8-648F
      state.on(["mixer", "toslink"], () => this.drawMixer());
      // uses-cert: stamp GOLD A2E6-A064-2538-E3C7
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
      // uses-cert: stamp GOLD E386-6032-9B6A-93FD
      dom.fill(dom.byId("sound-sources"), DR.soundSources().map((source) => {
        const button = dom.button(TEXT.sources[source],
          // uses-cert: stamp GOLD F692-6627-4E82-785D
          () => put(DR.withSource(profile, source)));
        button.setAttribute("aria-pressed",
          String(profile.active_source === source));
        return button;
      }));
      // uses-cert: stamp GOLD 8A9B-0847-A6D5-BA0C
      dom.fill(dom.byId("sound-eq"), DR.eqBands(profile).map((band) =>
        slider(levelName(band.name, band.gain), { min: LIMITS.eqMinDb,
          max: LIMITS.eqMaxDb, step: LIMITS.eqStepDb, value: band.gain,
          locked: band.locked },
        // uses-cert: stamp GOLD 0A46-9C6A-A6F1-8FB5
        (db) => put(DR.withBandGain(profile, band.index, db)))));
    }

    // One block per strip: its level, its mute when it has one, and the
    // switch of the optical output once its power was read.
    // uses-cert: stamp GOLD ED7F-5495-34D8-CEE0
    drawMixer() {
      // uses-cert: stamp GOLD 6D59-7432-1529-FFB6
      const put = (strip, change) => this.write({ method: "PUT",
        path: PATHS.mixer, body: DR.mixerChange(strip, change),
        status: "outputs-status", read: "mixer" });
      const strips = DR.mixerStrips(this.context.state.get("mixer"));
      const choices = DR.toslinkChoices(this.context.state.get("toslink"));
      // uses-cert: stamp GOLD E41F-6DD0-C51E-0041
      dom.fill(dom.byId("mixer-strips"), strips.map((strip) => {
        const block = dom.make("div", "", "card");
        block.append(strip.adjustable ? slider(levelName(strip.name,
          strip.level), { min: strip.min, max: strip.max,
          step: LIMITS.mixerStepDb, value: strip.level, locked: false },
        // uses-cert: stamp GOLD A1EF-2A1B-B10D-0A52
        (db) => put(strip, { level_db: db })) :
          dom.make("p", `${strip.name}: ${TEXT.fixed}`));
        if (strip.id === "toslink" && choices.length > 0) {
          block.append(powerSwitch(choices,
            // uses-cert: stamp GOLD 1A6B-B2BE-DBE4-EFEA
            (power) => this.switchToslink(power)));
        }
        if (strip.mutable) {
          // uses-cert: stamp GOLD 57C8-2D83-56D1-390C
          block.append(dom.button(TEXT.mute, () => put(strip,
            { muted: !strip.muted }), strip.muted ? "on-air" : ""));
        }
        return block;
      }));
    }

    // Switches the optical output, then reads its power and the mixer,
    // whose optical strip follows it.
    // uses-cert: stamp GOLD 6100-F795-5F5F-BDAD
    async switchToslink(power) {
      await this.write({ method: "PUT", path: PATHS.toslink,
        body: DR.toslinkPowerBody(power), status: "outputs-status",
        read: "toslink" });
      await this.context.reader.refresh("mixer");
    }

    // The time left and one row per length, then cancel.
    // uses-cert: stamp GOLD 8724-9C34-4EAE-6B40
    drawTimer() {
      // uses-cert: stamp GOLD 1DAF-F554-843A-F4F0
      const post = (body) => this.write({ path: PATHS.sleep, body,
        status: "timer-status", read: "sleep" });
      dom.say("timer-state", DR.sleepText(this.context.state.get("sleep")));
      // uses-cert: stamp GOLD EEC0-00AA-CCE8-5665
      const rows = DR.sleepChoices().map((minutes) => dom.button(
        // uses-cert: stamp GOLD 3E46-4719-1632-C33E
        `${minutes} ${TEXT.minutes}`, () => post(DR.sleepBody(minutes)),
        "row-button"));
      // uses-cert: stamp GOLD E1B8-9948-3427-E244
      rows.push(dom.button(TEXT.cancel, () => post(DR.sleepCancelBody()),
        "row-button danger"));
      // uses-cert: stamp GOLD CC4E-5DE9-D793-65D3
      dom.fill(dom.byId("timer-choices"), rows.map((button) => {
        const item = dom.make("li");
        item.append(button);
        return item;
      }));
    }
  };
}
