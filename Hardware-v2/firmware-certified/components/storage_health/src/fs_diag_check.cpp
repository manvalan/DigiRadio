// uses-cert: stamp-file GOLD A653-3A5A-472F-2352
/// @file
/// Outcome of the filesystem check.
#include "storage_health/fs_diag_check.hpp"

#include <string>
#include <utility>

#include "storage_health/fs_health_constants.hpp"

namespace storage_health {
namespace {

/// What the snapshot says about the check.
// uses-cert: stamp GOLD E4E7-7E69-7F5A-11BD
api::CheckOutcome outcomeOf(const storage::FsSnapshot& snapshot) noexcept
{
    if (snapshot.state == storage::FsState::Starting ||
        snapshot.state == storage::FsState::Formatting) {
        return api::CheckOutcome::NotRun;
    }
    return snapshot.state == storage::FsState::Mounted
               ? api::CheckOutcome::MeasuredOk
               : api::CheckOutcome::MeasuredFailed;
}

/// The word of the check: the state when the fs task did not start, the
/// reason of the mount otherwise.
// uses-cert: stamp GOLD 66F1-038C-2C28-B9B5
std::string_view detailOf(const storage::FsSnapshot& snapshot) noexcept
{
    if (snapshot.state == storage::FsState::TaskFailed) {
        return kStateNames[std::to_underlying(snapshot.state)];
    }
    return kReasonNames[std::to_underlying(snapshot.diag.reason)];
}

}  // namespace

// uses-cert: stamp GOLD 3F38-C3E6-37A9-4B79
api::DiagCheck fsDiagOf(const storage::FsSnapshot& snapshot)
{
    return {std::string{kCheckName}, outcomeOf(snapshot),
            std::string{detailOf(snapshot)}};
}

}  // namespace storage_health
