// uses-cert: stamp-file GOLD 250A-EDE0-CFA5-742C
// The Listen screen: what plays, the one big button and the volume.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const PATHS = DR.paths;
  const TIMES = DR.radioTimes;
  const WORDS = DR.radioWords;
  const dom = DR.dom;

  // Draws the screen from the state and sends its commands.
  DR.ListenScreen = class ListenScreen {
    // context holds api, reader and state.
    // uses-cert: stamp GOLD 96B7-1A82-D87D-14E3
    constructor(context) {
      this.context = context;
    }

    // Connects the controls and the drawing.
    // uses-cert: stamp GOLD 3F4D-809E-341F-AC67
    bind() {
      const { state } = this.context;
      // uses-cert: stamp GOLD A8D6-7E03-DB59-971C
      dom.byId("listen").addEventListener("click", () => this.toggle());
      dom.byId("volume").addEventListener("change",
        // uses-cert: stamp GOLD E8FB-6CF3-220E-2A9E
        (event) => this.setVolume(Number(event.target.value)));
      // uses-cert: stamp GOLD 1B63-0D3D-036C-6784
      state.on(["status", "services", "health"], () => this.draw());
      // uses-cert: stamp GOLD 74DF-F9A7-68F8-8C38
      state.on(["profile"], () => this.drawVolume());
    }

    // One periodic read: the tuner, and its services on a new ensemble.
    // uses-cert: stamp GOLD E4DA-36C4-A561-EA36
    async readTuner() {
      const answer = await this.context.reader.refresh("status");
      const status = answer.ok ? answer.data : null;
      if (status && status.band === WORDS.dab && status.dab) {
        await this.readServices(status.dab.freq_index);
      }
    }

    // The service list of an ensemble, read once per ensemble.
    // uses-cert: stamp GOLD D002-5C66-852A-EE25
    async readServices(freqIndex) {
      const { api, state } = this.context;
      if (state.get("servicesOf") === freqIndex) {
        return;
      }
      const answer = await api.get(PATHS.tunerServices);
      if (answer.ok) {
        state.set("servicesOf", freqIndex);
        state.set("services", answer.data.services || []);
      }
    }

    // What plays and what the big button does.
    // uses-cert: stamp GOLD 3B4D-A227-8C48-14E7
    draw() {
      const { state } = this.context;
      const now = DR.nowPlaying(state.get("status"), state.get("services"));
      dom.say("now-title", now.title);
      dom.say("now-detail", now.detail);
      dom.say("now-extra", now.extra);
      const action = DR.listenAction(state.get("health"));
      const button = dom.byId("listen");
      button.textContent = action.label;
      button.disabled = action.action === "wait";
    }

    // The slider at the profile's volume.
    // uses-cert: stamp GOLD 46BA-B492-3FF8-7747
    drawVolume() {
      dom.byId("volume").value =
        DR.volumeOfProfile(this.context.state.get("profile"));
    }

    // Starts or stops listening, as the button says; the radio's answer
    // is read back from health.
    // uses-cert: stamp GOLD 1945-798B-8244-17A5
    async toggle() {
      const { api, state, reader } = this.context;
      const action = DR.listenAction(state.get("health")).action;
      const request = action === "stop" ? DR.stopRequest() :
        DR.listenRequest(state.get("status"));
      dom.say("listen-status", "");
      const answer = await api.post(request.path, request.body,
        TIMES.tuneDabMs);
      if (!answer.ok) {
        dom.say("listen-status", DR.reasonOf(answer));
      }
      await reader.refresh("health");
    }

    // The audio profile, read when not known yet; null if unreadable.
    // uses-cert: stamp GOLD 33BF-26D8-CC59-1452
    async profile() {
      const { state, reader } = this.context;
      if (!state.get("profile")) {
        await reader.refresh("profile");
      }
      return state.get("profile") || null;
    }

    // Writes the profile again with the new volume.
    // uses-cert: stamp GOLD F61C-ED8A-0335-5250
    async setVolume(slider) {
      const profile = await this.profile();
      if (!profile) {
        dom.say("listen-status", DR.reasonText.unreachable);
        return;
      }
      const next = DR.withVolume(profile, slider);
      const answer = await this.context.api.put(PATHS.profile, next);
      if (answer.ok) {
        this.context.state.set("profile", next);
      }
      dom.say("listen-status", answer.ok ? "" : DR.reasonOf(answer));
    }
  };
}
