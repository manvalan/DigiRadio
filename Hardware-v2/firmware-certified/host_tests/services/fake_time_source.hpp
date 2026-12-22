// uses-cert: stamp-file GOLD 90B9-F1E9-3D0D-A6BD
/// @file
/// A source of the time the test fills.
#pragma once

#include <optional>

#include "svc/time_ports.hpp"

namespace svc_test {

/// Answers the sample it was given, if any.
// uses-cert: stamp GOLD D682-2266-E37C-3BEF
class FakeTimeSource final : public svc::ITimeSource {
public:
    /// Sets the sample answered from now on.
    // uses-cert: stamp GOLD 0A37-8056-F423-9B7A
    void set(const svc::TimeSample& sample) { sample_ = sample; }

    /// The sample set by the test.
    // uses-cert: stamp GOLD B8F3-CAC4-A4BF-9EDE
    [[nodiscard]] std::optional<svc::TimeSample> latest() const override
    {
        return sample_;
    }

private:
    std::optional<svc::TimeSample> sample_;
};

}  // namespace svc_test
