// uses-cert: stamp-file GOLD 32E5-8E12-C63A-FD5D
// Which parts of the page the radio can serve, from the "features" of
// GET /api/system/version: a part whose routes are not composed is not
// drawn, as in the app.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // The declared features; an empty set when the answer has none.
  // uses-cert: stamp GOLD F3E9-8CAC-E3FA-6700
  DR.featureSet = (version) => {
    const list = version && Array.isArray(version.features) ?
      version.features : [];
    // uses-cert: stamp GOLD 0C08-B4AE-E113-7E8D
    return new Set(list.filter((name) => typeof name === "string"));
  };

  // For each part of DR.partFeatures, whether it is shown.
  // uses-cert: stamp GOLD 2945-5439-D053-3DAD
  DR.partsOf = (features) => Object.freeze(Object.fromEntries(
    Object.entries(DR.partFeatures)
      // uses-cert: stamp GOLD EC5B-1201-9BF3-5C46
      .map(([part, feature]) => [part, features.has(feature)])));
}
