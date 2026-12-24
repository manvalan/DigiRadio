// uses-cert: stamp-file GOLD BD05-9BF3-4C08-426C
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

}  // namespace

// uses-cert: stamp GOLD 62E2-AA44-B7FC-2021
api::DiagCheck fsDiagOf(const storage::FsSnapshot& snapshot)
{
    return {std::string{kCheckName}, outcomeOf(snapshot),
            std::string{
                kReasonNames[std::to_underlying(snapshot.diag.reason)]}};
}

}  // namespace storage_health
