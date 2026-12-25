// uses-cert: stamp-file GOLD 6BB4-D94C-1C94-5CB7
/// @file
/// The order of the work on the page file.

#include "composition/page_files_hook.hpp"

namespace composition {

// uses-cert: stamp GOLD D9DB-2A5C-9DBF-31ED
void PageFilesHook::afterMount(storage::IFileWriter& writer,
                               const storage::IFileReader& reader)
{
    static_cast<void>(fill_.fill(writer, reader));
    loader_.load(reader);
}

}  // namespace composition
