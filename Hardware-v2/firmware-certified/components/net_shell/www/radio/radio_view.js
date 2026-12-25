// uses-cert: stamp-file GOLD 096B-70AA-4E41-58A3
// The Radio screen: the card of the apparatus, its battery and the
// diagnostics sheet. Everything here only reads.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const dom = DR.dom;

  // Draws the radio's card from version, health and battery.
  DR.RadioScreen = class RadioScreen {
    // context holds reader and state.
    // uses-cert: stamp GOLD FDA0-4287-0D91-D8C4
    constructor(context) {
      this.context = context;
    }

    // Draws on every change of what the card shows.
    // uses-cert: stamp GOLD 6410-E62C-A94C-B42D
    bind() {
      const { state } = this.context;
      // uses-cert: stamp GOLD D1E6-AE6B-76A4-1BC0
      state.on(["version", "health"], () => this.drawCard());
      // uses-cert: stamp GOLD FCE0-12AA-0C46-F76F
      state.on(["battery"], () => dom.say("battery-line",
        DR.batteryText(state.get("battery"))));
      // uses-cert: stamp GOLD CCEB-E45A-2A0A-C320
      state.on(["diag"], () => this.drawDiag());
    }

    // Name, state and the lines the radio gave.
    // uses-cert: stamp GOLD 4C91-DE44-3F1A-6BEF
    drawCard() {
      const { state } = this.context;
      const card = DR.radioSummary(state.get("version"), state.get("health"));
      dom.say("radio-name", card.name);
      dom.say("radio-state", card.trial ?
        `${card.state}${DR.listenText.separator}${DR.radioText.trial}` :
        card.state);
      // uses-cert: stamp GOLD A5D7-CFE0-2374-D0A4
      dom.fill(dom.byId("radio-rows"), card.rows.flatMap(([name, value]) =>
        [dom.make("dt", name), dom.make("dd", value)]));
    }

    // The checks of the last diagnosis.
    // uses-cert: stamp GOLD 57E0-0F85-C7B7-99D3
    drawDiag() {
      const diag = this.context.state.get("diag");
      dom.say("diag-summary", DR.diagSummary(diag));
      // uses-cert: stamp GOLD 6220-0181-F3A5-71D8
      dom.fill(dom.byId("diag-rows"), DR.diagRows(diag).map((row) => {
        const item = dom.make("li");
        const text = dom.make("div", "", "grow");
        text.append(dom.make("p", row.name),
          dom.make("p", row.detail, "muted"));
        item.append(text, dom.make("span", row.state,
          row.failed ? "danger" : "muted"));
        return item;
      }));
    }

    // Reads the diagnosis when its sheet opens.
    // uses-cert: stamp GOLD 9767-5CE0-B7CE-4517
    openDiag() {
      return this.context.reader.refresh("diag");
    }
  };
}
