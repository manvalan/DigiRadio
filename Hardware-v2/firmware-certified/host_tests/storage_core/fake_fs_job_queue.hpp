// uses-cert: stamp-file GOLD 5D93-1E6F-B688-2859
/// @file
/// Stand-in for the queue of the fs task, safe between threads.
#pragma once

#include <deque>
#include <mutex>
#include <optional>
#include <vector>

#include "storage/fs_job.hpp"

namespace storage_test {

/// Queue that keeps the jobs and remembers how long each take would wait.
// uses-cert: stamp GOLD 5177-D6F1-720F-843E
class FakeFsJobQueue final : public storage::IFsJobQueue {
public:
    // uses-cert: stamp GOLD B98A-822A-7025-1AF1
    [[nodiscard]] platform::PlatformStatus push(storage::FsJob job) override
    {
        const std::lock_guard hold{lock_};
        if (pushResult) {
            jobs_.push_back(job);
        }
        return pushResult;
    }

    // uses-cert: stamp GOLD 7441-F6B3-0506-457C
    [[nodiscard]] std::optional<storage::FsJob> take(
        core::Delay<core::ms> wait) override
    {
        const std::lock_guard hold{lock_};
        waits.push_back(wait);
        if (jobs_.empty()) {
            return std::nullopt;
        }
        const storage::FsJob job = jobs_.front();
        jobs_.pop_front();
        return job;
    }

    /// Jobs waiting now.
    // uses-cert: stamp GOLD 2053-811A-FA72-DE26
    [[nodiscard]] std::size_t size() const
    {
        const std::lock_guard hold{lock_};
        return jobs_.size();
    }

    /// What the next pushes answer.
    platform::PlatformStatus pushResult{};
    /// The waits asked for, in order.
    std::vector<core::Delay<core::ms>> waits;

private:
    mutable std::mutex lock_;
    std::deque<storage::FsJob> jobs_;
};

}  // namespace storage_test
