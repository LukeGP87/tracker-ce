#include "FxMute.h"

uint32_t FxMute::getMask() const noexcept
{
    return mask.load(std::memory_order_relaxed);
}

uint32_t FxMute::getDisplayMask() const noexcept
{
    const uint32_t value = getMask();
    return (value << 16) | (value >> 16);
}

bool FxMute::isMuted(int track, int slot) const noexcept
{
    if (track < 0 || track >= kMaxTracks || slot < 0 || slot >= kSlotCount)
        return false;
    return (getMask() & (uint32_t{1} << (slot * kMaxTracks + track))) != 0;
}

uint32_t FxMute::rangeMask(int firstTrack, int lastTrack, int slot,
                          int activeTracks) noexcept
{
    if (firstTrack > lastTrack)
    {
        const int temp = firstTrack;
        firstTrack = lastTrack;
        lastTrack = temp;
    }
    if (activeTracks < 1 || activeTracks > kMaxTracks ||
        firstTrack < 0 || lastTrack >= activeTracks ||
        slot < 0 || slot >= kSlotCount)
        return 0;

    uint32_t result = 0;
    for (int track = firstTrack; track <= lastTrack; ++track)
        result |= uint32_t{1} << (slot * kMaxTracks + track);
    return result;
}

bool FxMute::toggle(int firstTrack, int lastTrack, int slot,
                    int activeTracks) noexcept
{
    const uint32_t bits = rangeMask(firstTrack, lastTrack, slot, activeTracks);
    if (bits == 0)
        return false;

    uint32_t current = getMask();
    uint32_t next;
    do
    {
        next = (current & bits) == bits ? current & ~bits : current | bits;
    }
    while (!mask.compare_exchange_weak(current, next, std::memory_order_relaxed));
    return true;
}

bool FxMute::set(int firstTrack, int lastTrack, int slot, bool muted,
                 int activeTracks) noexcept
{
    const uint32_t bits = rangeMask(firstTrack, lastTrack, slot, activeTracks);
    if (bits == 0)
        return false;
    if (muted)
        mask.fetch_or(bits, std::memory_order_relaxed);
    else
        mask.fetch_and(~bits, std::memory_order_relaxed);
    return true;
}

void FxMute::clear() noexcept
{
    mask.store(0, std::memory_order_relaxed);
}

uint32_t FxMute::encodeSelection(int firstTrack, int lastTrack,
                                 int activeTracks) noexcept
{
    if (rangeMask(firstTrack, lastTrack, 0, activeTracks) == 0)
        return 0;
    return 0x100u | uint32_t(firstTrack) | (uint32_t(lastTrack) << 4);
}

bool FxMute::handleControlChange(uint8_t number, uint8_t value,
                                 uint32_t selection, int activeTracks) noexcept
{
    if (number < 20 || number > 53)
        return false;

    // Low MIDI values disable FX; high values enable FX.
    const bool muted = value < 64;
    if (number <= 35)
    {
        const int track = number - 20;
        set(track, track, 1, muted, activeTracks);
    }
    else if (number <= 51)
    {
        const int track = number - 36;
        set(track, track, 0, muted, activeTracks);
    }
    else if (selection & 0x100u)
    {
        const int first = selection & 0x0fu;
        const int last = (selection >> 4) & 0x0fu;
        set(first, last, number == 52 ? 1 : 0, muted, activeTracks);
    }
    return true;
}
