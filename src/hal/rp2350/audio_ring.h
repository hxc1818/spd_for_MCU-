/* rp2350 HAL backend - the I2S ring buffer (internal, host-compilable).
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * The I2S output path is single producer / single consumer:
 *   - the producer is the game's audio pump (hal_audio_pump -> i2s_write_mono),
 *   - the consumer is a continuously running DMA channel that feeds the PIO
 *     TX FIFO and wraps inside this ring (hardware ring mode).
 *
 * Two free-running 32-bit counters describe the ring: writePos (owned by the
 * producer) and readPos (derived from the DMA channel's transfer count, which
 * counts down from the value it was started with). Full and empty are told
 * apart by the distance between them, not by equality - with head == tail a
 * classic head/tail ring cannot distinguish the two. Counter wrap is harmless
 * because all arithmetic is unsigned and the difference stays correct as long
 * as the ring never holds more than 2^32 words (it holds thousands).
 *
 * This header deliberately includes no pico-sdk header: it is compiled by the
 * PC test build too (tests/hal/test_pico_audio_ring.cpp), so the wrap and
 * no-overwrite logic is verified on the host even though the DMA that drives
 * it is only available on the target.
 *
 * A stale readPos is safe by construction: the DMA only moves forward, so a
 * caller that observed an older value sees LESS free space than there really
 * is. That can only cause a dropped frame, never an overwritten one.
 */
#ifndef SPD_HAL_RP2350_AUDIO_RING_H
#define SPD_HAL_RP2350_AUDIO_RING_H

#include <cstdint>

namespace spd {
namespace pico {

/* Power-of-two test: the ring indexes with (pos & (capacity - 1)), which is a
 * modulo only for powers of two. */
inline bool is_power_of_two(std::uint32_t value) {
	return value != 0 && (value & (value - 1)) == 0;
}

/* Words a DMA channel has consumed: it was started with `startCount` and its
 * transfer_count register now reads `remaining` (ARM DMA counts down). The
 * subtraction wraps intentionally - both values are free-running counters. */
inline std::uint32_t consumed_words(std::uint32_t startCount,
                                   std::uint32_t remaining) {
	return startCount - remaining;
}

/* 32-bit-word ring over caller-owned storage. No allocation, no SDK. */
class AudioRing {
public:
	AudioRing(std::int32_t* storage, std::uint32_t capacityWords)
	    : storage_(storage), capacity_(capacityWords) {}

	/* Usable only with storage and a power-of-two capacity. */
	bool valid() const {
		return storage_ != nullptr && is_power_of_two(capacity_);
	}
	std::uint32_t capacity() const { return capacity_; }
	std::uint32_t writePos() const { return writePos_; }

	/* Words the producer may still write, given the consumer's position.
	 * 0 when the ring is full or the consumer is ahead (cannot happen with a
	 * real DMA, but is treated as "no room" rather than underflowing). */
	std::uint32_t freeWords(std::uint32_t readPos) const {
		const std::uint32_t used = writePos_ - readPos;
		if (used >= capacity_) return 0;
		return capacity_ - used;
	}

	/* Words the consumer can still read (clamped to the capacity). */
	std::uint32_t availableWords(std::uint32_t readPos) const {
		const std::uint32_t used = writePos_ - readPos;
		return used > capacity_ ? capacity_ : used;
	}

	/* Copy at most `count` words, never overwriting unread data. Returns the
	 * number written (0 when full). */
	std::uint32_t write(const std::int32_t* src, std::uint32_t count,
	                    std::uint32_t readPos) {
		if (!valid() || src == nullptr) return 0;
		std::uint32_t room = freeWords(readPos);
		if (count > room) count = room;
		for (std::uint32_t i = 0; i < count; ++i) {
			storage_[(writePos_ + i) & (capacity_ - 1)] = src[i];
		}
		writePos_ += count;
		return count;
	}

private:
	std::int32_t* storage_;
	std::uint32_t capacity_;
	std::uint32_t writePos_ = 0;
};

}  // namespace pico
}  // namespace spd

#endif /* SPD_HAL_RP2350_AUDIO_RING_H */
