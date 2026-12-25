// uses-cert: stamp-file GOLD 6AD7-9974-FD92-10AA
// What the Stations screen shows and sends, from the radio's JSON: pure
// functions, no request and no document.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const LIMITS = DR.radioLimits;
  const WORDS = DR.radioWords;
  const TEXT = DR.listenText;

  // True when the station is in the filter: "all", "fm" or "dab".
  // uses-cert: stamp GOLD 3772-1E40-AB6C-128E
  const inFilter = (station, filter) =>
    filter === "all" || station.band === filter;

  // True when the station's name holds the query, in any case.
  // uses-cert: stamp GOLD D622-904F-56C3-30A6
  const matches = (station, query) =>
    String(station.name).toLowerCase()
      .includes(String(query || "").trim().toLowerCase());

  // The stored stations that pass the filter and the query, each with its
  // place in the radio's list: the routes take that place.
  // uses-cert: stamp GOLD 90E2-D222-F5D8-BE33
  DR.visibleStations = (stations, filter, query) =>
    // uses-cert: stamp GOLD 38D8-9A78-D6FD-ED93
    (stations || []).map((station, index) => ({ station, index }))
      // uses-cert: stamp GOLD AA5B-F7CC-7E2B-81E2
      .filter(({ station }) => inFilter(station, filter) &&
        matches(station, query));

  // The second line of a station: its band and where it is.
  // uses-cert: stamp GOLD 5316-8AA7-1715-F7D2
  DR.stationDetail = (station) => (station.band === WORDS.dab ?
    TEXT.dab + TEXT.separator + TEXT.channel + " " +
      DR.channelName(station.dab_freq_index) :
    TEXT.fm + TEXT.separator + DR.mhzText(station.fm_frequency_khz));

  // True when the tuner plays this station now.
  // uses-cert: stamp GOLD EACA-255D-2CBC-64A9
  DR.isPlaying = (station, status) => {
    const tuner = status || {};
    if (station.band !== tuner.band || !tuner[tuner.band]) {
      return false;
    }
    return station.band === WORDS.dab ?
      tuner.dab.playing_service_id === station.dab_service_id :
      tuner.fm.frequency_khz === station.fm_frequency_khz;
  };

  // The DAB service that plays, as a station to store.
  // uses-cert: stamp GOLD 7CFF-D3EF-D386-A4DB
  function dabStation(dab, services) {
    // uses-cert: stamp GOLD 6C0D-51FE-F01B-B7E6
    const playing = (services || []).find((service) =>
      service.service_id === dab.playing_service_id);
    return playing ? { name: playing.label, band: WORDS.dab,
      dab_freq_index: dab.freq_index, dab_service_id: playing.service_id,
      dab_component_id: playing.component_id } : null;
  }

  // The FM frequency that plays, as a station to store.
  // uses-cert: stamp GOLD 2199-290D-E95D-1C66
  function fmStation(fm) {
    return Number.isInteger(fm.frequency_khz) ? { band: WORDS.fm,
      name: fm.station_name || DR.mhzText(fm.frequency_khz),
      fm_frequency_khz: fm.frequency_khz } : null;
  }

  // What plays now, as the body of POST /api/stations; null when nothing
  // can be stored.
  // uses-cert: stamp GOLD D42A-501E-6919-EE6F
  DR.stationOfNow = (status, services) => {
    const tuner = status || {};
    const band = tuner[tuner.band];
    if (!band) {
      return null;
    }
    return tuner.band === WORDS.dab ? dabStation(band, services) :
      fmStation(band);
  };

  // The move of a station one place up (-1) or down (+1); null at an end.
  // uses-cert: stamp GOLD F579-BE98-E1F0-339C
  DR.moveRequest = (index, step, count) => {
    const to = index + step;
    return to >= 0 && to < count ? { from: index, to } : null;
  };

  // The kHz of "101,5" or "101.50", on the FM grid; null when it is not
  // an FM frequency.
  // uses-cert: stamp GOLD ADC9-6D32-BFC5-60F5
  DR.fmKhzOf = (text) => {
    const mhz = Number(String(text).trim().replace(",", "."));
    const khz = Math.round(mhz * LIMITS.khzPerMhz);
    const inBand = khz >= LIMITS.fmMinKhz && khz <= LIMITS.fmMaxKhz;
    return Number.isFinite(mhz) && inBand &&
      khz % LIMITS.fmStepKhz === 0 ? khz : null;
  };

  // The body of POST /api/tuner/tune for an FM frequency in kHz.
  // uses-cert: stamp GOLD 3136-8C40-7EC8-484F
  DR.fmTuneBody = (khz) => ({ band: WORDS.fm, frequency_khz: khz });

  // The body of POST /api/tuner/seek: "up" or "down".
  // uses-cert: stamp GOLD 0684-056A-4FC3-FFB6
  DR.seekBody = (direction) => ({ direction });
}
