// uses-cert: stamp-file GOLD DFD4-DF96-656A-5864
/// @file
/// Host tests of the radio service: boot, analog side and store.

#include <gtest/gtest.h>

#include <algorithm>
#include <initializer_list>
#include <vector>

#include "fm_test_values.hpp"
#include "radio/post_boot_plan.hpp"
#include "service_rig.hpp"

namespace {

using radio_test::ServiceRig;
using radio_test::StoreSetup;

/// The command that boots FM.
const radio::RadioCommand kBootFm = radio::command::Boot{radio::Band::Fm};

/// The command failed for this reason.
// uses-cert: stamp GOLD 3B78-50D8-D511-CC4C
void expectError(const radio::CommandStatus& status, radio::RadioError error)
{
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), error);
}

/// The FM command of the tests.
// uses-cert: stamp GOLD 4E47-8720-FBC1-AC1B
radio::RadioCommand tuneFm()
{
    return radio::command::TuneFm{
        *radio_test::fmAt(radio_test::kMidKhz)};
}

/// The DAB command of the tests.
// uses-cert: stamp GOLD 1C40-B76E-8731-581B
radio::RadioCommand tuneDab()
{
    return radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex)};
}

/// The boot of the chip, as opcodes.
const std::vector<std::uint32_t> kBootOpcodes = {
    radio_test::kSeenPowerUp,  radio_test::kSeenPartInfo,
    radio_test::kSeenLoadInit, radio_test::kSeenHostLoad,
    radio_test::kSeenLoadInit, radio_test::kSeenHostLoad,
    radio_test::kSeenBoot,     radio_test::kSeenSysState};

/// The opcodes followed by more.
// uses-cert: stamp GOLD 46F9-B809-36D2-5102
std::vector<std::uint32_t> then(std::vector<std::uint32_t> sent,
                                std::initializer_list<std::uint32_t> more)
{
    sent.insert(sent.end(), more);
    return sent;
}

/// The boot of one band: the load, then one SET_PROPERTY per planned one.
// uses-cert: stamp GOLD 7534-19FE-147C-B19B
std::vector<std::uint32_t> bootOf(radio::Band band)
{
    std::vector<std::uint32_t> sent = kBootOpcodes;
    sent.insert(sent.end(), radio::PostBootPlan::forBand(band).size(),
                radio_test::kSeenSetProperty);
    return sent;
}

}  // namespace

/// Before any command: analog as read, store inspected, nothing booted.
// uses-cert: stamp GOLD 520D-C0BA-D2C3-3C6A
TEST(RadioService, PublishesTheStoreAtConstruction)
{
    const ServiceRig rig;
    const radio::RadioHealth health = rig.service.health();
    EXPECT_EQ(health.analog, radio::AnalogSupply::On);
    EXPECT_EQ(health.chip.run, radio::ChipRun::NotBooted);
    ASSERT_TRUE(health.images.has_value());
    EXPECT_EQ(health.images->store.state, radio::StoreState::Valid);
    EXPECT_EQ(rig.chip.transfers(), 0);
}

/// Boot runs the firmware and the health shows band and time.
// uses-cert: stamp GOLD 552D-BCC2-A76E-BC2D
TEST(RadioService, BootShowsInTheHealth)
{
    ServiceRig rig;
    const auto status = rig.service.handle(kBootFm);
    ASSERT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.health.chip.band, radio::Band::Fm);
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::Booted);
    EXPECT_GT(status.health.chip.duration.value(), 0);
    EXPECT_EQ(rig.service.health().chip.run, radio::ChipRun::Booted);
    EXPECT_EQ(rig.seams.alive.beats, 1);
}

/// With the analog side off the chip is never touched.
// uses-cert: stamp GOLD 397D-1B60-6871-9D1A
TEST(RadioService, AnalogOffUsesNoBus)
{
    ServiceRig rig;
    rig.seams.analog.on = false;
    const auto status = rig.service.handle(kBootFm);
    expectError(status, radio::RadioError::AnalogOff);
    EXPECT_EQ(status.health.analog, radio::AnalogSupply::Off);
    EXPECT_FALSE(status.health.lastError.has_value());
    EXPECT_EQ(rig.chip.transfers(), 0);
    EXPECT_EQ(rig.seams.alive.beats, 1);
}

/// Losing the analog side holds the chip and forgets the boot.
// uses-cert: stamp GOLD 4EE1-F312-A014-CC71
TEST(RadioService, AnalogDroppingInvalidatesTheBoot)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(kBootFm).outcome.has_value());
    const std::size_t before = rig.chip.transfers();
    rig.bench.journal.clear();
    rig.seams.analog.on = false;
    const auto status = rig.service.handle(kBootFm);
    expectError(status, radio::RadioError::AnalogOff);
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::NotBooted);
    EXPECT_EQ(status.health.chip.band, std::nullopt);
    // The reset line floats with the section off: nothing drives it.
    EXPECT_TRUE(rig.bench.journal.empty());
    EXPECT_EQ(rig.chip.transfers(), before);
    EXPECT_EQ(rig.loader.state().phase(), radio::BootPhase::Off);
}

/// A power cycle that no command saw still loses the chip: it is held in
/// reset and forgotten before the next command runs.
// uses-cert: stamp GOLD CDB4-78A4-388E-0EC3
TEST(RadioService, APowerCycleBetweenCommandsForgetsTheBoot)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(tuneDab()).outcome.has_value());
    rig.seams.analog.cycles = rig.seams.analog.cycles.next();
    rig.bench.journal.clear();
    const auto status = rig.service.handle(radio::command::Refresh{});
    EXPECT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::NotBooted);
    EXPECT_FALSE(status.health.dab.has_value());
    EXPECT_EQ(rig.bench.journal,
              (radio_test::Journal{{radio_test::Step::Rstb, 0}}));
}

/// The next tune after a power cycle boots again and sends the plan.
// uses-cert: stamp GOLD B5CB-21C6-0365-EE8A
TEST(RadioService, APowerCycleMakesTheNextTuneBootAgain)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(tuneDab()).outcome.has_value());
    rig.seams.analog.cycles = rig.seams.analog.cycles.next();
    rig.bench.journal.clear();
    ASSERT_TRUE(rig.service.handle(tuneDab()).outcome.has_value());
    EXPECT_EQ(std::ranges::count(rig.opcodes(), radio_test::kSeenPowerUp),
              1);
    EXPECT_EQ(std::ranges::count(rig.opcodes(), radio_test::kSeenFreqList),
              1);
}

/// Shutdown works with the analog side off too.
// uses-cert: stamp GOLD 33FC-B5A5-C2A1-7952
TEST(RadioService, ShutdownHoldsTheChip)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(kBootFm).outcome.has_value());
    rig.seams.analog.on = false;
    const auto status = rig.service.handle(radio::command::Shutdown{});
    EXPECT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::NotBooted);
}

/// An erased store: ImageMissing, the chip and RSTB left alone.
// uses-cert: stamp GOLD 296B-939A-0B6D-D586
TEST(RadioService, AbsentStoreIsImageMissing)
{
    ServiceRig rig{StoreSetup::Erased};
    const auto status = rig.service.handle(kBootFm);
    expectError(status, radio::RadioError::ImageMissing);
    EXPECT_EQ(status.health.lastError, radio::RadioError::ImageMissing);
    EXPECT_TRUE(rig.bench.journal.empty());
    EXPECT_EQ(rig.chip.transfers(), 0);
}

/// A damaged image blocks its band only, chip and RSTB left alone.
// uses-cert: stamp GOLD E585-6B4F-F18C-2743
TEST(RadioService, ADamagedImageBlocksItsBand)
{
    ServiceRig rig{StoreSetup::BadDab};
    const auto status = rig.service.handle(tuneDab());
    expectError(status, radio::RadioError::ImageCorrupt);
    EXPECT_TRUE(rig.bench.journal.empty());
    EXPECT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
}

/// An FM image that cannot be loaded leaves DAB working.
// uses-cert: stamp GOLD D1C0-9541-CB0B-283E
TEST(RadioService, ADamagedFmImageLeavesDab)
{
    for (const auto setup : {StoreSetup::BadFm, StoreSetup::UnalignedFm}) {
        ServiceRig rig{setup};
        const auto status = rig.service.handle(kBootFm);
        expectError(status, radio::RadioError::ImageCorrupt);
        EXPECT_TRUE(rig.service.handle(tuneDab()).outcome.has_value());
    }
}

/// Both bands need the ROM patch.
// uses-cert: stamp GOLD E8CF-F7D8-9001-D129
TEST(RadioService, ADamagedPatchBlocksBothBands)
{
    ServiceRig rig{StoreSetup::BadPatch};
    expectError(rig.service.handle(tuneFm()),
                radio::RadioError::ImageCorrupt);
    expectError(rig.service.handle(tuneDab()),
                radio::RadioError::ImageCorrupt);
    EXPECT_TRUE(rig.bench.journal.empty());
}

/// From cold, tuning FM boots FM first and then tunes.
// uses-cert: stamp GOLD 91F6-0971-DA30-83E8
TEST(RadioService, TuneFmFromColdBootsThenTunes)
{
    ServiceRig rig;
    const auto status = rig.service.handle(tuneFm());
    ASSERT_TRUE(status.outcome.has_value());
    EXPECT_EQ(rig.opcodes(),
              then(bootOf(radio::Band::Fm),
                   {radio_test::kSeenFmRsq, radio_test::kSeenFmTune,
                    radio_test::kSeenFmRsq}));
    EXPECT_EQ(status.health.chip.band, radio::Band::Fm);
    ASSERT_TRUE(status.health.fm.has_value());
    EXPECT_EQ(status.health.fm->frequency,
              radio_test::kiloHertz(radio_test::kMidKhz));
    EXPECT_FALSE(status.health.dab.has_value());
}

/// Changing band reboots, and the frequency list goes once per boot.
// uses-cert: stamp GOLD 737F-BEAC-438C-DA29
TEST(RadioService, SwitchingToDabRebootsAndSendsThePlanOnce)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
    rig.bench.journal.clear();
    ASSERT_TRUE(rig.service.handle(tuneDab()).outcome.has_value());
    ASSERT_TRUE(rig.service.handle(tuneDab()).outcome.has_value());
    const std::initializer_list<std::uint32_t> tune = {
        radio_test::kSeenDigrad, radio_test::kSeenDabTune,
        radio_test::kSeenDigrad};
    const auto planned =
        then(bootOf(radio::Band::Dab), {radio_test::kSeenFreqList});
    const auto first = then(planned, tune);
    EXPECT_EQ(rig.opcodes(), then(first, tune));
}

/// The health follows the band: the FM measure goes, the DAB one comes.
// uses-cert: stamp GOLD 30FB-836E-D47B-CB8A
TEST(RadioService, DabHealthReplacesTheFmMeasure)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
    const auto status = rig.service.handle(tuneDab());
    EXPECT_EQ(status.health.chip.band, radio::Band::Dab);
    EXPECT_FALSE(status.health.fm.has_value());
    ASSERT_TRUE(status.health.dab.has_value());
    EXPECT_EQ(status.health.dab->levels.rssi.dbuv, radio_test::kRssi);
}

/// After a shutdown the next DAB tune sends the list again.
// uses-cert: stamp GOLD B57D-2358-53F0-56D6
TEST(RadioService, ANewBootSendsThePlanAgain)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(tuneDab()).outcome.has_value());
    ASSERT_TRUE(rig.service.handle(radio::command::Shutdown{})
                    .outcome.has_value());
    rig.bench.journal.clear();
    ASSERT_TRUE(rig.service.handle(tuneDab()).outcome.has_value());
    EXPECT_EQ(std::ranges::count(rig.opcodes(), radio_test::kSeenFreqList),
              1);
}
