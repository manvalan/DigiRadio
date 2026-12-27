// uses-cert: stamp-file GOLD D85B-D173-F885-BB23
// The lists of digests of a manifest written over the one on the site: the
// approved images still in use and the released ones among them. Pure
// functions over the limits of the page, which the radio shares.
"use strict";

// The new digest first, then the previous ones in their order, without a
// second copy, at most DR.limits.approvedEntries; `dropped` names the
// oldest that did not fit.
// uses-cert: stamp GOLD FDF9-F6D9-DAB7-C3A4
function approvedList(digest, previous) {
  // uses-cert: stamp GOLD 5AEA-6254-4373-79B4
  const all = [digest, ...previous.filter((other) => other !== digest)];
  const limit = globalThis.DR.limits.approvedEntries;
  return { approved: all.slice(0, limit), dropped: all.slice(limit) };
}

// The new released digests, then the previous ones still approved: a radio
// trying a release when the next one comes keeps its short trial.
// uses-cert: stamp GOLD 129C-9DBB-BF47-7DFE
function releasedList(fresh, previous, approved) {
  // uses-cert: stamp GOLD 7EDE-C271-D9F0-D2B0
  const kept = previous.filter((digest) =>
    approved.includes(digest) && !fresh.includes(digest));
  return [...fresh, ...kept];
}

module.exports = { approvedList, releasedList };
