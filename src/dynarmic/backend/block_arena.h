/* This file is part of the dynarmic project.
 * Copyright (c) 2026 PalindromicBreadLoaf
 * SPDX-License-Identifier: 0BSD
 */

#pragma once

#include <array>
#include <bit>
#include <cstddef>
#include <functional>
#include <mutex>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

#include <tsl/robin_map.h>
#include <tsl/robin_set.h>

namespace Dynarmic::Backend {

// Size-class allocator for per-block metadata.
class BlockArena {
public:
    static BlockArena& Instance() {
        static BlockArena* const instance = new BlockArena;
        return *instance;
    }

    void* Allocate(std::size_t bytes) {
        if (bytes > max_pooled) {
            return ::operator new(bytes);
        }
        const auto [index, size] = Classify(bytes);

        std::scoped_lock lock{mutex};
        void* result;
        if (FreeNode* const node = free_lists[index]) {
            free_lists[index] = node->next;
            result = node;
        } else {
            if (static_cast<std::size_t>(end - cursor) < size) {
                AddSlab();
            }
            result = cursor;
            cursor += size;
        }
        ++live;
        return result;
    }

    void Deallocate(void* ptr, std::size_t bytes) noexcept {
        if (bytes > max_pooled) {
            ::operator delete(ptr);
            return;
        }
        const std::size_t index = Classify(bytes).first;

        std::scoped_lock lock{mutex};
        free_lists[index] = new (ptr) FreeNode{free_lists[index]};
        if (--live == 0) {
            ReleaseSlabs();
        }
    }

private:
    struct FreeNode {
        FreeNode* next;
    };
    struct alignas(16) Slab {
        Slab* next;
    };

    static constexpr std::size_t max_pooled = 16 * 1024;
    static constexpr std::size_t slab_size = 256 * 1024;
    static constexpr std::size_t class_count = 8 + 4 * 7;

    static std::pair<std::size_t, std::size_t> Classify(std::size_t bytes) {
        const std::size_t last = bytes == 0 ? 0 : bytes - 1;
        if (last < 128) {
            return {last / 16, (last / 16 + 1) * 16};
        }
        const auto width = static_cast<std::size_t>(std::bit_width(last));
        const std::size_t shift = width - 3;
        return {8 + (width - 8) * 4 + ((last >> shift) & 3), ((last >> shift) + 1) << shift};
    }

    void AddSlab() {
        auto* const memory = static_cast<std::byte*>(::operator new(slab_size));
        slabs = new (memory) Slab{slabs};
        cursor = memory + sizeof(Slab);
        end = memory + slab_size;
    }

    void ReleaseSlabs() noexcept {
        while (slabs) {
            Slab* const next = slabs->next;
            ::operator delete(static_cast<void*>(slabs));
            slabs = next;
        }
        free_lists = {};
        cursor = end = nullptr;
    }

    std::mutex mutex;
    std::array<FreeNode*, class_count> free_lists{};
    Slab* slabs = nullptr;
    std::byte* cursor = nullptr;
    std::byte* end = nullptr;
    std::size_t live = 0;
};

template<typename T>
struct BlockAllocator {
    static_assert(alignof(T) <= 16);

    using value_type = T;
    using is_always_equal = std::true_type;

    BlockAllocator() = default;
    template<typename U>
    BlockAllocator(const BlockAllocator<U>&) noexcept {}

    T* allocate(std::size_t n) {
        return static_cast<T*>(BlockArena::Instance().Allocate(n * sizeof(T)));
    }
    void deallocate(T* ptr, std::size_t n) noexcept {
        BlockArena::Instance().Deallocate(ptr, n * sizeof(T));
    }

    template<typename U>
    bool operator==(const BlockAllocator<U>&) const noexcept {
        return true;
    }
};

template<typename T>
using BlockVector = std::vector<T, BlockAllocator<T>>;

template<typename Key, typename T>
using BlockMap = tsl::robin_map<Key, T, std::hash<Key>, std::equal_to<Key>, BlockAllocator<std::pair<Key, T>>>;

template<typename Key>
using BlockSet = tsl::robin_set<Key, std::hash<Key>, std::equal_to<Key>, BlockAllocator<Key>>;

}  // namespace Dynarmic::Backend
