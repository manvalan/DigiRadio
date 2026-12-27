// uses-cert: stamp-file GOLD 6817-DF7C-9F9F-A10B
// The project's site: the manifest and the image, over https with CORS.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const unreachable = "Non riesco a scaricare dal sito. Controlla che il " +
    "telefono sia collegato a Internet e riprova.";

  class Site {
    // uses-cert: stamp GOLD 4372-AF91-8250-B310
    constructor(fetchImpl) {
      this.fetch = fetchImpl;
    }

    // `request` holds url, limit, timeoutMs and, optionally, onProgress.
    // uses-cert: stamp GOLD 68B8-4013-38F9-D881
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

    // uses-cert: stamp GOLD 2473-DF01-437B-4D9D
    async manifest() {
      const url = DR.config.siteBase + DR.config.firmwarePath +
        DR.config.manifestName;
      const manifest = DR.parseManifest(await this.bytes({ url,
        limit: DR.limits.manifestBytes,
        timeoutMs: DR.times.siteTimeoutMs }));
      return { ...manifest, notes: await this.notes(manifest) };
    }

    // The whole notes when the firmware folder serves them with their sha,
    // else the summary of the manifest: they only show, and stop nothing.
    // uses-cert: stamp GOLD 2909-F755-A18A-90D8
    async notes(manifest) {
      const { notes_url: url, notes_sha256: digest } = manifest;
      if (!DR.isFirmwareUrl(url) || !DR.isDigest(digest)) {
        return manifest.notes;
      }
      try {
        const bytes = await this.bytes({ url,
          limit: DR.limits.notesFileBytes,
          timeoutMs: DR.times.siteTimeoutMs });
        return DR.sha256Hex(bytes) === digest.toLowerCase() ?
          new TextDecoder("utf-8", { fatal: true }).decode(bytes) :
          manifest.notes;
      } catch {
        return manifest.notes;
      }
    }

    // The announced file; onProgress(done, total).
    // uses-cert: stamp GOLD 89FC-605E-C2D8-E4ED
    image(manifest, onProgress) {
      return this.bytes({ url: manifest.url, limit: manifest.size,
        timeoutMs: DR.times.stallTimeoutMs,
        // uses-cert: stamp GOLD E74D-4A92-D4A8-C193
        onProgress: (done) => onProgress(done, manifest.size) });
    }
  }

  DR.Site = Site;
}
