// uses-cert: stamp-file GOLD 24CF-47F9-A23D-50B1
/// @file
/// The cached reading of a check, shared between its owner and its readers.
#pragma once

#include <mutex>

#include "diag/diag_check.hpp"

namespace diag {

/// Keeps the last reading the owner of a peripheral published. publish()
/// runs in the task of the owner; read() may run in any task. Before the
/// first publish() it reads NotRun, "not_read".
// uses-cert: stamp GOLD B7E7-EDE9-1D88-FB08
class ReadingCell final : public IDiagCheck {
public:
    /// Starts not read.
    ReadingCell() noexcept;

    /// Replaces the cached reading.
    void publish(const Reading& reading);

    /// The last published reading.
    [[nodiscard]] Reading read() const override;

private:
    mutable std::mutex mutex_;
    Reading last_;
};

}  // namespace diag
