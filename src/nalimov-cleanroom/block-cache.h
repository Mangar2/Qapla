/**
 * @license
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * @Overview
 * Shared cache of decoded blocks, used by all probing threads.
 *
 * Derived from Qapla's bitbase ClusterCache (bitbase/cluster-cache.h): metadata
 * apart from a pre-allocated data pool, lock-free reads, striped locks for the
 * writers. Two things differ:
 *
 * - Every slot carries a sequence number (seqlock). A writer makes it odd before
 *   touching the slot and even again afterwards; a reader accepts what it read only
 *   if the number was even and unchanged around the read. Checking the key twice,
 *   as ClusterCache does, misses a slot that was replaced and then refilled with
 *   the same key in between, and on ARM the data load may be ordered after the
 *   second key load unless a fence sits between them.
 * - The cache is set associative (8 ways per bucket, CLOCK replacement), so a
 *   lookup touches one bucket instead of scanning up to 100 entries.
 *
 * All shared data is accessed through atomics (std::atomic_ref for the pool), so
 * the cache is free of data races in the sense of the C++ memory model.
 */

#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>

#include "table-file.h"

namespace QaplaNalimov::Detail {

	class BlockCache {
	public:
		static constexpr uint32_t WAYS = 8;
		static constexpr uint32_t WORDS_PER_BLOCK = BLOCK_SIZE / 8;

		/** Sets the capacity in bytes and empties the cache. Not thread safe. */
		void resize(std::size_t bytes) {
			const std::size_t buckets = bytes / BLOCK_SIZE / WAYS;
			if (buckets == _bucketAmount) {
				clear();
				return;
			}
			_bucketAmount = buckets;
			_buckets.reset();
			_pool.reset();
			if (_bucketAmount == 0) return;
			_buckets = std::make_unique<Bucket[]>(_bucketAmount);
			_pool = std::make_unique_for_overwrite<uint64_t[]>(_bucketAmount * WAYS * WORDS_PER_BLOCK);
		}

		/** Empties the cache without giving the memory back. Not thread safe. */
		void clear() {
			for (std::size_t b = 0; b < _bucketAmount; ++b) {
				for (uint32_t way = 0; way < WAYS; ++way) {
					_buckets[b].key[way].store(0, std::memory_order_relaxed);
					_buckets[b].used[way].store(0, std::memory_order_relaxed);
				}
			}
		}

		bool enabled() const { return _bucketAmount != 0; }

		/** Builds the key of a block; never 0. */
		static uint64_t makeKey(uint32_t fileId, uint32_t block) {
			return ((uint64_t(fileId) << 32) | block) + 1;
		}

		/**
		 * Reads the aligned 8 byte word that holds byte `offset` of a cached block.
		 * Lock free.
		 * @returns false on a miss
		 */
		bool lookup(uint64_t key, uint32_t offset, uint64_t& word) const {
			Bucket& bucket = _buckets[bucketOf(key)];
			for (uint32_t way = 0; way < WAYS; ++way) {
				const uint64_t s1 = bucket.seq[way].load(std::memory_order_acquire);
				if (s1 & 1) continue;
				if (bucket.key[way].load(std::memory_order_relaxed) != key) continue;
				uint64_t* w = &_pool[slotOf(bucket, way) * WORDS_PER_BLOCK + (offset >> 3)];
				word = std::atomic_ref<uint64_t>(*w).load(std::memory_order_relaxed);
				std::atomic_thread_fence(std::memory_order_acquire);
				if (bucket.seq[way].load(std::memory_order_relaxed) != s1) return false;
				if (!bucket.used[way].load(std::memory_order_relaxed)) {
					bucket.used[way].store(1, std::memory_order_relaxed);
				}
				return true;
			}
			return false;
		}

		/** Stores a decoded block (BLOCK_SIZE bytes, the tail may be garbage). */
		void insert(uint64_t key, const uint8_t* data) {
			const std::size_t index = bucketOf(key);
			Bucket& bucket = _buckets[index];
			std::lock_guard<std::mutex> lock(_stripes[index % STRIPE_AMOUNT].mutex);

			for (uint32_t way = 0; way < WAYS; ++way) {
				if (bucket.key[way].load(std::memory_order_relaxed) == key) return;
			}
			// CLOCK: the first way not used since the hand last passed it
			uint32_t victim = bucket.hand;
			for (uint32_t i = 0; i < 2 * WAYS; ++i) {
				victim = (bucket.hand + i) % WAYS;
				if (!bucket.used[victim].load(std::memory_order_relaxed)) break;
				bucket.used[victim].store(0, std::memory_order_relaxed);
			}
			bucket.hand = uint8_t((victim + 1) % WAYS);

			const uint64_t s = bucket.seq[victim].load(std::memory_order_relaxed);
			bucket.seq[victim].store(s + 1, std::memory_order_relaxed);
			std::atomic_thread_fence(std::memory_order_release);
			bucket.key[victim].store(key, std::memory_order_relaxed);
			uint64_t* dst = &_pool[slotOf(bucket, victim) * WORDS_PER_BLOCK];
			for (uint32_t i = 0; i < WORDS_PER_BLOCK; ++i) {
				uint64_t v;
				std::memcpy(&v, data + 8 * i, 8);
				std::atomic_ref<uint64_t>(dst[i]).store(v, std::memory_order_relaxed);
			}
			bucket.used[victim].store(1, std::memory_order_relaxed);
			bucket.seq[victim].store(s + 2, std::memory_order_release);
		}

	private:
		static constexpr std::size_t STRIPE_AMOUNT = 256;

		struct alignas(64) Bucket {
			std::array<std::atomic<uint64_t>, WAYS> seq{};
			std::array<std::atomic<uint64_t>, WAYS> key{};
			std::array<std::atomic<uint8_t>, WAYS> used{};
			uint8_t hand = 0;            // guarded by the stripe lock
		};

		struct alignas(64) Stripe {
			std::mutex mutex;
		};

		std::unique_ptr<Bucket[]> _buckets;
		std::unique_ptr<uint64_t[]> _pool;
		std::size_t _bucketAmount = 0;
		std::array<Stripe, STRIPE_AMOUNT> _stripes;

		std::size_t bucketOf(uint64_t key) const {
			uint64_t h = key;   // splitmix64 finaliser
			h ^= h >> 30; h *= 0xbf58476d1ce4e5b9ULL;
			h ^= h >> 27; h *= 0x94d049bb133111ebULL;
			h ^= h >> 31;
			return std::size_t(h % _bucketAmount);
		}

		std::size_t slotOf(const Bucket& bucket, uint32_t way) const {
			return std::size_t(&bucket - _buckets.get()) * WAYS + way;
		}
	};

}
