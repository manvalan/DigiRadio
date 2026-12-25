// uses-cert: stamp-file GOLD E354-E476-7E7E-972F
// What the Listen screen shows, from the radio's JSON: pure functions, no
// request and no document.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const SCALE = DR.volumeScale;
  const LIMITS = DR.radioLimits;
  const TEXT = DR.listenText;
  const WORDS = DR.radioWords;

  // The point of the line between a and b at x, from the field "from" to
  // the field "to".
  // uses-cert: stamp GOLD B769-DBFF-FE63-482E
  function between(a, b, x, axes) {
    const span = b[axes.from] - a[axes.from];
    const share = span === 0 ? 0 : (x - a[axes.from]) / span;
    return a[axes.to] + share * (b[axes.to] - a[axes.to]);
  }

  // The volume scale read from one axis to the other, clamped at its ends.
  // uses-cert: stamp GOLD 94F5-8A90-95EF-E0EB
  function along(x, axes) {
    const first = SCALE[0];
    const last = SCALE[SCALE.length - 1];
    const at = Math.min(Math.max(x, first[axes.from]), last[axes.from]);
    // uses-cert: stamp GOLD D46B-8525-61F1-EC1F
    const upper = SCALE.findIndex((point) => point[axes.from] >= at);
    const lower = SCALE[Math.max(upper - 1, 0)];
    return between(lower, SCALE[upper], at, axes);
  }

  // Master dB of a slider position 0..100, as the app maps it.
  // uses-cert: stamp GOLD AE97-3BCA-C8CA-415D
  DR.dbOfVolume = (slider) => along(slider, { from: "slider", to: "db" });

  // Slider position 0..100 of a master dB, rounded to a whole step.
  // uses-cert: stamp GOLD 8130-54F2-4CFF-F99D
  DR.volumeOfDb = (db) =>
    Math.round(along(db, { from: "db", to: "slider" }));

  // The slider position of a profile: the louder of its two channels.
  // uses-cert: stamp GOLD FD5D-7666-C905-CFAB
  DR.volumeOfProfile = (profile) => {
    const master = (profile && profile.master) || {};
    const db = Math.max(Number(master.left_db), Number(master.right_db));
    return Number.isFinite(db) ? DR.volumeOfDb(db) : 0;
  };

  // A copy of the profile with both channels at the slider's dB.
  // uses-cert: stamp GOLD AE32-3588-65B7-CFBF
  DR.withVolume = (profile, slider) => {
    const db = DR.dbOfVolume(slider);
    return { ...profile, master: { left_db: db, right_db: db } };
  };

  // "101,50 MHz" for 101500 kHz.
  // uses-cert: stamp GOLD 02D0-7CC1-6445-C6DC
  DR.mhzText = (khz) => (khz / LIMITS.khzPerMhz)
    .toFixed(LIMITS.fmDecimals).replace(".", ",") + " " + TEXT.mhz;

  // The name of the DAB channel of a freq_index, or the index itself.
  // uses-cert: stamp GOLD A485-29F5-AC15-4B08
  DR.channelName = (index) => DR.dabChannels[index] || String(index);

  // What plays on FM: the RDS name, else the frequency.
  // uses-cert: stamp GOLD 9230-D370-8E30-74E8
  function fmPlaying(fm) {
    const frequency = DR.mhzText(fm.frequency_khz);
    return {
      title: fm.station_name || frequency,
      detail: TEXT.fm + TEXT.separator + frequency,
      extra: fm.radiotext || "",
    };
  }

  // The label of the service that plays, from the service list.
  // uses-cert: stamp GOLD 30E2-5A0F-04FE-8D24
  function serviceLabel(dab, services) {
    // uses-cert: stamp GOLD E581-5E2A-8A6A-9509
    const playing = (services || []).find((service) =>
      service.service_id === dab.playing_service_id);
    return playing ? playing.label : "";
  }

  // What plays on DAB: the service, its channel and its text.
  // uses-cert: stamp GOLD 2491-D058-7C06-39EA
  function dabPlaying(dab, services) {
    return {
      title: serviceLabel(dab, services) || TEXT.dab,
      detail: TEXT.dab + TEXT.separator + TEXT.channel + " " +
        DR.channelName(dab.freq_index),
      extra: dab.dynamic_label || "",
    };
  }

  // Title, detail and extra line of what the tuner plays now.
  // uses-cert: stamp GOLD 7DD9-4426-AB98-831E
  DR.nowPlaying = (status, services) => {
    const tuner = status || {};
    const band = tuner[tuner.band];
    if (!band) {
      return { title: TEXT.nothing, detail: "", extra: "" };
    }
    const shown = tuner.band === WORDS.dab ? dabPlaying(band, services) :
      fmPlaying(band);
    return tuner.locked ? shown : { ...shown, extra: TEXT.noSignal };
  };

  // What the big button does in each state of health.power.listening.
  const LISTEN_STATES = Object.freeze({
    off: Object.freeze({ action: "play", label: TEXT.play }),
    idle: Object.freeze({ action: "play", label: TEXT.play }),
    listening: Object.freeze({ action: "stop", label: TEXT.stop }),
    starting: Object.freeze({ action: "wait", label: TEXT.wait }),
    stopping: Object.freeze({ action: "wait", label: TEXT.wait }),
  });

  // The button for the radio's state; "play" when health does not say.
  // uses-cert: stamp GOLD 7440-DB7D-0BAB-5434
  DR.listenAction = (health) => {
    const power = (health && health.power) || {};
    return LISTEN_STATES[power.listening] || LISTEN_STATES.off;
  };

  // POST /api/tuner/play of the DAB service the tuner holds, or null.
  // uses-cert: stamp GOLD BB70-7914-C081-A063
  function dabPlay(tuner) {
    const dab = tuner.band === WORDS.dab ? tuner.dab : null;
    return dab && Number.isInteger(dab.playing_service_id) ? {
      path: DR.paths.tunerPlay, body: {
        service_id: dab.playing_service_id,
        component_id: dab.playing_component_id } } : null;
  }

  // POST /api/tuner/tune of the FM frequency the tuner holds, or null.
  // uses-cert: stamp GOLD C10E-F133-F067-BCFA
  function fmTune(tuner) {
    const fm = tuner.band === WORDS.fm ? tuner.fm : null;
    return fm && Number.isInteger(fm.frequency_khz) ? {
      path: DR.paths.tunerTune,
      body: { band: WORDS.fm, frequency_khz: fm.frequency_khz } } : null;
  }

  // The request that starts listening to what the tuner holds: the DAB
  // service, the FM frequency, else the first stored station. Each one
  // powers the audio on, as the app's play does (v0.13.5).
  // uses-cert: stamp GOLD 85E4-8436-5D9C-DFF8
  DR.listenRequest = (status) => {
    const tuner = status || {};
    return dabPlay(tuner) || fmTune(tuner) ||
      { path: DR.paths.stationsTune, body: { index: 0 } };
  };

  // The request that stops listening: always /api/analog/off (Michele).
  // uses-cert: stamp GOLD 7DE5-0507-C58C-EA6D
  DR.stopRequest = () => ({ path: DR.paths.analogOff, body: {} });
}
