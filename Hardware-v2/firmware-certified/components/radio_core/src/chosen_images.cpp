// uses-cert: stamp-file GOLD B048-1BCC-B6DC-69B0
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
// uses-cert: stamp GOLD FF16-8B27-82B6-63E0
StoreReport inspected(const IFlashReader& flash)
{
    std::array<std::uint8_t, kStoreScratchBytes> scratch{};
    return inspectStore(flash, scratch);
}

/// Why a store in this state cannot be used; empty when it can.
// uses-cert: stamp GOLD AE04-6B74-0F96-F60A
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

// uses-cert: stamp GOLD 977A-E3F4-0345-85A2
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

// uses-cert: stamp GOLD 4958-586A-C1B9-6C8A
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

// uses-cert: stamp GOLD B919-A6DD-74B8-48E8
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

// uses-cert: stamp GOLD B1BD-7325-EC9F-4CED
BootImages ChosenImages::images() const noexcept
{
    return switched_.images();
}

// uses-cert: stamp GOLD CA8D-75E0-2CD2-18B1
const ImagesReport& ChosenImages::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD C820-3892-145F-2639
ChosenImages::U3Look ChosenImages::lookAtU3() const
{
    if (const auto why = u3_.unavailability()) {
        return U3Look{why, StoreReport{}};
    }
    const StoreReport store = inspected(u3_);
    return U3Look{reasonOf(store.state), store};
}

// uses-cert: stamp GOLD 1002-2F15-C9A4-95DD
void ChosenImages::useU3(const StoreReport& store)
{
    u3Images_.emplace(u3_);
    switched_.aim(u3Images_->images());
    report_ = ImagesReport{SourceChoice::u3(), store};
}

// uses-cert: stamp GOLD A82E-9C0A-3DC3-62E8
void ChosenImages::useInternal(FallbackReason why)
{
    switched_.aim(internal_.images());
    report_ = ImagesReport{SourceChoice::internal(why), internalStore_};
}

}  // namespace radio
