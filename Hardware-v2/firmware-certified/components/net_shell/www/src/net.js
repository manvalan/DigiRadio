// uses-cert: stamp-file GOLD A6B5-4146-3E93-8704
// Requests that always end: a silence longer than the timeout aborts them.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD D2A8-C49E-B7E1-EA27
  async function chunks(response, onChunk) {
    const reader = response.body.getReader();
    for (let part = await reader.read(); !part.done;
      part = await reader.read()) {
      onChunk(part.value);
    }
  }

  // uses-cert: stamp GOLD 7F6F-7404-2ABF-5C2A
  function join(parts, length) {
    const bytes = new Uint8Array(length);
    // uses-cert: stamp GOLD D5E6-F5EA-5059-D42B
    parts.reduce((at, part) => {
      bytes.set(part, at);
      return at + part.length;
    }, 0);
    return bytes;
  }

  // At most `limit` bytes of the body; `seen` hears every chunk.
  // uses-cert: stamp GOLD 9E45-F81B-CC52-1807
  async function readBody(response, limit, seen) {
    const parts = [];
    let length = 0;
    // uses-cert: stamp GOLD 6135-F359-77AA-8B15
    await chunks(response, (part) => {
      length += part.length;
      if (length > limit) {
        throw new DR.UpdateError("La risposta del sito è troppo grande.");
      }
      parts.push(part);
      seen(length);
    });
    return join(parts, length);
  }

  // An abort signal that fires after timeoutMs without a call of alive().
  // uses-cert: stamp GOLD 377E-1EA8-A1B6-DAB3
  function watchdog(timeoutMs) {
    const abort = new AbortController();
    let timer;
    // uses-cert: stamp GOLD F44D-3362-7217-AEF8
    const alive = () => {
      clearTimeout(timer);
      // uses-cert: stamp GOLD 7E21-EAB2-C189-567B
      timer = setTimeout(() => abort.abort(), timeoutMs);
    };
    // uses-cert: stamp GOLD 7A40-7DD7-654A-D050
    const stop = () => {
      clearTimeout(timer);
      abort.abort();
    };
    alive();
    return { signal: abort.signal, alive, stop };
  }

  // True when the request got an answer, even one the page cannot read
  // (mode no-cors).
  // uses-cert: stamp GOLD C3B2-A16E-DEBC-8292
  DR.reach = async (fetchImpl, request) => {
    const guard = watchdog(request.timeoutMs);
    try {
      await fetchImpl(request.url,
        { ...request.options, signal: guard.signal });
      return true;
    } catch (error) {
      return false;
    } finally {
      guard.stop();
    }
  };

  // Resolves to { status, bytes }. `request` holds url, options, limit,
  // timeoutMs and, optionally, onProgress(bytesSoFar).
  // uses-cert: stamp GOLD 79E2-7B74-09B6-D065
  DR.exchange = async (fetchImpl, request) => {
    const guard = watchdog(request.timeoutMs);
    try {
      const response = await fetchImpl(request.url,
        { ...request.options, signal: guard.signal });
      // uses-cert: stamp GOLD EE8D-E71B-1301-2F18
      const bytes = await readBody(response, request.limit, (length) => {
        guard.alive();
        // uses-cert: stamp GOLD 03B9-467E-96E8-14B9
        (request.onProgress || (() => {}))(length);
      });
      return { status: response.status, bytes };
    } finally {
      guard.stop();
    }
  };
}
