// uses-cert: stamp-file GOLD 6B7E-3FE1-3D37-5453
/// @file
/// The choice of the copy of the images.
#include "radio/chosen_images.hpp"

#include <array>
#include <cstdint>

#include "radio/service_constants.hpp"
#include "radio/store_inspector.hpp"

namespace radio {

namespace {

/// The store checked through a buffer on the stack.
// uses-cert: stamp GOLD 2681-4311-63F8-5416
StoreReport inspected(const IFlashReader& flash)
{
    std::array<std::uint8_t, kStoreScratchBytes> scratch{};
    return inspectStore(flash, scratch);
}

/// Why a store in this state cannot be used; empty when it can.
// uses-cert: stamp GOLD F4AF-B98E-5B99-BBAD
std::optional<FallbackReason> reasonOf(StoreState state) noexcept
{
    switch (state) {
    case StoreState::Valid:
        return std::nullopt;
    case StoreState::CrcBad:
        return FallbackReason::CrcBad;
    case StoreState::Absent:
        break;
    }
    return FallbackReason::HeaderBad;
}

}  // namespace

// uses-cert: stamp GOLD 8FF5-6546-A2E3-9B25
ChosenImages::ChosenImages(const ImageCopies& copies,
                           SourcePriority priority)
    : internal_(copies.internal),
      internalStore_(inspected(copies.internal)),
      u3_(copies.u3),
      switched_(internal_.images()),
      report_{SourceChoice::internal(FallbackReason::Priority),
              internalStore_},
      priority_(priority)
{
}

// uses-cert: stamp GOLD 101F-2E82-6546-518B
const ImagesReport& ChosenImages::choose()
{
    const bool internalValid = internalStore_.state == StoreState::Valid;
    if (priority_ == SourcePriority::InternalFirst && internalValid) {
        useInternal(FallbackReason::Priority);
        return report_;
    }
    const U3Look u3 = lookAtU3();
    if (u3.why.has_value()) {
        useInternal(*u3.why);
    } else {
        useU3(u3.store);
    }
    return report_;
}

// uses-cert: stamp GOLD D66C-3709-5552-AC7F
bool ChosenImages::fallBack(RadioError failure)
{
    if (report_.source.kind() != ImageSourceKind::U3) {
        return false;
    }
    std::optional<FallbackReason> why = u3_.unavailability();
    if (failure == RadioError::ImageCorrupt) {
        why = FallbackReason::CrcBad;
    }
    if (failure == RadioError::ImageMissing) {
        why = FallbackReason::HeaderBad;
    }
    if (!why.has_value()) {
        return false;
    }
    useInternal(*why);
    return true;
}

// uses-cert: stamp GOLD BF67-474B-F0AF-9B29
BootImages ChosenImages::images() const noexcept
{
    return switched_.images();
}

// uses-cert: stamp GOLD 67CF-1C3B-C516-940C
const ImagesReport& ChosenImages::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD 05FA-E72C-8317-3C7C
ChosenImages::U3Look ChosenImages::lookAtU3() const
{
    if (const auto why = u3_.unavailability()) {
        return U3Look{why, StoreReport{}};
    }
    const StoreReport store = inspected(u3_);
    return U3Look{reasonOf(store.state), store};
}

// uses-cert: stamp GOLD A900-EFFC-88A9-1ABE
void ChosenImages::useU3(const StoreReport& store)
{
    u3Images_.emplace(u3_);
    switched_.aim(u3Images_->images());
    report_ = ImagesReport{SourceChoice::u3(), store};
}

// uses-cert: stamp GOLD D8EA-4DB4-041F-6230
void ChosenImages::useInternal(FallbackReason why)
{
    switched_.aim(internal_.images());
    report_ = ImagesReport{SourceChoice::internal(why), internalStore_};
}

}  // namespace radio
