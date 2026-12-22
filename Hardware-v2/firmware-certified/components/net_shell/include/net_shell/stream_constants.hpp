// uses-cert: stamp-file GOLD 422B-D83F-8BDA-9B4C
/// @file
/// Block sizes of the routes that move a binary body block by block.
#pragma once

#include "core/quantity.hpp"

namespace net_shell {

/// Bytes of one block of a slide that is sent.
constexpr core::Size<core::bytes> kSlideChunkBytes{2048};

/// Bytes of one block of the page of the board that is sent.
constexpr core::Size<core::bytes> kPageChunkBytes{2048};

/// Bytes of one block of an upload that is received.
constexpr core::Size<core::bytes> kUploadChunkBytes{4096};

}  // namespace net_shell
