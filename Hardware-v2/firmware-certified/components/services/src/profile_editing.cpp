// uses-cert: stamp-file GOLD A705-5F82-5C2A-9CC9
/// @file
/// Changes to the profile of the source in use.

#include "svc/profile_editing.hpp"

#include <array>
#include <utility>

namespace svc {

namespace {

/// What each sink error that is not a hold is to who asked for the change,
/// in the order of SinkError.
constexpr auto kEditErrors = std::to_array<ProfileEditError>({
    ProfileEditError::AnalogOff, ProfileEditError::NotReady,
    ProfileEditError::Timeout, ProfileEditError::Failed,
    ProfileEditError::Rejected});

static_assert(kEditErrors.size()
                  == std::to_underlying(SinkError::HeldStopping),
              "every sink error before the holds needs its edit error");

/// What a failure of the sink is to who asked for the change.
// uses-cert: stamp GOLD 87E3-0220-A315-E49D
ProfileEditError editErrorOf(SinkError error)
{
    if (isHeld(error)) {
        return ProfileEditError::Held;
    }
    return kEditErrors[std::to_underlying(error)];
}

}  // namespace

// uses-cert: stamp GOLD 469E-4B8C-AD44-2B41
ProfileEditing::ProfileEditing(ProfileBook& book, ISoundProfileSink& sink,
                               ISourceHold& source, const IMillisClock& clock)
    : book_(book), sink_(sink), source_(source), clock_(clock)
{
}

// uses-cert: stamp GOLD C8D5-D709-FB8A-860F
ActiveProfile ProfileEditing::read() const
{
    const SourceHold held = source_.hold();
    // The last radio band always has a profile.
    const ProfiledSource source = profiledSource(held.current)
                                      .value_or(*profiledSource(
                                          held.lastRadio));
    return {source, book_.profileOf(source)};
}

// uses-cert: stamp GOLD D4E3-16E0-AB87-B33A
std::expected<void, ProfileEditError> ProfileEditing::change(
    const ProfilePatch& patch)
{
    if (!book_.writable()) {
        return std::unexpected(ProfileEditError::ReadOnly);
    }
    const SourceHold held = source_.hold();
    const auto source = profiledSource(held.current);
    if (!source) {
        return std::unexpected(ProfileEditError::NoProfile);
    }
    return changeHeld(*source, patch);
}

// uses-cert: stamp GOLD 7376-E28B-1914-D1F0
std::expected<void, ProfileEditError> ProfileEditing::changeHeld(
    ProfiledSource source, const ProfilePatch& patch)
{
    const core::SoundProfile old = book_.profileOf(source);
    const auto next = patched(old, patch);
    if (!next) {
        return std::unexpected(ProfileEditError::LockedStage);
    }
    if (*next == old) {
        return {};
    }
    return writeThrough(source, old, *next);
}

// uses-cert: stamp GOLD 26A5-1CC0-D737-77E3
std::expected<void, ProfileEditError> ProfileEditing::writeThrough(
    ProfiledSource source, const core::SoundProfile& old,
    const core::SoundProfile& next)
{
    if (const auto applied = sink_.apply(source, next); !applied) {
        // The DSP may have taken part of the new one. The error reported is
        // the first; a failed write back is healed by the next apply.
        static_cast<void>(sink_.apply(source, old));
        return std::unexpected(editErrorOf(applied.error()));
    }
    if (!book_.put(source, next, clock_.now())) {
        return std::unexpected(ProfileEditError::ReadOnly);
    }
    return {};
}

}  // namespace svc
