// uses-cert: stamp-file GOLD 4DF5-F7C8-CAF2-89EB
/// @file
/// The cached reading of a check, shared between its owner and its readers.
#pragma once

#include <mutex>

#include "diag/diag_check.hpp"

namespace diag {

/// Keeps the last reading the owner of a peripheral published. publish()
/// runs in the task of the owner; read() may run in any task. Before the
/// first publish() it reads NotRun, "not_read".
// uses-cert: stamp GOLD E057-19BC-8998-3996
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
