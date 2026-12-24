// uses-cert: stamp-file GOLD 4F24-06E4-8D55-5CA4
/// @file
/// The three images of the store.

#include "radio/store_images.hpp"

#include "radio/store_inspector.hpp"

namespace radio {

namespace {

/// The entry of an image; an empty one when there is no header.
// uses-cert: stamp GOLD 12C5-8D40-80DD-E29F
BlobEntry entryOf(const RadioResult<StoreHeader>& header, BlobId id)
{
    return header ? header->entry(id) : BlobEntry{};
}

}  // namespace

// uses-cert: stamp GOLD D6A6-FBED-E220-A734
StoreImages::StoreImages(const IFlashReader& flash)
    : StoreImages(flash, readStoreHeader(flash))
{
}

// uses-cert: stamp GOLD 8D62-7355-7117-E150
StoreImages::StoreImages(const IFlashReader& flash,
                         const RadioResult<StoreHeader>& header)
    : patch_(flash, entryOf(header, BlobId::RomPatch)),
      fm_(flash, entryOf(header, BlobId::FmImage)),
      dab_(flash, entryOf(header, BlobId::DabImage))
{
}

// uses-cert: stamp GOLD FCB4-8366-722C-4216
BootImages StoreImages::images() const noexcept
{
    return BootImages{patch_, fm_, dab_};
}

}  // namespace radio
