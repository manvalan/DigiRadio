// uses-cert: stamp-file GOLD D6E1-6B64-648E-DBB7
/// @file
/// The setup page: list the networks nearby and save the chosen one. Names
/// of networks are written by strangers, so they are only ever shown as text.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const SETUP = DR.setupConfig;

  /** Shows one line to the person. */
  // uses-cert: stamp GOLD E055-9547-5DA2-D897
  function showMessage(text) {
      document.getElementById("status").textContent = text;
  }

  /** Puts a network in the form, ready for its password. */
  // uses-cert: stamp GOLD 031D-74EF-5E11-F156
  function pickNetwork(ssid) {
      document.getElementById("ssid").value = ssid;
      document.getElementById("password").focus();
  }

  /** One entry of the list: a button named after the network. */
  // uses-cert: stamp GOLD 1A01-1F39-C11B-96BE
  function networkEntry(network) {
      const button = document.createElement("button");
      button.type = "button";
      button.textContent = `${network.ssid} (${network.rssi_dbm} dBm)`;
      // uses-cert: stamp GOLD C651-B698-486E-D8F2
      button.addEventListener("click", () => pickNetwork(network.ssid));
      const entry = document.createElement("li");
      entry.appendChild(button);
      return entry;
  }

  /** Replaces the list with the networks of a scan. */
  // uses-cert: stamp GOLD 751E-800C-E932-8214
  function showNetworks(networks) {
      const list = document.getElementById("networks");
      list.replaceChildren(...networks.map(networkEntry));
      showMessage(networks.length > 0 ? SETUP.pick : SETUP.noNetworks);
  }

  /** Asks again later while the radio is busy joining. */
  // uses-cert: stamp GOLD 1C93-626C-0A51-5600
  function retryScan(retriesLeft) {
      // uses-cert: stamp GOLD 987F-7278-17DD-923B
      setTimeout(() => requestScan(retriesLeft - 1), SETUP.retryDelayMs);
  }

  /** Asks the radio for the networks and shows them. */
  // uses-cert: stamp GOLD 6314-9874-3FDA-CD07
  async function requestScan(retriesLeft = SETUP.scanRetries) {
      showMessage(SETUP.scanning);
      try {
          const response = await fetch(SETUP.scanPath, { method: "POST" });
          if (response.status === SETUP.busyStatus && retriesLeft > 0) {
              retryScan(retriesLeft);
          } else if (response.ok) {
              showNetworks((await response.json()).networks);
          } else {
              showMessage(SETUP.scanFailed);
          }
      } catch {
          showMessage(SETUP.scanFailed);
      }
  }

  /** What to say of a save the radio refused. */
  // uses-cert: stamp GOLD CA93-C63A-301B-3B4A
  async function refusalText(response) {
      if (response.status === SETUP.busyStatus) {
          return SETUP.busy;
      }
      // uses-cert: stamp GOLD 3665-0FE0-D6C2-B096
      const answer = await response.json().catch(() => ({}));
      return SETUP.reasons[answer.reason] || SETUP.failed;
  }

  /** Sends the network of the form to the radio. */
  // uses-cert: stamp GOLD 0E4E-2A67-C6B0-2151
  function postNetwork() {
      const body = JSON.stringify({
          ssid: document.getElementById("ssid").value,
          password: document.getElementById("password").value,
      });
      const headers = { "Content-Type": "application/json" };
      return fetch(SETUP.savePath, { method: "POST", headers, body });
  }

  /** Saves the form and says how it went. */
  // uses-cert: stamp GOLD 0D79-951D-4D15-D261
  async function saveNetwork(event) {
      event.preventDefault();
      showMessage(SETUP.saving);
      try {
          const response = await postNetwork();
          if (response.ok) {
              document.getElementById("password").value = "";
              showMessage(SETUP.saved);
          } else {
              showMessage(await refusalText(response));
          }
      } catch {
          showMessage(SETUP.noAnswer);
      }
  }

  document.getElementById("wifi").addEventListener("submit", saveNetwork);
  document.getElementById("rescan")
      // uses-cert: stamp GOLD 2FE2-60BF-C1F9-ECCC
      .addEventListener("click", () => requestScan());
  requestScan();
}
