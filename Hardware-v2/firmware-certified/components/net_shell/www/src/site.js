// uses-cert: stamp-file GOLD 6342-390A-8EF7-1939
// The project's site: the manifest and the image, over https with CORS.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const unreachable = "Non riesco a scaricare dal sito. Controlla che il " +
    "telefono sia collegato a Internet e riprova.";

  class Site {
    // uses-cert: stamp GOLD 3F0A-653E-AD27-FE72
    constructor(fetchImpl) {
      this.fetch = fetchImpl;
    }

    // `request` holds url, limit, timeoutMs and, optionally, onProgress.
    // uses-cert: stamp GOLD DAE9-D770-5168-897C
    async bytes(request) {
      const options = { mode: "cors", redirect: "error",
        credentials: "omit", cache: "no-store" };
      try {
        const reply = await DR.exchange(this.fetch,
          { ...request, options });
        if (reply.status === DR.http.ok) {
          return reply.bytes;
        }
      } catch (error) {
        if (error instanceof DR.UpdateError) {
          throw error;
        }
      }
      throw new DR.UpdateError(unreachable);
    }

    // uses-cert: stamp GOLD A6A4-47F9-8A1A-2716
    async manifest() {
      const url = DR.config.siteBase + DR.config.firmwarePath +
        DR.config.manifestName;
      return DR.parseManifest(await this.bytes({ url,
        limit: DR.limits.manifestBytes,
        timeoutMs: DR.times.siteTimeoutMs }));
    }

    // The announced file; onProgress(done, total).
    // uses-cert: stamp GOLD 54FD-5912-C8CC-4F2A
    image(manifest, onProgress) {
      return this.bytes({ url: manifest.url, limit: manifest.size,
        timeoutMs: DR.times.stallTimeoutMs,
        // uses-cert: stamp GOLD 2A80-7ED5-FD1C-521A
        onProgress: (done) => onProgress(done, manifest.size) });
    }
  }

  DR.Site = Site;
}
