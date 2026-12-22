// uses-cert: stamp-file GOLD EF7B-5535-C1D7-C012
/// @file
/// The three images of the store.

#include "radio/store_images.hpp"

#include "radio/store_inspector.hpp"

namespace radio {

namespace {

/// The entry of an image; an empty one when there is no header.
// uses-cert: stamp GOLD B223-641A-FD02-F8A8
BlobEntry entryOf(const RadioResult<StoreHeader>& header, BlobId id)
{
    return header ? header->entry(id) : BlobEntry{};
}

}  // namespace

// uses-cert: stamp GOLD B582-8A74-AC14-0106
StoreImages::StoreImages(const IFlashReader& flash)
    : StoreImages(flash, readStoreHeader(flash))
{
}

// uses-cert: stamp GOLD B0BF-6169-F9C9-D467
StoreImages::StoreImages(const IFlashReader& flash,
                         const RadioResult<StoreHeader>& header)
    : patch_(flash, entryOf(header, BlobId::RomPatch)),
      fm_(flash, entryOf(header, BlobId::FmImage)),
      dab_(flash, entryOf(header, BlobId::DabImage))
{
}

// uses-cert: stamp GOLD C0BB-8D01-ADBD-2677
BootImages StoreImages::images() const noexcept
{
    return BootImages{patch_, fm_, dab_};
}

}  // namespace radio
