// uses-cert: stamp-file GOLD 920B-68B2-8CB3-8CE6
/// @file
/// Outcome of the filesystem check.
#include "storage_health/fs_diag_check.hpp"

#include <string>
#include <utility>

#include "storage_health/fs_health_constants.hpp"

namespace storage_health {
namespace {

/// What the snapshot says about the check.
// uses-cert: stamp GOLD E069-0261-3DCA-DEB1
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

}  // namespace

// uses-cert: stamp GOLD 24FA-96EC-5D4D-8C7C
api::DiagCheck fsDiagOf(const storage::FsSnapshot& snapshot)
{
    return {std::string{kCheckName}, outcomeOf(snapshot),
            std::string{
                kReasonNames[std::to_underlying(snapshot.diag.reason)]}};
}

}  // namespace storage_health
