// uses-cert: stamp-file GOLD E1DD-EE7A-F8CB-B3AB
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
// uses-cert: stamp GOLD CD4C-9949-5EE5-58A7
class FakeFsJobQueue final : public storage::IFsJobQueue {
public:
    // uses-cert: stamp GOLD 6F68-E7BA-F981-E218
    [[nodiscard]] platform::PlatformStatus push(storage::FsJob job) override
    {
        const std::lock_guard hold{lock_};
        if (pushResult) {
            jobs_.push_back(job);
        }
        return pushResult;
    }

    // uses-cert: stamp GOLD F252-BDD8-C91A-0C42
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
    // uses-cert: stamp GOLD 7C71-B184-5735-79A5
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
