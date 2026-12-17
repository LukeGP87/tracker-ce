#ifndef WTN_FX_MUTE_H
#define WTN_FX_MUTE_H

#include <atomic>
#include <cstdint>

// Runtime-only pattern FX mute state. Track indices and slots are zero-based.
// Sequencer slot 1 = displayed FX1; slot 0 = displayed FX2.
class FxMute
{
public:
    static constexpr int kMaxTracks = 16;
    static constexpr int kSlotCount = 2;

    uint32_t getMask() const noexcept;
    uint32_t getDisplayMask() const noexcept;
    bool isMuted(int track, int slot) const noexcept;

    // Return false for invalid or inactive track ranges. Mixed ranges become
    // fully muted; fully muted ranges become unmuted (original WTN behavior).
    bool toggle(int firstTrack, int lastTrack, int slot, int activeTracks) noexcept;
    bool set(int firstTrack, int lastTrack, int slot, bool muted,
             int activeTracks) noexcept;
    void clear() noexcept;

    // Preserve the original WTN selection snapshot wire format.
    static uint32_t encodeSelection(int firstTrack, int lastTrack,
                                    int activeTracks) noexcept;

    // MIDI values 0-63 mute (FX off); 64-127 unmute (FX on).
    // Call only after checking MIDI input port and dedicated channel.
    // Reserved CCs are consumed even when the addressed track is inactive or
    // the selected-range snapshot is invalid, matching WTN's CC ownership.
    bool handleControlChange(uint8_t number, uint8_t value,
                             uint32_t selection, int activeTracks) noexcept;

private:
    static uint32_t rangeMask(int firstTrack, int lastTrack, int slot,
                              int activeTracks) noexcept;
    std::atomic<uint32_t> mask{0};
};

static_assert(std::atomic<uint32_t>::is_always_lock_free,
              "FX mute needs lock-free 32-bit atomics");

#endif
