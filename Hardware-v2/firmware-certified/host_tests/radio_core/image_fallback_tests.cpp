// uses-cert: stamp-file GOLD 2B06-A575-EB35-2838
/// @file
/// Host tests of the boot from the copy on U3 and of the fall back to the
/// internal store when that boot fails.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include <gtest/gtest.h>

#include "service_rig.hpp"

namespace {

using radio::FallbackReason;
using radio::SourceChoice;
using radio_test::ServiceRig;
using radio_test::StoreSetup;

/// The FM boot of the tests.
const radio::RadioCommand kBootFm = radio::command::Boot{radio::Band::Fm};

/// The patch of the boot as the copy in use holds it: the copy on U3 is
/// damaged, the internal one is good.
// uses-cert: stamp GOLD 6D74-55CD-FC2B-BEB0
class PatchOfTheCopy final : public radio::IImageSource {
public:
    /// Reads the good patch and the copy the images chose; both must
    /// outlive this image.
    // uses-cert: stamp GOLD BABB-3200-92DE-65B2
    PatchOfTheCopy(const radio::IImageSource& good,
                   const radio::ChosenImages& chosen) noexcept
        : good_(good), chosen_(chosen)
    {
    }

    /// Bytes of the good patch.
    // uses-cert: stamp GOLD 775E-ABD9-CF2D-9066
    [[nodiscard]] core::Size<core::bytes> size() const noexcept override
    {
        return good_.size();
    }

    /// The bytes of the good patch.
    // uses-cert: stamp GOLD F574-994A-88F1-CC80
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::ImageOffset offset,
        std::span<std::uint8_t> out) const override
    {
        return good_.read(offset, out);
    }

    /// The CRC of the good patch, off by one while U3 is in use.
    // uses-cert: stamp GOLD 57B0-3F94-964C-F445
    [[nodiscard]] core::Crc32 expectedCrc() const noexcept override
    {
        const bool onU3 =
            chosen_.report().source.kind() == radio::ImageSourceKind::U3;
        return core::Crc32{good_.expectedCrc().value() + (onU3 ? 1U : 0U)};
    }

private:
    const radio::IImageSource& good_;
    const radio::ChosenImages& chosen_;
};

/// The images of the rig, U3 first, with a patch damaged on U3 only.
// uses-cert: stamp GOLD C0CA-C539-EE88-29C1
struct FallbackImages {
    /// U3 first over the store of the seams.
    // uses-cert: stamp GOLD E670-BE30-80C3-9773
    explicit FallbackImages(const radio_test::ServiceSeams& seams)
        : base(seams, radio::SourcePriority::U3First)
    {
    }

    /// The synthetic images and the choice of the copy.
    radio_test::ServiceImages base;
    /// The patch the loader reads.
    PatchOfTheCopy patch{base.synthetic.patch, base.chosen};
};

/// A service whose file on U3 is mounted once the service is built, and
/// whose copy on U3 does not boot.
// uses-cert: stamp GOLD 60BE-8DA2-FF2F-2D31
struct FallbackRig {
    /// A rig over a store of this kind.
    // uses-cert: stamp GOLD 7338-C417-B496-C7AE
    explicit FallbackRig(StoreSetup setup = StoreSetup::Good)
        : seams(setup, bench.time)
    {
        seams.u3.why = std::nullopt;
    }

    /// Boots FM.
    // uses-cert: stamp GOLD 89B2-B82B-1C3C-DA34
    radio::CommandStatus bootFm() { return service.handle(kBootFm); }

    /// The copy the health names.
    // uses-cert: stamp GOLD 4E7A-3739-23AB-E59B
    [[nodiscard]] std::optional<SourceChoice> source() const
    {
        const auto images = service.health().images;
        return images ? std::optional{images->source} : std::nullopt;
    }

    /// Clock, journal and boot chip.
    radio_test::Bench bench;
    /// Chip the service talks to.
    radio_test::ServiceChip chip{bench.chip};
    /// Store, U3, analog side and watchdog.
    radio_test::ServiceSeams seams;
    /// Lines and transport.
    radio_test::ServiceWires wires{bench, chip, seams.analog};
    /// Images of the boot and of the store.
    FallbackImages images{seams};
    /// Boot of the chip.
    radio::BootLoader loader{
        {wires.transport, wires.gates.rstb, wires.delay, bench.time,
         wires.setup},
        {images.patch, images.base.synthetic.fm, images.base.synthetic.dab},
        seams.crystal};
    /// The unit under test.
    radio::RadioService service{{loader, wires.transport, wires.stc,
                                 images.base.chosen, wires.gates.window,
                                 seams.alive,
                                 {{seams.crystal, seams.store,
                                   wires.delay, radio_test::kFallbackResolved},
                                  {seams.scans.box, bench.time,
                                   seams.scans.crystal}}}};
};

}  // namespace

/// Every boot chooses again, and the health names the copy chosen: U3,
/// once its volume is mounted after the service was built.
// uses-cert: stamp GOLD 68E6-CD49-E9C2-9211
TEST(ImageFallback, NamesTheCopyChosenAtTheBoot)
{
    ServiceRig rig{StoreSetup::Good, radio::SourcePriority::U3First};
    ASSERT_EQ(rig.service.health().images->source,
              SourceChoice::internal(FallbackReason::NotMounted));
    rig.seams.u3.why = std::nullopt;
    ASSERT_TRUE(rig.service.handle(kBootFm).outcome.has_value());
    EXPECT_EQ(rig.service.health().images->source, SourceChoice::u3());
}

/// A boot from U3 that fails is tried once more from the internal store,
/// which boots, and the health says why U3 was left.
// uses-cert: stamp GOLD 50D7-5724-FE88-B559
TEST(ImageFallback, BootsAgainFromTheInternalStore)
{
    FallbackRig rig;
    const auto status = rig.bootFm();
    ASSERT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::Booted);
    EXPECT_EQ(rig.source(), SourceChoice::internal(FallbackReason::CrcBad));
}

/// An internal store that cannot boot is not tried after U3 failed.
// uses-cert: stamp GOLD 39A4-ABBD-2F40-AEC6
TEST(ImageFallback, NeverBootsAnInternalStoreThatCannotBoot)
{
    FallbackRig rig{StoreSetup::Erased};
    const auto status = rig.bootFm();
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::ImageMissing);
    EXPECT_EQ(rig.source(),
              SourceChoice::internal(FallbackReason::CrcBad));
}

/// A boot from the internal store that fails has nothing to fall back to.
// uses-cert: stamp GOLD 795E-129F-5B97-24E1
TEST(ImageFallback, TriesTheInternalStoreOnlyOnce)
{
    ServiceRig rig;
    rig.images.synthetic.patch.corrupt();
    const auto status = rig.service.handle(kBootFm);
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::ImageCorrupt);
    EXPECT_EQ(rig.service.health().images->source,
              SourceChoice::internal(FallbackReason::Priority));
}
