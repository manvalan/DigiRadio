// uses-cert: stamp-file GOLD 7875-8250-9CD3-7032
// The release manifest, with the rules of the radio's own parser: fixed
// host, https only, under /firmware/v2/, at most 4096 bytes.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const hexDigits = /^[0-9a-fA-F]*$/;
  // Plain path segments that do not start with a dot: no "..", no "%".
  const segment = "[A-Za-z0-9_-][A-Za-z0-9._-]*";
  const filePath = new RegExp(`^(${segment}/)*${segment}$`);

  // uses-cert: stamp GOLD 5CD6-F083-8888-7494
  const isDigest = (value) => typeof value === "string" &&
    value.length === DR.limits.digestHexDigits && hexDigits.test(value);

  // uses-cert: stamp GOLD 8C05-260E-70AB-2915
  function isFirmwareUrl(value) {
    const prefix = DR.config.siteBase + DR.config.firmwarePath;
    return typeof value === "string" && value.startsWith(prefix) &&
      filePath.test(value.slice(prefix.length));
  }

  const rules = {
    // uses-cert: stamp GOLD 8277-861E-DA14-5187
    schema: (value) => value === 1,
    // uses-cert: stamp GOLD 298F-B98D-5120-A90C
    board: (value) => value === DR.config.board,
    // uses-cert: stamp GOLD 3FE3-1372-D424-F4A5
    project: (value) => value === DR.config.project,
    // uses-cert: stamp GOLD 5265-CC4F-DD0A-87CD
    version: (value) => DR.parseVersion(value) !== null,
    // uses-cert: stamp GOLD B843-98B8-CD1F-9F28
    size: (value) => Number.isInteger(value) && value > 0 &&
      value <= DR.limits.imageBytes,
    sha256: isDigest,
    url: isFirmwareUrl,
    // uses-cert: stamp GOLD 672B-8EDB-C99B-EECE
    notes: (value) => typeof value === "string",
    // uses-cert: stamp GOLD D226-F3D6-420C-AAC8
    approved: (value) => Array.isArray(value) &&
      value.length <= DR.limits.approvedEntries && value.every(isDigest),
  };

  // The notes file is read only from the firmware folder of the site.
  DR.isFirmwareUrl = isFirmwareUrl;
  DR.isDigest = isDigest;

  // uses-cert: stamp GOLD 0DDC-7A66-93E7-1C25
  const invalid = () => new DR.UpdateError(
    "Le informazioni sull'aggiornamento sul sito non sono valide.");

  // uses-cert: stamp GOLD E5C2-A74D-C54C-6A8B
  DR.parseManifest = (bytes) => {
    const manifest = bytes.length <= DR.limits.manifestBytes &&
      DR.parseJson(bytes);
    if (!manifest || !Object.entries(rules)
      // uses-cert: stamp GOLD FEF4-399C-FB3A-8909
      .every(([name, holds]) => holds(manifest[name]))) {
      throw invalid();
    }
    return { ...manifest, sha256: manifest.sha256.toLowerCase(),
      // uses-cert: stamp GOLD 4C21-BDE4-B472-D212
      approved: manifest.approved.map((digest) => digest.toLowerCase()) };
  };
}
