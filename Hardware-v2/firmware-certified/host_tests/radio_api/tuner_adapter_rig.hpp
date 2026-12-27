// uses-cert: stamp-file GOLD 9438-5089-781D-D90E
/// @file
/// The tuner adapter over fakes of the radio task, shared by the tests of
/// its behaviour and of its stack.
#pragma once

#include "../radio_core/fake_antenna_store.hpp"

#include "fake_radio_command_queue.hpp"
#include "fake_radio_health_source.hpp"
#include "fake_radio_time.hpp"
#include "radio/metadata_box.hpp"
#include "radio/rds_box.hpp"
#include "radio/scan_box.hpp"
#include "radio/service_list_box.hpp"
#include "radio_api/reply_budget_constants.hpp"
#include "radio_api/scan_call.hpp"
#include "radio_api/tuner_control_adapter.hpp"

namespace radio_api_test {

/// What the radio publishes and the adapter reads.
// uses-cert: stamp GOLD CFCB-9903-972A-4AB9
struct Published {
    /// The DAB services.
    radio::ServiceListBox lists;
    /// The label and tags of the DAB programme.
    radio::MetadataBox programme;
    /// What RDS decoded on FM.
    radio::RdsBox rds;
    /// The capacitors kept for each band.
    radio_test::FakeAntennaStore antennas;
};

/// The adapter over the fakes.
// uses-cert: stamp GOLD 8BBD-BB6A-F7DA-BE34
struct Rig {
    /// The radio task: what it was asked and what it answers.
    FakeRadioCommandQueue queue;
    /// The state of the radio.
    radio_test::FakeRadioHealthSource health;
    /// The clock, at time zero.
    radio_test::FakeRadioTime time;
    /// What the radio publishes.
    Published published;
    /// The published scan.
    radio::ScanBox box{time};
    /// The scans the adapter runs for a seek.
    radio_api::ScanCall scans{{queue, box, time, time}};
    /// The adapter under test.
    radio_api::TunerControlAdapter adapter{
        {queue, health, published.lists, time, published.programme,
         published.rds, scans},
        published.antennas, radio_api::kRouteReplyBudgets,
        radio::TuneOrigin::Person};
};

}  // namespace radio_api_test
