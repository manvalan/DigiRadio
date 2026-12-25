// uses-cert: stamp-file GOLD 2B0B-76A8-240D-1BE3
// The maintenance password (P12b): the length rule, the body, every
// answer of ble_maint read as a sentence, and the guard's wait.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const DR = require("./radio_load.js")();

// uses-cert: stamp GOLD 527D-D55F-3A9D-3FBF
test("only 12 to 63 characters fit", () => {
  assert.deepStrictEqual(["x".repeat(11), "x".repeat(12), "x".repeat(63),
    "x".repeat(64), undefined].map(DR.passwordFits),
  [false, true, true, false, false]);
});

// uses-cert: stamp GOLD 55DB-2EC4-4286-55E5
test("the current password goes only when typed", () => {
  assert.deepStrictEqual(DR.passwordBody("", "nuova-password"),
    { password: "nuova-password" });
  assert.deepStrictEqual(DR.passwordBody("vecchia", "nuova-password"),
    { current: "vecchia", password: "nuova-password" });
});

// uses-cert: stamp GOLD 6F38-E2BE-D237-8F3E
test("each answer of the endpoint has its sentence", () => {
  // uses-cert: stamp GOLD CDE0-8E58-A143-A3E4
  const failed = (reason, data) => DR.passwordOutcome({ ok: false,
    status: 409, reason, data });
  assert.strictEqual(DR.passwordOutcome({ ok: true, status: 200,
    data: { status: "stored" } }), "Password impostata.");
  assert.match(failed("password_already_set"), /scrivi quella attuale/);
  assert.match(failed("wrong_current"), /non è giusta/);
  assert.strictEqual(failed("wait", { retry_after_ms: 29001 }),
    "Troppi tentativi. Riprova tra 30 s");
  assert.strictEqual(failed("wait", {}),
    "Troppi tentativi. Riprova tra 0 s");
  assert.strictEqual(failed("unreachable"), DR.reasonText.unreachable);
  assert.strictEqual(failed("something_new"), "Non riuscito.");
});

// uses-cert: stamp GOLD 838B-E2CF-491B-91FE
test("no sentence holds the password", () => {
  const secret = "una-password-lunga";
  const outcomes = ["password_already_set", "wrong_current", "wait",
    // uses-cert: stamp GOLD 4843-CB08-2920-DCB4
    "password_invalid"].map((reason) => DR.passwordOutcome({ ok: false,
    reason, data: { password: secret } }));
  // uses-cert: stamp GOLD EE8B-A9F3-C7C2-B3D9
  outcomes.forEach((text) => assert.doesNotMatch(text, /una-password/));
});
