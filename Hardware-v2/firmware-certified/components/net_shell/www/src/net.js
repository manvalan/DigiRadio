// uses-cert: stamp-file GOLD F9FC-4BBC-CD93-F246
// Requests that always end: a silence longer than the timeout aborts them.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD 0471-22B5-55C0-EC14
  async function chunks(response, onChunk) {
    const reader = response.body.getReader();
    for (let part = await reader.read(); !part.done;
      part = await reader.read()) {
      onChunk(part.value);
    }
  }

  // uses-cert: stamp GOLD 8332-46B5-1B38-5AD3
  function join(parts, length) {
    const bytes = new Uint8Array(length);
    // uses-cert: stamp GOLD FCBC-8BA6-2634-86DD
    parts.reduce((at, part) => {
      bytes.set(part, at);
      return at + part.length;
    }, 0);
    return bytes;
  }

  // At most `limit` bytes of the body; `seen` hears every chunk.
  // uses-cert: stamp GOLD 0A55-8962-2F91-C671
  async function readBody(response, limit, seen) {
    const parts = [];
    let length = 0;
    // uses-cert: stamp GOLD 2960-1E5A-F924-81BE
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
  // uses-cert: stamp GOLD 62CF-C959-A725-73F1
  function watchdog(timeoutMs) {
    const abort = new AbortController();
    let timer;
    // uses-cert: stamp GOLD A465-414F-0555-5EE0
    const alive = () => {
      clearTimeout(timer);
      // uses-cert: stamp GOLD 8C52-FB92-0048-2A8D
      timer = setTimeout(() => abort.abort(), timeoutMs);
    };
    // uses-cert: stamp GOLD D49E-A818-39E2-0726
    const stop = () => {
      clearTimeout(timer);
      abort.abort();
    };
    alive();
    return { signal: abort.signal, alive, stop };
  }

  // True when the request got an answer, even one the page cannot read
  // (mode no-cors).
  // uses-cert: stamp GOLD 444F-FA6F-2932-9345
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
  // uses-cert: stamp GOLD FDF0-B256-3E55-6D77
  DR.exchange = async (fetchImpl, request) => {
    const guard = watchdog(request.timeoutMs);
    try {
      const response = await fetchImpl(request.url,
        { ...request.options, signal: guard.signal });
      // uses-cert: stamp GOLD F4F3-AD05-6A0B-5064
      const bytes = await readBody(response, request.limit, (length) => {
        guard.alive();
        // uses-cert: stamp GOLD B4AD-8D32-044B-B739
        (request.onProgress || (() => {}))(length);
      });
      return { status: response.status, bytes };
    } finally {
      guard.stop();
    }
  };
}
