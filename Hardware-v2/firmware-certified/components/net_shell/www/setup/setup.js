// uses-cert: stamp-file GOLD AA80-84BB-DFAA-8E88
// Sends the network typed in the form to the radio. A placeholder: it has
// no list of the networks.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const savedText = "Salvato.";
  const failedText = "Non salvato: controlla i dati e riprova.";

  // A request that never arrives counts as refused.
  // uses-cert: stamp GOLD F7A9-7775-CE37-9CDA
  async function save(network) {
    const request = {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(network),
    };
    const answer = await fetch("/api/wifi", request)
      // uses-cert: stamp GOLD 1B5E-D005-2A6E-8385
      .catch(() => ({ ok: false }));
    return answer.ok ? savedText : failedText;
  }

  // uses-cert: stamp GOLD A0A8-78F4-1B10-38E7
  async function submit(event) {
    event.preventDefault();
    // uses-cert: stamp GOLD 5B53-B4D9-5AA3-5814
    const value = (id) => document.getElementById(id).value;
    document.getElementById("status").textContent =
      await save({ ssid: value("ssid"), password: value("password") });
  }

  document.getElementById("wifi").addEventListener("submit", submit);
  DR.setup = { save };
}
