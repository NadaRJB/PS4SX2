// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace PS4GSFastCache
{
// Borrowed handles only: the owning Vulkan map still creates/destroys them.
// A collision is a miss, never a match. Clear before the owner frees handles.
template <typename Key, typename Handle, std::size_t N>
class DirectMapped
{
    static_assert(N > 0 && (N & (N - 1)) == 0);
    struct Entry { Key key{}; Handle handle{}; };
    std::array<Entry, N> m_entries{};

public:
    Handle Find(const Key& key, std::size_t slot) const noexcept
    {
        const Entry& entry = m_entries[slot & (N - 1)];
        return entry.handle != Handle{} && entry.key == key ? entry.handle : Handle{};
    }

    void Insert(const Key& key, std::size_t slot, Handle handle) noexcept
    {
        m_entries[slot & (N - 1)] = Entry{key, handle};
    }

    void Clear() noexcept
    {
        for (Entry& entry : m_entries)
            entry.handle = Handle{};
    }
};

// PipelineSelector is exactly 32 bytes and compares all of them. Rotate each
// word differently before folding, then use the high six bits for 64 slots.
template <typename Key>
std::size_t PipelineSlot(const Key& key) noexcept
{
    static_assert(sizeof(Key) == 32 && std::is_trivially_copyable_v<Key>);
    std::uint64_t w[4];
    std::memcpy(w, &key, sizeof(w));
    const std::uint64_t folded = w[0] ^ std::rotl(w[1], 17) ^ std::rotl(w[2], 31) ^ std::rotl(w[3], 47);
    return static_cast<std::size_t>((folded * UINT64_C(0x9E3779B97F4A7C15)) >> 58);
}
} // namespace PS4GSFastCache
