// uses-cert: stamp-file GOLD F01C-9F4E-9E51-4504
// The Stations screen: one list with filter and search, the manual tuning
// sheet, and the station that plays stored with one tap.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const PATHS = DR.paths;
  const TIMES = DR.radioTimes;
  const TEXT = DR.stationsText;
  const dom = DR.dom;

  // Draws the stored stations and sends their commands.
  DR.StationsScreen = class StationsScreen {
    // context holds api, poller, reader and state.
    // uses-cert: stamp GOLD 7A2E-EF2A-B64A-C609
    constructor(context) {
      this.context = context;
      this.filter = "all";
    }

    // Connects the search, the filters, the buttons and the drawing.
    // uses-cert: stamp GOLD 20FC-22A3-CF8A-8E5B
    bind() {
      // uses-cert: stamp GOLD CC73-CEFA-2098-3E9E
      dom.byId("station-search").addEventListener("input", () => this.draw());
      // uses-cert: stamp GOLD 7649-BEA4-FA3F-990C
      dom.byId("station-add").addEventListener("click", () => this.addNow());
      dom.byId("manual-tune").addEventListener("click",
        // uses-cert: stamp GOLD 578C-846C-E240-339D
        () => this.manualTune());
      dom.byId("seek-up").addEventListener("click",
        // uses-cert: stamp GOLD 5E08-CA1D-4E23-CA9E
        () => this.seek(DR.radioWords.up));
      dom.byId("seek-down").addEventListener("click",
        // uses-cert: stamp GOLD 9E99-BA23-4269-94D0
        () => this.seek(DR.radioWords.down));
      // uses-cert: stamp GOLD 3989-5E09-50A0-E088
      this.context.state.on(["stations", "status"], () => this.draw());
      this.drawFilters();
    }

    // The segmented control of the bands.
    // uses-cert: stamp GOLD 924F-CC75-0E0C-F6F8
    drawFilters() {
      // uses-cert: stamp GOLD 8EE3-1608-9E41-765B
      const buttons = Object.entries(TEXT.filters).map(([filter, name]) => {
        // uses-cert: stamp GOLD CAF6-203E-E3D9-D072
        const button = dom.button(name, () => {
          this.filter = filter;
          this.drawFilters();
          this.draw();
        });
        button.setAttribute("aria-pressed", String(filter === this.filter));
        return button;
      });
      dom.fill(dom.byId("station-filters"), buttons);
    }

    // The list, as filter and search leave it.
    // uses-cert: stamp GOLD 9D74-9944-DE9C-BBC5
    draw() {
      const { state } = this.context;
      const stations = (state.get("stations") || {}).stations || [];
      const shown = DR.visibleStations(stations, this.filter,
        dom.byId("station-search").value);
      dom.fill(dom.byId("station-list"),
        // uses-cert: stamp GOLD DB86-F899-5DFC-0312
        shown.map((item) => this.entry(item, stations.length)));
      const empty = stations.length === 0 ? TEXT.empty : TEXT.noMatch;
      dom.say("stations-status", shown.length === 0 ? empty : "");
    }

    // One row: the name tunes it; up, down and remove act on its place.
    // uses-cert: stamp GOLD 2079-BAA2-F808-4181
    entry({ station, index }, count) {
      const row = dom.make("li");
      const playing = DR.isPlaying(station, this.context.state.get("status"));
      // uses-cert: stamp GOLD D9E1-40AB-8FD9-9F97
      const name = dom.button(station.name, () => this.tune(index),
        playing ? "row-button on-air" : "row-button");
      name.setAttribute("aria-label",
        `${station.name}, ${DR.stationDetail(station)}`);
      row.append(name,
        // uses-cert: stamp GOLD 693D-1D73-4631-44CA
        dom.button(TEXT.up, () => this.move(index, -1, count)),
        // uses-cert: stamp GOLD 1757-D6CB-8E15-2A7C
        dom.button(TEXT.down, () => this.move(index, 1, count)),
        // uses-cert: stamp GOLD 3D99-EDE7-D021-E8EC
        dom.button(TEXT.remove, () => this.change(PATHS.stationsRemove,
          { index }), "danger"));
      return row;
    }

    // Sends a command, says its outcome and reads back what it changed.
    // uses-cert: stamp GOLD FFB8-C9DE-CE8F-43A9
    async change(path, body, timeoutMs = TIMES.commandMs) {
      const answer = await this.context.api.post(path, body, timeoutMs);
      dom.say("stations-status", answer.ok ? "" : DR.reasonOf(answer));
      await this.context.reader.refreshAll(["stations", "status"]);
      return answer;
    }

    // Listens to a stored station: it powers the audio on, as in the app.
    // uses-cert: stamp GOLD BF8A-5BA9-53D5-C292
    async tune(index) {
      await this.change(PATHS.stationsTune, { index }, TIMES.tuneDabMs);
      await this.context.reader.refresh("health");
    }

    // Moves a station one place, when there is a place.
    // uses-cert: stamp GOLD 3B26-3FD4-07D6-9530
    async move(index, step, count) {
      const request = DR.moveRequest(index, step, count);
      if (request) {
        await this.change(PATHS.stationsReorder, request);
      }
    }

    // Stores what plays now.
    // uses-cert: stamp GOLD 3080-DD11-0F9C-BE78
    async addNow() {
      const { state } = this.context;
      const station = DR.stationOfNow(state.get("status"),
        state.get("services"));
      if (station) {
        await this.change(PATHS.stations, station);
      }
    }

    // Tunes the FM frequency typed in the manual sheet.
    // uses-cert: stamp GOLD 54E5-6C5F-9934-F0CD
    async manualTune() {
      const khz = DR.fmKhzOf(dom.byId("manual-frequency").value);
      if (khz === null) {
        dom.say("manual-status", TEXT.badFrequency);
        return;
      }
      const answer = await this.change(PATHS.tunerTune, DR.fmTuneBody(khz));
      dom.say("manual-status", answer.ok ? "" : DR.reasonOf(answer));
    }

    // Seeks the next station up or down; the reads wait for it.
    // uses-cert: stamp GOLD 4B6F-7552-FF7E-75D0
    async seek(direction) {
      dom.say("manual-status", TEXT.seeking);
      // uses-cert: stamp GOLD DA5A-8C9E-4DE8-A884
      const answer = await this.context.poller.during(() =>
        this.change(PATHS.tunerSeek, DR.seekBody(direction), TIMES.seekMs));
      dom.say("manual-status", answer.ok ? "" : DR.reasonOf(answer));
    }
  };
}
