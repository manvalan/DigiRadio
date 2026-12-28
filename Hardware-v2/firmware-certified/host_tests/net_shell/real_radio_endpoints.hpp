// uses-cert: stamp-file GOLD 1C51-7F96-88B4-DF6F
/// @file
/// The real radio endpoints of net_api over their fake ports.
#pragma once

#include "real_endpoint_ports.hpp"
#include "api/antenna_curve_routes.hpp"
#include "api/calibration_endpoints.hpp"
#include "api/follow_endpoints.hpp"
#include "api/scan_endpoints.hpp"
#include "api/spectrum_endpoint.hpp"
#include "api/station_endpoints.hpp"
#include "api/station_reset_endpoint.hpp"
#include "api/station_tune_endpoint.hpp"
#include "api/tuner_command_endpoints.hpp"
#include "api/tuner_query_endpoints.hpp"
#include "fake_antenna_curve.hpp"
#include "fake_follow_ports.hpp"
#include "fake_radio_calibration.hpp"
#include "fake_radio_scan.hpp"
#include "fake_slide_store.hpp"
#include "fake_spectrum.hpp"
#include "roaming_fakes.hpp"

namespace net_shell_test {

/// The real tuner endpoints of net_api.
// uses-cert: stamp GOLD EC58-1F61-030B-3D01
struct TunerSide {
    // uses-cert: stamp GOLD 9198-65D5-6786-E52B
    explicit TunerSide(Ports& ports)
        : status(ports.tuner, ports.gate),
          services(ports.tuner, ports.gate),
          tune(ports.tuner, ports.gate, ports.recall.listen.ports),
          play(ports.tuner, ports.gate, ports.recall.listen.ports),
          seek(ports.tuner, ports.gate)
    {
    }

    api::TunerStatusEndpoint status;
    api::TunerServicesEndpoint services;
    api::TunerTuneEndpoint tune;
    api::TunerPlayEndpoint play;
    api::TunerSeekEndpoint seek;
};

/// The real station endpoints of net_api.
// uses-cert: stamp GOLD FDCC-6F4B-E3B3-8145
struct StationSide {
    // uses-cert: stamp GOLD 89A0-29D0-5A71-B7E6
    explicit StationSide(Ports& ports)
        : list(ports.stations, ports.gate),
          remove(ports.stations, ports.gate),
          reorder(ports.stations, ports.gate),
          reset(ports.reset, ports.gate),
          recaller(ports.tuner, ports.recall.profile, ports.recall.last),
          tune(ports.stations, recaller, ports.gate, ports.recall.listen.ports)
    {
    }

    api::StationsEndpoint list;
    api::StationRemoveEndpoint remove;
    api::StationReorderEndpoint reorder;
    api::StationsResetEndpoint reset;
    api::StationRecaller recaller;
    api::StationTuneEndpoint tune;
};

/// The real scan endpoints over their fake port.
// uses-cert: stamp GOLD FA17-62EC-2438-379C
struct RadioSide {
    // uses-cert: stamp GOLD 20F0-79CA-0CF0-7C2E
    explicit RadioSide(Ports& ports)
        : stationScan(scanner, ports.gate), bandScan(scanner, ports.gate)
    {
    }

    api_test::FakeRadioScan scanner;
    api::StationScanEndpoint stationScan;
    api::BandScanEndpoint bandScan;
};

/// The real follow, signal and sweep endpoints over their fake ports.
// uses-cert: stamp GOLD EDC6-1AFE-5392-AD04
struct MeterSide {
    // uses-cert: stamp GOLD C649-0C66-A4E5-DDF1
    explicit MeterSide(Ports& ports)
        : af(follow, ports.gate), signal(meter, ports.gate),
          spectrum(sweeper, ports.gate)
    {
    }

    api_test::FakeAfFollow follow;
    api_test::FakeSignalMeter meter;
    api_test::FakeSpectrum sweeper;
    net_shell_test::FakeSlideStore slides;
    api::AfFollowEndpoint af;
    api::SignalEndpoint signal;
    api::SpectrumEndpoint spectrum;
};

/// The real calibration endpoints over their fake port.
// uses-cert: stamp GOLD E41E-58C7-3EC5-EEDF
struct CalibrationSide {
    // uses-cert: stamp GOLD 2EE0-347A-FB8F-123E
    explicit CalibrationSide(Ports& ports)
        : antenna(port, ports.gate), measure(port, ports.gate),
          apply(port, ports.gate, update),
          curve(curvePort, {ports.gate, update})
    {
    }

    api_test::FakeRadioCalibration port;
    api::AntennaCalibrationEndpoint antenna;
    api::CrystalMeasureEndpoint measure;
    roam_test::FakeOta update;
    api::CrystalCalibrationEndpoint apply;
    api_test::FakeAntennaCurve curvePort;
    api::AntennaCurveEndpoints curve;
};

}  // namespace net_shell_test
