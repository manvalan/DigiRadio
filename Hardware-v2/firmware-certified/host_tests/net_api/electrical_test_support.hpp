// uses-cert: stamp-file GOLD 465C-ECE3-0EC1-358E
/// @file
/// A power side the tests of the electrical route drive: status cell,
/// history, loads and the endpoint over them.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "api/electrical_codec.hpp"
#include "api/electrical_endpoint.hpp"
#include "electrical_samples.hpp"
#include "endpoint_test_support.hpp"

namespace api_test {

/// The route over a real history and status cell.
// uses-cert: stamp GOLD F70D-A77B-8CB6-B66D
struct ElectricalRig {
    /// The history, the clock, the loads and the sampler.
    power_test::SamplerRig samples;
    /// The status cell.
    power::PowerStatusCell status;
    /// The command gate.
    FakeCommandGate gate;
    /// The route.
    api::ElectricalEndpoint endpoint{ports()};

    /// The ports of the route over the parts above.
    // uses-cert: stamp GOLD 2CA9-AE9C-BCF4-FBDD
    [[nodiscard]] api::ElectricalPorts ports() const
    {
        return {status, samples.cell, samples.loads, gate};
    }

    /// A round of the monitor with this status at this minute.
    // uses-cert: stamp GOLD 0F38-7AC2-9777-8B11
    void round(const power::PowerStatus& read, std::uint32_t minute)
    {
        status.onRound(read, {});
        samples.status = read;
        samples.roundAt(minute * power_test::kMinuteMs);
    }

    /// The answer to a GET with this query.
    // uses-cert: stamp GOLD 996E-A538-C96C-A6EA
    [[nodiscard]] boot::HttpResponse get(
        const std::string& query = std::string())
    {
        boot::HttpRequest request = requestOf(boot::HttpMethod::Get);
        request.query = query;
        return endpoint.handle(request);
    }
};

/// Whether the body holds the part.
// uses-cert: stamp GOLD C517-5C0B-3E73-889C
inline bool holds(const std::string& body, const std::string& part)
{
    return body.find(part) != std::string::npos;
}

}  // namespace api_test
