// uses-cert: stamp-file GOLD 8309-7C76-3576-2087
// The maintenance password of the Radio screen (P12b): it goes to POST
// /api/maintenance/ble-password and nowhere else. The page never keeps it:
// not in storage, not in the document after sending, not in a log.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const LIMITS = DR.radioLimits;
  const TEXT = DR.setupText;
  const TIMES = DR.radioTimes;

  // True when the length fits the rule of ble_maint (12 to 63).
  // uses-cert: stamp GOLD 1AD4-0CF7-165D-92D9
  DR.passwordFits = (password) =>
    typeof password === "string" &&
    password.length >= LIMITS.passwordMin &&
    password.length <= LIMITS.passwordMax;

  // The body: the current password only when one was typed.
  // uses-cert: stamp GOLD CC5B-1E39-DCBA-3702
  DR.passwordBody = (current, next) =>
    (current ? { current, password: next } : { password: next });

  // "Troppi tentativi. Riprova tra 30 s" from retry_after_ms.
  // uses-cert: stamp GOLD 0EF3-DCA3-9273-DD8C
  function waitText(data) {
    const ms = Number((data || {}).retry_after_ms);
    const seconds = Number.isFinite(ms) ?
      Math.ceil(ms / TIMES.msPerSecond) : 0;
    return `${TEXT.passwordWait} ${seconds} ${TEXT.seconds}`;
  }

  // What the person reads after the answer.
  // uses-cert: stamp GOLD 9B77-2D2C-E8F6-E81B
  DR.passwordOutcome = (answer) => {
    if (answer.ok) {
      return TEXT.passwordStored;
    }
    if (answer.reason === DR.radioWords.wait) {
      return waitText(answer.data);
    }
    return TEXT.passwordReasons[answer.reason] || DR.reasonOf(answer);
  };
}
