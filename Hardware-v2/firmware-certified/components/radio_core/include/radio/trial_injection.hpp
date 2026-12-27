// uses-cert: stamp-file GOLD 4FEC-7ADF-8EB3-B350
/// @file
/// The injection of the trial image, chosen at run time.
#pragma once

#include <atomic>

#include "radio/tune_injection.hpp"

namespace radio {

/// Starts Automatic and keeps what it is told, in RAM only. Safe for any
/// task: the choice reaches the chip at the next DAB tune.
// uses-cert: stamp GOLD 7A35-1283-78A9-D5C2
class TrialInjection final : public ITuneInjection {
public:
    /// The next DAB tunes ask for this injection.
    void choose(TuneInjection injection) noexcept;

    /// The injection of the next tune.
    [[nodiscard]] TuneInjection injection() const noexcept override;

private:
    std::atomic<TuneInjection> chosen_{TuneInjection::Automatic};
};

}  // namespace radio
