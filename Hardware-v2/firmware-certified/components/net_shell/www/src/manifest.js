// uses-cert: stamp-file GOLD 4468-8628-8C2F-2982
// The release manifest, with the rules of the radio's own parser: fixed
// host, https only, under /firmware/v2/, at most 4096 bytes.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const hexDigits = /^[0-9a-fA-F]*$/;
  // Plain path segments that do not start with a dot: no "..", no "%".
  const segment = "[A-Za-z0-9_-][A-Za-z0-9._-]*";
  const filePath = new RegExp(`^(${segment}/)*${segment}$`);

  // uses-cert: stamp GOLD 48C9-FFDB-F843-608F
  const isDigest = (value) => typeof value === "string" &&
    value.length === DR.limits.digestHexDigits && hexDigits.test(value);

  // uses-cert: stamp GOLD 5AB7-3E41-29B1-84B5
  function isFirmwareUrl(value) {
    const prefix = DR.config.siteBase + DR.config.firmwarePath;
    return typeof value === "string" && value.startsWith(prefix) &&
      filePath.test(value.slice(prefix.length));
  }

  const rules = {
    // uses-cert: stamp GOLD 843B-4582-1381-08FC
    schema: (value) => value === 1,
    // uses-cert: stamp GOLD C8FC-6631-2E44-32F7
    board: (value) => value === DR.config.board,
    // uses-cert: stamp GOLD 2756-9E81-6BB2-65E4
    project: (value) => value === DR.config.project,
    // uses-cert: stamp GOLD BB5C-9230-DF0E-8EFA
    version: (value) => DR.parseVersion(value) !== null,
    // uses-cert: stamp GOLD 5225-F8DC-501A-2FA6
    size: (value) => Number.isInteger(value) && value > 0 &&
      value <= DR.limits.imageBytes,
    sha256: isDigest,
    url: isFirmwareUrl,
    // uses-cert: stamp GOLD 5656-F225-2BD9-1995
    notes: (value) => typeof value === "string",
    // uses-cert: stamp GOLD 3A4F-4EB4-EF32-8F43
    approved: (value) => Array.isArray(value) &&
      value.length <= DR.limits.approvedEntries && value.every(isDigest),
  };

  // uses-cert: stamp GOLD 5435-C113-8FAD-8AA5
  const invalid = () => new DR.UpdateError(
    "Le informazioni sull'aggiornamento sul sito non sono valide.");

  // uses-cert: stamp GOLD 2616-AB58-9FC5-F37B
  DR.parseManifest = (bytes) => {
    const manifest = bytes.length <= DR.limits.manifestBytes &&
      DR.parseJson(bytes);
    if (!manifest || !Object.entries(rules)
      // uses-cert: stamp GOLD 9DC4-1449-EE68-410A
      .every(([name, holds]) => holds(manifest[name]))) {
      throw invalid();
    }
    return { ...manifest, sha256: manifest.sha256.toLowerCase(),
      // uses-cert: stamp GOLD B8AF-6870-E32D-83F7
      approved: manifest.approved.map((digest) => digest.toLowerCase()) };
  };
}
