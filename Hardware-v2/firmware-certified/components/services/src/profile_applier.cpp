// uses-cert: stamp-file GOLD A6A7-1894-2ABB-2FEB
/// @file
/// The profile applied at a change of source.

#include "svc/profile_applier.hpp"

namespace svc {

// uses-cert: stamp GOLD CF88-6F6D-9D66-6AAE
ProfileApplier::ProfileApplier(const ProfileBook& book,
                               ISoundProfileSink& sink)
    : book_(book), sink_(sink)
{
}

// uses-cert: stamp GOLD 2954-2F95-32CB-B03F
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

// uses-cert: stamp GOLD 5E66-335A-A263-CE9F
ProfileApply ProfileApplier::lastApply() const noexcept { return last_; }

}  // namespace svc
