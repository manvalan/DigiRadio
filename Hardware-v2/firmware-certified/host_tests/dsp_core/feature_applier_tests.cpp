// uses-cert: stamp-file GOLD F146-189D-9FD1-AECC
/// @file
/// Host tests of the applier of the wanted sound: what is written, what is
/// remembered and what a failure leaves behind.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "dsp/feature_applier.hpp"
#include "dsp_test_constants.hpp"
#include "eq_bank_test_constants.hpp"
#include "eq_test_constants.hpp"
#include "fakes.hpp"
#include "sounding_bank.hpp"

namespace {

using dsp::mixer::EqBank;

/// The fake bus, which can also stop answering altogether.
// uses-cert: stamp GOLD 388A-A214-293D-2923
class BreakableBus : public dsp::fakes::FakeAdauBus {
public:
    using FakeAdauBus::FakeAdauBus;

    /// Makes every transfer from this one on fail, counted from 1.
    // uses-cert: stamp GOLD B87A-2422-0234-B98F
    void breakFrom(std::size_t ordinal) noexcept { from_ = ordinal; }

    /// Answers again.
    // uses-cert: stamp GOLD 695F-8CCA-C9D7-A6FB
    void mend() noexcept { from_ = 0; }

    // uses-cert: stamp GOLD 8B99-FF60-50C9-CD88
    std::expected<void, dsp::DspError> write(
        std::uint16_t address, std::span<const std::uint8_t> data) override
    {
        return outcomeOf(FakeAdauBus::write(address, data));
    }

    // uses-cert: stamp GOLD F52C-4FBF-AE6D-7190
    std::expected<void, dsp::DspError> read(
        std::uint16_t address, std::span<std::uint8_t> out) override
    {
        return outcomeOf(FakeAdauBus::read(address, out));
    }

private:
    // uses-cert: stamp GOLD 5851-4F78-C44C-210D
    std::expected<void, dsp::DspError> outcomeOf(
        std::expected<void, dsp::DspError> done)
    {
        if (++calls_ >= from_ && from_ != 0) {
            return std::unexpected(dsp::DspError::Spi);
        }
        return done;
    }

    std::size_t calls_ = 0;
    std::size_t from_ = 0;
};

/// The fake chip.
// uses-cert: stamp GOLD 4178-C266-5478-1E95
struct Chip {
    /// Shared call log.
    dsp::fakes::CallLog log;
    /// Recording bus.
    BreakableBus bus{log};
    /// Recording delay.
    dsp::fakes::FakeDelay delay{log};
    /// Core that runs until stopped.
    dsp::fakes::FakeCoreProbe probe;
};

/// The applier on the fake chip.
// uses-cert: stamp GOLD D887-D9B6-32A3-7090
struct Bench : Chip {
    /// Safeload over the bus.
    dsp::SafeloadWriter safeload{bus, delay};
    /// Writer of the headroom.
    dsp::mixer::InputStripWriter inputs{safeload, delay};
    /// The two banks of the equalizer.
    dsp::mixer::EqBankSwitch banks{{safeload, bus, probe, delay, inputs}};
    /// Applier under test.
    dsp::FeatureApplier applier{banks};

    /// The bus transfers made so far.
    // uses-cert: stamp GOLD 2B63-E91C-B4B8-1E46
    std::size_t transfers()
    {
        return static_cast<std::size_t>(
            std::ranges::count(log, "bus.write")
            + std::ranges::count(log, "bus.read"));
    }

    /// Makes the bus fail on that transfer, counted from now.
    // uses-cert: stamp GOLD DFD8-5C6E-0C03-EB92
    void failAfter(std::size_t transfer)
    {
        bus.failOnCall(transfers() + transfer);
    }
};

/// The five profile bands with the reference band in the first two.
// uses-cert: stamp GOLD 1E2E-710E-8A6C-BA20
dsp::ProfileBands twoBands()
{
    const auto band = dsp::EqBandSetting::make(dsp::test::kRefCenterHz,
                                               dsp::test::kRefQ,
                                               dsp::test::kRefGainDb)
                          .value();
    dsp::ProfileBands bands;
    bands.stages.at(0) = band;
    bands.stages.at(1) = band;
    return bands;
}

/// The words the sounding bank holds for that stage.
// uses-cert: stamp GOLD 3D7C-B170-7765-4425
std::vector<std::int32_t> held(Bench& bench, std::size_t stage)
{
    return dsp::test::heard(bench.bus, bench.banks, stage);
}

/// The words of the reference band.
// uses-cert: stamp GOLD B6D6-D4D8-5203-0640
std::vector<std::int32_t> reference()
{
    return {dsp::test::kRefWords.begin(), dsp::test::kRefWords.end()};
}

}  // namespace

/// The whole curve goes to the bank that is not heard, which then sounds;
/// asking the same again touches nothing.
// uses-cert: stamp GOLD D166-FCB7-70FD-4FA2
TEST(FeatureApplier, AChangeMovesTheWholeCurveToTheOtherBank)
{
    Bench bench;
    ASSERT_TRUE(bench.applier.change(twoBands()));
    EXPECT_EQ(bench.banks.sounding(), EqBank::B);
    EXPECT_EQ(held(bench, 0), dsp::test::flat(0));
    EXPECT_EQ(held(bench, dsp::test::kFirstProfileStage), reference());
    EXPECT_EQ(held(bench, dsp::test::kSecondProfileStage), reference());
    EXPECT_EQ(bench.applier.desired().eq.at(dsp::test::kFirstProfileStage),
              twoBands().stages.at(0));
    const auto before = bench.transfers();
    ASSERT_TRUE(bench.applier.change(twoBands()));
    EXPECT_EQ(bench.transfers(), before);
}

/// A failure while the silent bank is loaded leaves the wanted sound and the
/// sounding bank as they were.
// uses-cert: stamp GOLD 6CF9-20F9-1D68-62BC
TEST(FeatureApplier, AFailedLoadKeepsTheWantedSound)
{
    Bench bench;
    bench.failAfter(dsp::test::kTransferMidCoefficients);
    const auto done = bench.applier.change(twoBands());
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_FALSE(
        bench.applier.desired().eq.at(dsp::test::kFirstProfileStage));
    EXPECT_EQ(bench.banks.sounding(), EqBank::A);
}

/// A cross that fails half way is brought back inside the same command.
// uses-cert: stamp GOLD 622D-2ACF-3D8C-F42A
TEST(FeatureApplier, AFailedCrossIsSettledAtOnce)
{
    Bench bench;
    bench.failAfter(dsp::test::kTransferMidBankFade);
    ASSERT_FALSE(bench.applier.change(twoBands()));
    const auto before = bench.transfers();
    ASSERT_TRUE(bench.banks.settle());
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.transfers(), before);
    EXPECT_EQ(bench.banks.sounding(), EqBank::A);
}

/// What could not be brought back is loaded again by the next reapply.
// uses-cert: stamp GOLD A94B-8EF9-43B3-47D6
TEST(FeatureApplier, ReapplyFinishesAnInterruptedRepair)
{
    Bench bench;
    ASSERT_TRUE(bench.applier.change(twoBands()));
    bench.bus.breakFrom(
        bench.transfers() + dsp::test::kTransferMidBankFade);
    ASSERT_FALSE(bench.applier.change(dsp::ProfileBands{}));
    bench.bus.mend();
    const auto before = bench.transfers();
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_GT(bench.transfers(), before);
    EXPECT_EQ(held(bench, dsp::test::kFirstProfileStage), reference());
    const auto after = bench.transfers();
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.transfers(), after);
}

/// After the chip lost its program, bank A sounds again and the wanted curve
/// is loaded once more.
// uses-cert: stamp GOLD 8D1C-C909-D2FB-867F
TEST(FeatureApplier, ReapplyAfterInvalidateRestoresTheWantedStages)
{
    Bench bench;
    ASSERT_TRUE(bench.applier.change(twoBands()));
    bench.applier.invalidate();
    EXPECT_EQ(bench.banks.sounding(), EqBank::A);
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.banks.sounding(), EqBank::B);
    EXPECT_EQ(held(bench, dsp::test::kFirstProfileStage), reference());
}

/// A freshly downloaded chip with nothing wanted gets no write.
// uses-cert: stamp GOLD 680C-9388-F66B-D9C6
TEST(FeatureApplier, InvalidateWritesNothingForTheShippedSound)
{
    Bench bench;
    bench.applier.invalidate();
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_TRUE(bench.log.empty());
}

/// Stages 6 to 9 take any band of the EQ, leave the profile alone and go back
/// to the identity they ship with.
// uses-cert: stamp GOLD E189-6EEA-2596-A51F
TEST(FeatureApplier, SetsAndRestoresTheFreeBands)
{
    Bench bench;
    ASSERT_TRUE(bench.applier.change(twoBands()));
    dsp::FreeBands bands;
    bands.stages.fill(twoBands().stages.front());
    ASSERT_TRUE(bench.applier.change(bands));
    for (std::size_t stage = dsp::test::kFirstFreeBandStage;
         stage < dsp::test::kEqStages; ++stage) {
        EXPECT_EQ(held(bench, stage), reference()) << stage;
    }
    ASSERT_TRUE(bench.applier.change(dsp::FreeBands{}));
    for (std::size_t stage = dsp::test::kFirstFreeBandStage;
         stage < dsp::test::kEqStages; ++stage) {
        EXPECT_EQ(held(bench, stage), dsp::test::flat(stage)) << stage;
    }
    EXPECT_EQ(held(bench, dsp::test::kFirstProfileStage), reference());
}
