// uses-cert: stamp-file GOLD 0333-870C-B62C-7FEB
/// @file
/// Host tests of the DAB varactor line the post-boot plan sends: the NVS
/// record when it is valid, the factory row otherwise; FM never changes.

#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "fake_property_register.hpp"
#include "fake_radio_spi.hpp"
#include "fake_radio_time.hpp"
#include "fake_varactor_store.hpp"
#include "front_end_test_constants.hpp"
#include "radio/cts_waiter.hpp"
#include "radio/post_boot_configurator.hpp"
#include "radio/si_transport.hpp"
#include "radio_test_constants.hpp"
#include "varactor_test_constants.hpp"

namespace {

/// A configurator over the resolver of a record in memory, as on the board.
// uses-cert: stamp GOLD E83D-E886-0895-5031
struct StoredLineRig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    radio::CtsWaiter waiter{spi, time, time, nullptr};
    radio::SiTransport transport{spi, waiter};
    radio_test::FakeVaractorStore store;
    radio::VaractorResolver resolver{store};
    radio::PostBootConfigurator setup{transport, resolver};

    /// The value the band leaves in the chip for a property.
    // uses-cert: stamp GOLD 853C-836B-5019-5D7E
    std::optional<std::uint16_t> after(radio::Band band, std::uint16_t id)
    {
        configure(band);
        return written(id);
    }

    /// Configures the application of the band on a ready chip.
    // uses-cert: stamp GOLD F678-2BA3-716B-C448
    void configure(radio::Band band)
    {
        const auto image = band == radio::Band::Fm
                               ? radio::SysImage::FmApplication
                               : radio::SysImage::DabApplication;
        spi.addReply(radio_test::kReadyReply);
        const radio::BootDeadline deadline(time);
        EXPECT_TRUE(setup.apply(
            *radio::RunningApplication::from(image, band), deadline));
    }

    /// The last value written to a property.
    // uses-cert: stamp GOLD 6C38-16E2-ED3F-08D9
    [[nodiscard]] std::optional<std::uint16_t> written(std::uint16_t id) const
    {
        radio_test::FakePropertyRegister chip;
        for (const radio_test::Transfer& each : spi.transfers()) {
            if (each.wanted == 0) {
                chip.note(each.out);
            }
        }
        return chip.valueOf(id);
    }
};

/// The line of board 1 as the record holds it.
// uses-cert: stamp GOLD 1DF4-BB24-63B4-FFFF
radio::VaractorLine boardLine()
{
    return *radio::VaractorLine::make(
        {radio_test::kBoardSlope, radio_test::kBoardIntercept});
}

}  // namespace

/// With a saved line, a DAB boot writes its VARM and VARB.
// uses-cert: stamp GOLD 105B-4A54-FE35-24F3
TEST(PostBootVaractor, DabSendsTheSavedLine)
{
    StoredLineRig rig;
    ASSERT_TRUE(rig.store.save(boardLine()));
    EXPECT_EQ(rig.after(radio::Band::Dab, radio_test::kFrontEndSlopeId),
              static_cast<std::uint16_t>(radio_test::kBoardSlope));
    EXPECT_EQ(rig.after(radio::Band::Dab, radio_test::kFrontEndInterceptId),
              static_cast<std::uint16_t>(radio_test::kBoardIntercept));
}

/// Without a record, or with a spoilt one, DAB gets the factory row.
// uses-cert: stamp GOLD 2A31-B10C-52A0-82AA
TEST(PostBootVaractor, DabFallsBackOnTheFactoryRow)
{
    StoredLineRig rig;
    EXPECT_EQ(rig.after(radio::Band::Dab, radio_test::kFrontEndSlopeId),
              radio_test::kDabSlopeToday);
    rig.store.held = {radio::RecordState::Corrupt};
    EXPECT_EQ(rig.after(radio::Band::Dab, radio_test::kFrontEndInterceptId),
              radio_test::kDabInterceptToday);
}

/// FM keeps its row whatever the record of DAB holds.
// uses-cert: stamp GOLD 14A1-C709-9EDC-36FE
TEST(PostBootVaractor, FmNeverTakesTheDabLine)
{
    StoredLineRig rig;
    ASSERT_TRUE(rig.store.save(boardLine()));
    EXPECT_EQ(rig.after(radio::Band::Fm, radio_test::kFrontEndSlopeId),
              radio_test::kFmSlopeToday);
    EXPECT_EQ(rig.after(radio::Band::Fm, radio_test::kFrontEndInterceptId),
              radio_test::kFmInterceptToday);
}
