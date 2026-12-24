// uses-cert: stamp-file GOLD F9BA-F619-E7CF-CEA9
/// @file
/// Times and sizes of the SigmaStudio+ bridge. Values only: no function
/// lives here.
#pragma once

#include <chrono>
#include <cstddef>

#include "dsp/byte_count.hpp"
#include "dsp/net_address.hpp"

namespace dsp {

/// Port of the SigmaStudio+ TCP/IP channel, as in the legacy bridge.
constexpr TcpPort kSigmaPort{8086};

/// Without an admitted request for this long, the bridge closes.
constexpr std::chrono::seconds kBridgeIdle{900};

/// Longest wait of the network task for the DSP task to answer a request.
constexpr std::chrono::milliseconds kSigmaExchangeWait{2000};

/// Longest wait of the network task for a client or its bytes before it
/// looks at the bridge again.
constexpr std::chrono::milliseconds kSigmaPoll{200};

/// Largest free block of the heap an opening asks for: the message buffer,
/// the copy of its request and a margin. To be checked against the peak
/// measured on the board.
constexpr ByteCount kSigmaMinFreeBlock{143360};

}  // namespace dsp
