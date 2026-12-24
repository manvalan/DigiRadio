// uses-cert: stamp-file GOLD A087-76AA-4672-C215
/// @file
/// Expected values of the bridge session, exchange and server tests.
#pragma once

#include <chrono>
#include <cstddef>

#include "dsp/net_address.hpp"

namespace dsp::test {

/// The client named at the opening, and another one.
constexpr Ipv4Address kBridgePeer{Ipv4Octets{192, 168, 1, 20}};
constexpr Ipv4Address kOtherPeer{Ipv4Octets{192, 168, 1, 21}};

/// Just under the idle time, and the step that reaches it.
constexpr std::chrono::milliseconds kAlmostIdle{899999};
constexpr std::chrono::milliseconds kLastMoment{1};

/// Largest free block just under what an opening asks for.
constexpr std::size_t kShortBlock = 143359;
constexpr std::size_t kAmpleBlock = 200000;

/// A wait that always suffices in a test, and one that runs out.
constexpr std::chrono::milliseconds kLongWait{5000};
constexpr std::chrono::milliseconds kShortWait{10};

/// Sends answered per client in the server tests.
constexpr std::size_t kTwoAnswers = 2;

}  // namespace dsp::test
