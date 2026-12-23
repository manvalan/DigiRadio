// uses-cert: stamp-file GOLD 1632-0EEB-4717-5B5D
/// @file
/// Outcome of the filesystem check.
#include "storage_health/fs_diag_check.hpp"

#include <cstdint>
#include <string_view>
#include <utility>

#include "diag/diag_checks.hpp"
#include "storage_health/fs_health_constants.hpp"

namespace storage_health {
namespace {

/// What the snapshot says about the check.
// uses-cert: stamp GOLD 2391-25B1-1E4D-8A00
diag::Outcome outcomeOf(storage::FsState state) noexcept
{
    if (state == storage::FsState::Starting ||
        state == storage::FsState::Formatting) {
        return diag::Outcome::NotRun;
    }
    return state == storage::FsState::Mounted ? diag::Outcome::Passed
                                              : diag::Outcome::Failed;
}

/// The words that go with the outcome.
// uses-cert: stamp GOLD 3946-7E39-491B-9EB8
std::string_view detailOf(const storage::FsSnapshot& snapshot) noexcept
{
    if (snapshot.state == storage::FsState::Mounted) {
        return diag::kOkDetail;
    }
    if (snapshot.state == storage::FsState::Formatting) {
        return kStateNames[std::to_underlying(snapshot.state)];
    }
    return kReasonNames[std::to_underlying(snapshot.diag.reason)];
}

}  // namespace

// uses-cert: stamp GOLD 3C11-55AA-8B70-9004
diag::Reading fsReadingOf(const storage::FsSnapshot& snapshot,
                          core::Instant<core::ms> now) noexcept
{
    return diag::makeReading(
        outcomeOf(snapshot.state), detailOf(snapshot),
        static_cast<std::uint32_t>(now.fromOrigin().value()));
}

// uses-cert: stamp GOLD F65E-A969-288B-EC5F
diag::Reading FsDiagCheck::read() const
{
    const storage::FsSnapshot snapshot = source_.snapshot();
    return fsReadingOf(snapshot, clock_.now());
}

}  // namespace storage_health
