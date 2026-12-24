// uses-cert: stamp-file GOLD A9F8-8844-7403-1252
/// @file
/// The setup page: list the networks nearby and save the chosen one. Names
/// of networks are written by strangers, so they are only ever shown as text.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const SETUP = DR.setupConfig;

  /** Shows one line to the person. */
  // uses-cert: stamp GOLD A16E-8191-4232-559D
  function showMessage(text) {
      document.getElementById("status").textContent = text;
  }

  /** Puts a network in the form, ready for its password. */
  // uses-cert: stamp GOLD DADD-5EAC-CB95-7442
  function pickNetwork(ssid) {
      document.getElementById("ssid").value = ssid;
      document.getElementById("password").focus();
  }

  /** One entry of the list: a button named after the network. */
  // uses-cert: stamp GOLD F654-D432-7062-0F79
  function networkEntry(network) {
      const button = document.createElement("button");
      button.type = "button";
      button.textContent = `${network.ssid} (${network.rssi_dbm} dBm)`;
      // uses-cert: stamp GOLD D12C-A600-198A-D9D6
      button.addEventListener("click", () => pickNetwork(network.ssid));
      const entry = document.createElement("li");
      entry.appendChild(button);
      return entry;
  }

  /** Replaces the list with the networks of a scan. */
  // uses-cert: stamp GOLD 8B9E-4FA7-AE00-316E
  function showNetworks(networks) {
      const list = document.getElementById("networks");
      list.replaceChildren(...networks.map(networkEntry));
      showMessage(networks.length > 0 ? SETUP.pick : SETUP.noNetworks);
  }

  /** Asks again later while the radio is busy joining. */
  // uses-cert: stamp GOLD 6F1F-1489-D3CB-7917
  function retryScan(retriesLeft) {
      // uses-cert: stamp GOLD FCCF-1F6E-E695-3AB3
      setTimeout(() => requestScan(retriesLeft - 1), SETUP.retryDelayMs);
  }

  /** Asks the radio for the networks and shows them. */
  // uses-cert: stamp GOLD D552-C087-9F04-7B49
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
  // uses-cert: stamp GOLD 4AEB-6DAE-DD6F-1B19
  async function refusalText(response) {
      if (response.status === SETUP.busyStatus) {
          return SETUP.busy;
      }
      // uses-cert: stamp GOLD 5694-0BF3-A261-741D
      const answer = await response.json().catch(() => ({}));
      return SETUP.reasons[answer.reason] || SETUP.failed;
  }

  /** Sends the network of the form to the radio. */
  // uses-cert: stamp GOLD 1678-F408-B547-9535
  function postNetwork() {
      const body = JSON.stringify({
          ssid: document.getElementById("ssid").value,
          password: document.getElementById("password").value,
      });
      const headers = { "Content-Type": "application/json" };
      return fetch(SETUP.savePath, { method: "POST", headers, body });
  }

  /** Saves the form and says how it went. */
  // uses-cert: stamp GOLD 080B-2BD9-1D40-20BC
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
      // uses-cert: stamp GOLD 1714-102D-5ACA-541E
      .addEventListener("click", () => requestScan());
  requestScan();
}
