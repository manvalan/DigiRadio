// uses-cert: stamp-file GOLD 8E2A-8547-D511-9CA0
/// @file
/// The compare and the write of the page file.

#include "composition/page_first_fill.hpp"

#include <algorithm>
#include <array>

#include "core/quantity.hpp"
#include "net_shell/page_envelope.hpp"
#include "net_shell/page_file_constants.hpp"

namespace composition {

namespace {

/// A size in bytes.
using Bytes = core::Size<core::bytes>;

/// The bytes of the gzip page, as the writer takes them.
// uses-cert: stamp GOLD A953-7461-1B41-537A
std::span<const std::uint8_t> bytesOf(std::span<const std::byte> page)
{
    return {reinterpret_cast<const std::uint8_t*>(page.data()), page.size()};
}

}  // namespace

std::expected<storage::ReplaceOutcome, storage::FsFileError>
// uses-cert: stamp GOLD 480D-D13A-C944-077F
PageFirstFill::fill(storage::IFileWriter& writer,
                    const storage::IFileReader& reader) const
{
    const auto name = storage::FileName::make(net_shell::kPageFileName);
    if (!name) {
        return std::unexpected(name.error());
    }
    const auto header = net_shell::PageEnvelope::headerOf(builtIn_);
    const auto same = holds(reader, *name, header);
    if (!same) {
        return std::unexpected(same.error());
    }
    if (*same) {
        return storage::ReplaceOutcome::Unchanged;
    }
    return write(writer, *name, header).transform([] {
        return storage::ReplaceOutcome::Written;
    });
}

// uses-cert: stamp GOLD 9E79-9956-049D-D379
std::expected<bool, storage::FsFileError> PageFirstFill::holds(
    const storage::IFileReader& reader, const storage::FileName& name,
    std::span<const std::uint8_t> header) const
{
    const auto size = reader.size(name);
    if (!size || !*size) {
        return size.transform([](const auto&) { return false; });
    }
    const auto expected = header.size() + builtIn_.body().size();
    if (static_cast<std::size_t>((*size)->value()) != expected) {
        return false;
    }
    std::array<std::uint8_t, net_shell::kPageHeaderBytes> stored{};
    return reader.readAt(name, Bytes{0}, stored)
        .transform([&](Bytes) { return std::ranges::equal(stored, header); });
}

// uses-cert: stamp GOLD E19B-4B2F-7697-838A
std::expected<void, storage::FsFileError> PageFirstFill::write(
    storage::IFileWriter& writer, const storage::FileName& name,
    std::span<const std::uint8_t> header) const
{
    const auto page = bytesOf(builtIn_.body());
    const Bytes total{static_cast<Bytes::Rep>(header.size() + page.size())};
    auto done = writer.begin(name, total)
                    .and_then([&] { return writer.append(header); })
                    .and_then([&] { return writer.append(page); })
                    .and_then([&] { return writer.commit(); });
    if (!done) {
        writer.abort();
    }
    return done;
}

}  // namespace composition
