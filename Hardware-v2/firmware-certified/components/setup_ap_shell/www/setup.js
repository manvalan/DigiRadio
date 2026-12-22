// uses-cert: stamp-file GOLD 9000-F1C6-22DA-4A9A
/// @file
/// The setup page: list the networks nearby and save the chosen one. Names
/// of networks are written by strangers, so they are only ever shown as text.

/** Shows one line to the person. */
// uses-cert: stamp GOLD 3BB1-92F7-B887-0EE2
function showMessage(text) {
    document.getElementById("message").textContent = text;
}

/** Puts a network in the form, ready for its password. */
// uses-cert: stamp GOLD 8732-847F-8E2A-9C1E
function pickNetwork(ssid) {
    document.getElementById("ssid").value = ssid;
    document.getElementById("password").focus();
}

/** One entry of the list: a button named after the network. */
// uses-cert: stamp GOLD 2033-2655-1609-8D09
function networkEntry(network) {
    const button = document.createElement("button");
    button.type = "button";
    button.textContent = `${network.ssid} (${network.rssi_dbm} dBm)`;
    // uses-cert: stamp GOLD 31A6-CC18-EB8C-90C0
    button.addEventListener("click", () => pickNetwork(network.ssid));
    const entry = document.createElement("li");
    entry.appendChild(button);
    return entry;
}

/** Replaces the list with the networks of a scan. */
// uses-cert: stamp GOLD 0C9A-F41D-AD2E-083B
function showNetworks(networks) {
    const list = document.getElementById("networks");
    list.replaceChildren(...networks.map(networkEntry));
    showMessage(networks.length > 0 ? SETUP.pick : SETUP.noNetworks);
}

/** Asks again later while the radio is busy joining. */
// uses-cert: stamp GOLD CD8B-5CBD-45AF-E362
function retryScan(retriesLeft) {
    // uses-cert: stamp GOLD 7F79-C554-7EED-8738
    setTimeout(() => requestScan(retriesLeft - 1), SETUP.retryDelayMs);
}

/** Asks the radio for the networks and shows them. */
// uses-cert: stamp GOLD EF3E-5123-51D8-415D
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
// uses-cert: stamp GOLD 8156-B72D-C0C1-B10A
async function refusalText(response) {
    if (response.status === SETUP.busyStatus) {
        return SETUP.busy;
    }
    // uses-cert: stamp GOLD F7F2-DD01-8DEB-7A30
    const answer = await response.json().catch(() => ({}));
    return SETUP.reasons[answer.reason] || SETUP.failed;
}

/** Sends the network of the form to the radio. */
// uses-cert: stamp GOLD 9610-7D3E-A3BB-E81A
function postNetwork() {
    const body = JSON.stringify({
        ssid: document.getElementById("ssid").value,
        password: document.getElementById("password").value,
    });
    const headers = { "Content-Type": "application/json" };
    return fetch(SETUP.savePath, { method: "POST", headers, body });
}

/** Saves the form and says how it went. */
// uses-cert: stamp GOLD 7AB6-238E-DDD9-D65A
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

document.getElementById("setup").addEventListener("submit", saveNetwork);
document.getElementById("rescan")
    // uses-cert: stamp GOLD F8A9-C40A-26CE-3363
    .addEventListener("click", () => requestScan());
requestScan();
