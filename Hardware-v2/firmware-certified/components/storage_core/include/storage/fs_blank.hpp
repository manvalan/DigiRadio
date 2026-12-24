// uses-cert: stamp-file GOLD 7905-9F19-73A2-D964
/// @file
/// Whether U3 holds nothing, judged on a sample of it: only such a part may
/// be formatted without a person.
#pragma once

#include "platform/platform_error.hpp"
#include "storage/block_reader.hpp"
#include "storage/fs_volume.hpp"

namespace storage {

/// Reads the sampled zones of kU3FsRegion through the reader, whose offsets
/// are those of U3, and stops at the first byte that is not erased. A read
/// that fails or comes short is an error, never Blank.
[[nodiscard]] platform::PlatformResult<FsContent> sampledContent(
    IBlockReader& reader);

}  // namespace storage
