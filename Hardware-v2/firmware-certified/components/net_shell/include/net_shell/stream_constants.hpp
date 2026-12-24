// uses-cert: stamp-file GOLD 0442-7D59-5C76-CB69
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
