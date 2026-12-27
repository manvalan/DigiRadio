// uses-cert: stamp-file GOLD 2A74-D78F-6142-AE6A
/// @file
/// A chosen source the test sets, shared by the adapter tests.
#pragma once

#include "svc/chosen_source.hpp"

namespace dsp_ports::test {

/// The radio on FM until the test says otherwise.
// uses-cert: stamp GOLD 8875-78EC-AC19-6EBF
class FixedSource final : public svc::IChosenSource {
public:
    /// The source set.
    // uses-cert: stamp GOLD 8A1D-4D9A-77EC-2FF4
    svc::AudioSource current() const noexcept override { return chosen; }

    /// What the test chose.
    svc::AudioSource chosen{svc::AudioSource::Fm};
};

}  // namespace dsp_ports::test
