// Builds the Si4684 image store from three files with the v1 layout code
// (the code the store filler runs) and judges it with the certified firmware's
// own reading code. Nothing is reimplemented here. Run it with check.sh.
//
//   store_check <rom_patch> <dab> <fm> [<store.bin to write>]

#include "core/BlobStore.hpp"
#include "core/flash_map.hpp"
#include "radio/flash_reader.hpp"
#include "radio/store_inspector.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

namespace {

using Bytes = std::vector<std::uint8_t>;

constexpr std::uint8_t kErased = 0xFF;
constexpr std::size_t kCapacity = 0x200000; // Si4684ImageStore::kCapacity
static_assert(core::kImageStoreRegion.length().value() == kCapacity);

class MemoryFlash final : public radio::IFlashReader {
public:
    explicit MemoryFlash(const Bytes& bytes) : bytes_(bytes) {}
    radio::RadioResult<std::size_t> read(
        radio::StoreOffset offset,
        std::span<std::uint8_t> out) const override
    {
        const auto at = std::min(
            static_cast<std::size_t>(offset.fromOrigin().value()),
            bytes_.size());
        const std::size_t count = std::min(out.size(), bytes_.size() - at);
        std::copy_n(bytes_.begin() + at, count, out.begin());
        return count;
    }

private:
    const Bytes& bytes_;
};

/** Same steps as Si4684ImageStore::fillFrom(), on an erased store. */
bool build(const std::array<Bytes, core::kBlobCount>& files, Bytes& store)
{
    std::array<std::uint32_t, core::kBlobCount> sizes{};
    std::array<std::uint32_t, core::kBlobCount> crcs{};
    for (std::size_t i = 0; i < core::kBlobCount; ++i) {
        sizes[i] = static_cast<std::uint32_t>(files[i].size());
        crcs[i] = core::blobCrc32(std::as_bytes(std::span(files[i])));
    }
    const auto header = core::layoutBlobStore(sizes, crcs, kCapacity);
    if (!header) {
        return false;
    }
    store.assign(kCapacity, kErased);
    for (std::size_t i = 0; i < core::kBlobCount; ++i) {
        std::copy(files[i].begin(), files[i].end(),
                  store.begin() + header->entries[i].offset);
    }
    const auto raw = core::serializeBlobStoreHeader(*header);
    std::memcpy(store.data(), raw.data(), raw.size());
    return true;
}

radio::StoreReport inspect(const Bytes& store)
{
    const MemoryFlash flash(store);
    std::array<std::uint8_t, core::kBlobSectorSize> scratch{};
    return radio::inspectStore(flash, scratch);
}

/** A damaged header, then a damaged image, must both be refused. */
bool refusesDamage(const Bytes& store)
{
    Bytes noHeader = store;
    noHeader[0] ^= 1;
    Bytes badImage = store;
    badImage[core::kBlobSectorSize] ^= 1;
    return inspect(noHeader).state != radio::StoreState::Valid
           && inspect(badImage).state == radio::StoreState::CrcBad;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc != 4 && argc != 5) {
        std::fprintf(stderr, "usage: %s patch dab fm [store.bin]\n", argv[0]);
        return 2;
    }
    std::array<Bytes, core::kBlobCount> files;
    for (std::size_t i = 0; i < core::kBlobCount; ++i) {
        std::ifstream in(argv[i + 1], std::ios::binary);
        if (!in) {
            std::fprintf(stderr, "cannot open %s\n", argv[i + 1]);
            return 2;
        }
        files[i].assign(std::istreambuf_iterator<char>(in), {});
    }
    Bytes store;
    if (!build(files, store)) {
        std::fprintf(stderr, "FAIL: empty image or no room in the store\n");
        return 1;
    }
    const radio::StoreReport report = inspect(store);
    // The certified report lists the images in BlobId order.
    const char* names[] = {"patch", "dab", "fm"};
    for (std::size_t i = 0; i < core::kBlobCount; ++i) {
        const auto& image = report.images[i];
        std::printf("%-5s size %7ld crc32 %08x %s\n", names[i],
                    static_cast<long>(image.size.value()),
                    static_cast<unsigned>(image.crc32.value()),
                    image.verdict == radio::ImageVerdict::Good ? "good"
                                                               : "BAD");
    }
    if (report.state != radio::StoreState::Valid || !refusesDamage(store)) {
        std::printf("FAIL: the certified reader does not accept this store\n");
        return 1;
    }
    if (argc == 5) {
        std::ofstream(argv[4], std::ios::binary)
            .write(reinterpret_cast<const char*>(store.data()),
                   static_cast<std::streamsize>(store.size()));
    }
    std::printf("OK: the certified reader reports the store valid\n");
    return 0;
}
