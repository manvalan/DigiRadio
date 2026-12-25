// uses-cert: stamp-file GOLD ACC5-952D-8721-1E26
// The radio's routes, always through the queue and always with an end: a
// request that gets no answer in its time is aborted.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const TIMES = DR.radioTimes;
  const HTTP = DR.radioHttp;
  const WORDS = DR.radioWords;
  const LIMITS = DR.radioLimits;

  // An answer the page cannot use, with the radio's word for why.
  // uses-cert: stamp GOLD 9776-4B9D-4E2B-A133
  function failure(status, reason, data) {
    return { ok: false, status, reason, data };
  }

  // The chunks of a body in one array of bytes.
  // uses-cert: stamp GOLD C831-6D87-F774-1D33
  function joined(parts, length) {
    const bytes = new Uint8Array(length);
    let at = 0;
    for (const part of parts) {
      bytes.set(part, at);
      at += part.length;
    }
    return bytes;
  }

  // The JSON of a body, or undefined when it is not JSON.
  // uses-cert: stamp GOLD A9FA-93F6-7DBC-7099
  function parsed(text) {
    try {
      return JSON.parse(text);
    } catch (error) {
      return undefined;
    }
  }

  // The word an error body gives: "error" holds the code when there is
  // one ("reason" is then its detail); otherwise "reason" is the code, as
  // in {"status":"error","reason":"at_timeout"}.
  // uses-cert: stamp GOLD 18E8-4EED-A508-D1CC
  function reasonOf(data) {
    const body = data || {};
    const word = [body.error, body.reason]
      // uses-cert: stamp GOLD 90C7-FF49-D26C-76FC
      .find((value) => typeof value === "string");
    return word || WORDS.invalidReply;
  }

  // What fetch() gets for a request: JSON only when there is a body.
  // uses-cert: stamp GOLD 9D89-542A-720A-2240
  function optionsOf(request, signal) {
    const options = { method: request.method, signal, cache: "no-store" };
    if (request.body !== undefined) {
      options.body = JSON.stringify(request.body);
      options.headers = { "Content-Type": "application/json" };
    }
    return options;
  }

  // The body as text, refused past DR.radioLimits.replyBytes.
  // uses-cert: stamp GOLD 2DF4-F38E-CB8E-6D52
  async function bodyOf(response) {
    const reader = response.body.getReader();
    const parts = [];
    let length = 0;
    for (let part = await reader.read(); !part.done;
      part = await reader.read()) {
      length += part.value.length;
      if (length > LIMITS.replyBytes) {
        await reader.cancel();
        return undefined;
      }
      parts.push(part.value);
    }
    return new TextDecoder().decode(joined(parts, length));
  }

  // The answer of one response: ok with its data, or a failure.
  // uses-cert: stamp GOLD 339B-8A3F-CA27-44A6
  async function answerOf(response) {
    const text = response.body ? await bodyOf(response) : "";
    if (text === undefined) {
      return failure(response.status, WORDS.tooLarge);
    }
    const data = parsed(text);
    if (response.ok && data !== undefined) {
      return { ok: true, status: response.status, data };
    }
    const reason = response.ok ? WORDS.invalidReply : reasonOf(data);
    return failure(response.status, reason, data);
  }

  // One request, aborted after its time.
  // uses-cert: stamp GOLD 6C62-2B17-E53D-E04E
  async function exchange(fetchImpl, request) {
    const abort = new AbortController();
    // uses-cert: stamp GOLD 74E9-CC3E-ED7D-6C2F
    const timer = setTimeout(() => abort.abort(), request.timeoutMs);
    try {
      const response = await fetchImpl(request.path,
        optionsOf(request, abort.signal));
      return await answerOf(response);
    } catch (error) {
      return failure(HTTP.noAnswer, WORDS.unreachable);
    } finally {
      clearTimeout(timer);
    }
  }

  // The sentence for a failed answer, from DR.reasonText.
  // uses-cert: stamp GOLD 26BA-1462-5577-053C
  DR.reasonOf = (answer) =>
    DR.reasonText[answer.reason] || DR.unknownReason;

  // True when the firmware has the route in its table but not composed.
  // uses-cert: stamp GOLD DC52-46B8-3AA8-E832
  DR.isUnavailable = (answer) =>
    !answer.ok && answer.status === HTTP.unavailable &&
    answer.reason === WORDS.notComposed;

  // The radio, reached through fetchImpl one request at a time.
  DR.RadioApi = class RadioApi {
    // fetchImpl is window.fetch in the page and a fake in the tests.
    // uses-cert: stamp GOLD BEC4-7E7A-A463-19DD
    constructor(fetchImpl, queue) {
      this.fetchImpl = fetchImpl;
      this.queue = queue;
    }

    // A read: it never changes the radio.
    // uses-cert: stamp GOLD 5500-644B-FC2B-F37D
    get(path) {
      return this.call({ method: "GET", path, timeoutMs: TIMES.readMs });
    }

    // A command with a JSON body; timeoutMs for the slow ones.
    // uses-cert: stamp GOLD DDBD-6A8F-C6DA-2DB5
    post(path, body, timeoutMs = TIMES.commandMs) {
      return this.call({ method: "POST", path, body, timeoutMs });
    }

    // A whole object written again, as PUT does.
    // uses-cert: stamp GOLD 713A-E556-BA44-DE9A
    put(path, body) {
      return this.call({ method: "PUT", path, body,
        timeoutMs: TIMES.commandMs });
    }

    // A thing the radio forgets.
    // uses-cert: stamp GOLD E208-F468-5E65-3719
    remove(path) {
      return this.call({ method: "DELETE", path,
        timeoutMs: TIMES.commandMs });
    }

    // Any request, queued behind the others.
    // uses-cert: stamp GOLD FCD9-306E-AB39-52C6
    call(request) {
      // uses-cert: stamp GOLD 1EC3-6F76-A777-5373
      return this.queue.run(() => exchange(this.fetchImpl, request));
    }
  };
}
