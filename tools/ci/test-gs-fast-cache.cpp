// SPDX-License-Identifier: GPL-3.0-or-later
#include "GSFastCachePS4.h"
#include <cassert>
#include <iostream>
#include <random>
#include <unordered_map>

struct Key
{
    std::uint64_t w[4]{};
    bool operator==(const Key&) const = default;
};
struct Hash
{
    std::size_t operator()(const Key& k) const { return PS4GSFastCache::PipelineSlot(k); }
};

int main()
{
    using PS4GSFastCache::PipelineSlot;
    PS4GSFastCache::DirectMapped<Key, std::uint64_t, 64> cache;
    const Key a{{1, 2, 3, 4}}, b{{1, 2, 3, 5}};
    assert(cache.Find(a, 0) == 0);
    cache.Insert(a, 0, 100);
    assert(cache.Find(a, 0) == 100);
    assert(cache.Find(b, 0) == 0);
    cache.Insert(b, 0, 101);
    assert(cache.Find(a, 0) == 0 && cache.Find(b, 0) == 101);
    cache.Clear();
    assert(cache.Find(b, 0) == 0);
    cache.Insert(b, 0, 0);
    assert(cache.Find(b, 0) == 0);
    std::mt19937_64 random(0x505334);
    std::array<Key, 512> keys{};
    for (Key& key : keys)
        for (auto& word : key.w)
            word = random();
    std::unordered_map<Key, std::uint64_t, Hash> owner;
    std::uint64_t hits = 0;
    for (unsigned i = 0; i < 100000; ++i)
    {
        if (i % 1024 == 0)
        {
            cache.Clear();
            owner.clear();
        }
        const Key& key = keys[random() % (i % 2 ? 8 : keys.size())];
        const auto slot = PipelineSlot(key);
        assert(slot < 64);
        const auto handle = cache.Find(key, slot);
        auto it = owner.find(key);
        if (handle != 0)
        {
            assert(it != owner.end() && it->second == handle);
            ++hits;
        }
        else
        {
            if (it == owner.end())
                it = owner.emplace(key, i + 1).first;
            cache.Insert(key, slot, it->second);
        }
    }
    std::cout << "GS cache: 100000 randomized lookups, " << hits << " correct hits; collision and reset checks passed\n";
}
