// uses-cert: stamp-file GOLD 089B-4F02-44B8-F4C1
/// @file
/// The profile applied at a change of source.

#include "svc/profile_applier.hpp"

namespace svc {

// uses-cert: stamp GOLD 83B8-BE17-3406-E497
ProfileApplier::ProfileApplier(const ProfileBook& book,
                               ISoundProfileSink& sink)
    : book_(book), sink_(sink)
{
}

// uses-cert: stamp GOLD 31C2-BBCB-099F-1699
std::expected<void, SourceError> ProfileApplier::apply(AudioSource source)
{
    const auto profiled = profiledSource(source);
    if (!profiled) {
        return {};
    }
    if (!sink_.apply(*profiled, book_.profileOf(*profiled))) {
        last_ = ProfileApply::Failed;
        return std::unexpected(SourceError::ProfileFailed);
    }
    last_ = ProfileApply::Applied;
    return {};
}

// uses-cert: stamp GOLD EB63-15D1-49B3-5E13
ProfileApply ProfileApplier::lastApply() const noexcept { return last_; }

}  // namespace svc
