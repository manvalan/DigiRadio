// uses-cert: stamp-file GOLD 20F1-FE54-FB56-4832
/// @file
/// The work on the radio page once U3 is mounted: fill, then read.
#pragma once

#include "composition/page_first_fill.hpp"
#include "composition/page_loader.hpp"
#include "storage/mounted_hook.hpp"

namespace composition {

/// Once per boot, on the fs task: writes the built-in page to U3 when the
/// file is missing or older, then reads the file back and stages it. Until
/// then, and when either step fails, the built-in copy is served.
// uses-cert: stamp GOLD 8A90-F338-00DA-EC82
class PageFilesHook final : public storage::IMountedHook {
public:
    /// Both must outlive the hook.
    // uses-cert: stamp GOLD D27F-78F4-61C2-F57A
    PageFilesHook(const PageFirstFill& fill, PageLoader& loader) noexcept
        : fill_(fill), loader_(loader)
    {
    }

    /// Fills, then loads. A failed fill is not reported apart: the load
    /// that follows says what the file is.
    void afterMount(storage::IFileWriter& writer,
                    const storage::IFileReader& reader) override;

private:
    const PageFirstFill& fill_;
    PageLoader& loader_;
};

}  // namespace composition
