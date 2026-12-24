// uses-cert: stamp-file GOLD 1641-E0A7-0A3E-FF59
/// @file
/// A source of the time the test fills.
#pragma once

#include <optional>

#include "svc/time_ports.hpp"

namespace svc_test {

/// Answers the sample it was given, if any.
// uses-cert: stamp GOLD F478-3B9F-2808-469E
class FakeTimeSource final : public svc::ITimeSource {
public:
    /// Sets the sample answered from now on.
    // uses-cert: stamp GOLD 2574-EFD4-75E1-3A0E
    void set(const svc::TimeSample& sample) { sample_ = sample; }

    /// The sample set by the test.
    // uses-cert: stamp GOLD FDF2-6919-B1C8-FD42
    [[nodiscard]] std::optional<svc::TimeSample> latest() const override
    {
        return sample_;
    }

private:
    std::optional<svc::TimeSample> sample_;
};

}  // namespace svc_test
