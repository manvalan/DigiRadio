// uses-cert: stamp-file GOLD 7457-00AA-7540-6019
// The speaker, Wi-Fi and password sheets of the Radio screen. Names of
// speakers and networks come from strangers: they are only shown as text.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const PATHS = DR.paths;
  const TIMES = DR.radioTimes;
  const TEXT = DR.setupText;
  const dom = DR.dom;

  // A list row holding one button.
  // uses-cert: stamp GOLD 3978-B727-A4D3-2D3C
  function rowOf(button) {
    const item = dom.make("li");
    item.append(button);
    return item;
  }

  // Draws the three sheets and sends their commands.
  DR.SetupSheets = class SetupSheets {
    // context holds api, poller, reader and state.
    // uses-cert: stamp GOLD A46C-93BC-F0AD-1FAF
    constructor(context) {
      this.context = context;
    }

    // Connects the buttons and the drawing.
    // uses-cert: stamp GOLD 0645-0AF3-0875-74E4
    bind() {
      const { state } = this.context;
      // uses-cert: stamp GOLD F049-14F7-8E5E-DD9B
      state.on(["speaker", "savedSpeaker"], () => this.drawSpeaker());
      // uses-cert: stamp GOLD 344D-40AE-0FEF-6D8F
      dom.byId("wifi-scan").addEventListener("click", () => this.scanWifi());
      // uses-cert: stamp GOLD 83C0-B681-BE39-B665
      dom.byId("wifi-join").addEventListener("click", () => this.joinWifi());
      dom.byId("password-save").addEventListener("click",
        // uses-cert: stamp GOLD 2E70-1249-BF29-0EFC
        () => this.savePassword());
      dom.say("wifi-warning", TEXT.wifiWarning);
      dom.say("password-warning", TEXT.passwordPlain);
    }

    // A slow command with the reads held; says its outcome.
    // uses-cert: stamp GOLD 5626-539C-28A7-7CC8
    async slow(path, body, timeoutMs) {
      const { api, poller } = this.context;
      // uses-cert: stamp GOLD 8586-4993-8512-EF10
      const answer = await poller.during(() =>
        api.post(path, body, timeoutMs));
      dom.say("speaker-status", answer.ok ? "" : DR.reasonOf(answer));
      return answer;
    }

    // State, saved speaker and the commands that fit them.
    // uses-cert: stamp GOLD 679B-D778-FF08-CEEF
    drawSpeaker() {
      const { state } = this.context;
      const saved = DR.savedSpeaker(state.get("savedSpeaker"));
      dom.say("speaker-state", DR.speakerState(state.get("speaker")));
      dom.say("speaker-saved", saved ? `${TEXT.saved}: ${saved.name}` : "");
      // uses-cert: stamp GOLD E31A-5384-8E30-C3EC
      const act = (path) => () => this.speakerCommand(path);
      // uses-cert: stamp GOLD C532-45CE-043F-3159
      const buttons = [dom.button(TEXT.scan, () => this.scanSpeakers(),
        "row-button"), dom.button(TEXT.disconnect, act(PATHS.btDisconnect),
        "row-button")];
      if (saved) {
        buttons.splice(1, 0, dom.button(TEXT.reconnect,
          act(PATHS.btReconnect), "row-button"), dom.button(TEXT.forget,
          // uses-cert: stamp GOLD 48E6-3809-F6D1-91C3
          () => this.forgetSpeaker(), "row-button danger"));
      }
      dom.fill(dom.byId("speaker-actions"), buttons.map(rowOf));
    }

    // Reconnect or disconnect, then the state again.
    // uses-cert: stamp GOLD 79F7-EEAB-4848-DFFF
    async speakerCommand(path) {
      await this.slow(path, {}, TIMES.btConnectMs);
      await this.context.reader.refreshAll(["speaker", "savedSpeaker"]);
    }

    // Forgets the saved speaker.
    // uses-cert: stamp GOLD 0A22-D4AE-6A44-86B4
    async forgetSpeaker() {
      const answer = await this.context.api.remove(PATHS.btSpeaker);
      dom.say("speaker-status", answer.ok ? "" : DR.reasonOf(answer));
      await this.context.reader.refresh("savedSpeaker");
    }

    // Looks for speakers nearby and lists them; a tap connects one.
    // uses-cert: stamp GOLD 817A-5BC3-BE0C-4630
    async scanSpeakers() {
      dom.say("speaker-status", TEXT.scanning);
      const answer = await this.slow(PATHS.btScan, DR.speakerScanBody(),
        TIMES.btScanMs);
      const found = answer.ok ? DR.scannedSpeakers(answer.data) : [];
      // uses-cert: stamp GOLD 8FF2-46CC-C3D8-F572
      dom.fill(dom.byId("speaker-found"), found.map((device) =>
        // uses-cert: stamp GOLD 33CF-886C-CE65-CA41
        rowOf(dom.button(device.name, async () => {
          await this.slow(PATHS.btConnect, DR.speakerConnectBody(device),
            TIMES.btConnectMs);
          await this.context.reader.refreshAll(["speaker", "savedSpeaker"]);
        }, "row-button"))));
      if (answer.ok && found.length === 0) {
        dom.say("speaker-status", TEXT.noDevices);
      }
    }

    // Lists the networks nearby; a tap puts the name in the form.
    // uses-cert: stamp GOLD 88F4-0C09-2B4D-1F57
    async scanWifi() {
      // uses-cert: stamp GOLD A592-F4FE-3F5A-E48B
      const answer = await this.context.poller.during(() =>
        this.context.api.post(PATHS.wifiScan, {}, TIMES.wifiScanMs));
      dom.say("wifi-status", answer.ok ? "" : DR.reasonOf(answer));
      const networks = answer.ok ? DR.scannedNetworks(answer.data) : [];
      // uses-cert: stamp GOLD BBFA-CE98-2F47-FC93
      dom.fill(dom.byId("wifi-networks"), networks.map((network) =>
        // uses-cert: stamp GOLD 5408-3E6E-7809-74E0
        rowOf(dom.button(network.ssid, () => {
          dom.byId("wifi-ssid").value = network.ssid;
          dom.byId("wifi-password").focus();
        }, "row-button"))));
    }

    // Sends the network the form holds.
    // uses-cert: stamp GOLD 83E2-17F7-6A15-3E01
    async joinWifi() {
      const ssid = dom.byId("wifi-ssid").value;
      const field = dom.byId("wifi-password");
      if (!ssid || !DR.wifiPasswordFits(field.value)) {
        dom.say("wifi-status", TEXT.wifiBad);
        return;
      }
      const answer = await this.context.api.post(PATHS.wifi,
        DR.wifiBody(ssid, field.value));
      field.value = "";
      dom.say("wifi-status", answer.ok ? "" : DR.reasonOf(answer));
    }

    // Sends the password and empties both fields at once: the page keeps
    // no copy of it, not even in the document.
    // uses-cert: stamp GOLD ABEA-7F9B-6BF3-1E57
    async savePassword() {
      const current = dom.byId("password-current");
      const next = dom.byId("password-new");
      const body = DR.passwordBody(current.value, next.value);
      const fits = DR.passwordFits(next.value);
      current.value = "";
      next.value = "";
      if (!fits) {
        dom.say("password-status", TEXT.passwordShort);
        return;
      }
      const answer = await this.context.api.post(PATHS.password, body);
      dom.say("password-status", DR.passwordOutcome(answer));
    }
  };
}
