#pragma once
#include "SecretSamples.hpp"
#include <algorithm>
#include <cstring>
#include <mutex>
#ifdef _WIN32
#include <windows.h>
#endif

namespace secretart {
using Word = std::uint16_t;
struct Track { unsigned offset; Word frames, bytes, layer; };
#include "SecretArtData.inc"
static_assert(sizeof(Tracks) / sizeof(Tracks[0]) == 70*2, "One pair per SecretMove");

inline unsigned read16(const unsigned char* p) {
    return unsigned(p[0]) | (unsigned(p[1]) << 8);
}

// Cache only the current section of one layer. A section is a run of frames
// with the same word count. Unchanged coordinates stay in the base frame.
// Every changing column has its own origin, but can share a displacement
// curve with other columns. Both integrations are modulo 2^16, lossless.
struct LayerCache {
    struct Column { unsigned index, first; };
    unsigned char block[MaxBlock];
    Word samples[MaxSamples];
    Column columns[MaxCols];
    const unsigned char* base = nullptr;
    unsigned loaded = 0, length = 0, begin = 0, end = 0, words = 0, count = 0;

    bool load(Track track) {
        loaded = length = begin = end = 0;
        if (track.offset > sizeof(ArtBytes) || track.bytes > sizeof(ArtBytes)-track.offset) return false;
        auto src = ArtBytes+track.offset;
        auto stop = src+track.bytes;
        while (src < stop) {
            unsigned code = *src++;
            if (code < 64) {
                unsigned n = code+1;
                if (n > unsigned(stop-src) || n > MaxBlock-length) return false;
                std::memcpy(block+length, src, n);
                src += n;
                length += n;
            } else {
                bool nearCopy = code < 128;
                if (stop-src < (nearCopy ? 1 : 2)) return false;
                unsigned distance = nearCopy ? src[0]+1u : read16(src);
                src += nearCopy ? 1 : 2;
                unsigned n = code - (nearCopy ? 60 : 124);
                if (!distance || distance > length || n > MaxBlock-length) return false;
                // Copies may overlap, so a repeated pattern expands in order.
                while (n--) {
                    block[length] = block[length-distance];
                    ++length;
                }
            }
        }
        loaded = track.offset+1;
        return true;
    }

    bool select(unsigned target) {
        begin = end = 0;
        const unsigned char* p = block;
        const unsigned char* stop = block+length;
        while (stop-p >= 12) {
            unsigned frames = read16(p);
            words = read16(p+2);
            count = read16(p+4);
            unsigned indices = read16(p+6);
            unsigned bytes = read16(p+8) | (read16(p+10) << 16);
            p += 12;
            if (!frames || words > MaxWords || count > MaxCols ||
                2*words+indices > unsigned(stop-p) || bytes > unsigned(stop-p)-2*words-indices)
                return false;
            base = p;
            p += 2*words;
            secret_samples::Numbers index{p,p+indices};
            p += indices;
            secret_samples::Numbers curve{p,p+bytes};
            p += bytes;
            if (target >= begin+frames) {
                begin += frames;
                continue;
            }
            unsigned pos = 0, used = 0;
            for (unsigned i=0; i<count; ++i) {
                pos += index.next();
                unsigned ref = index.next();
                if (pos >= words || ref > i || frames < 2) return false;
                columns[i] = {pos++, ref ? columns[i-ref].first : used};
                if (ref) continue;
                if (frames-1 > MaxSamples-used) return false;
                Word step = 0, displacement = 0;
                for (unsigned j=1; j<frames; ++j) {
                    step = Word(step+curve.difference());
                    displacement = Word(displacement+step);
                    samples[used++] = displacement;
                }
            }
            if (!index.done() || !curve.done()) return false;
            end = begin+frames;
            return true;
        }
        return false;
    }

    unsigned frame(Word* out, Track track, unsigned target) {
        if (loaded != track.offset+1 && !load(track)) return 0;
        if ((target < begin || target >= end) && !select(target)) return 0;
        std::memcpy(out, base, words*sizeof(Word));
        if (target != begin) {
            unsigned t = target-begin-1;
            for (unsigned i=0; i<count; ++i) {
                auto c = columns[i];
                out[c.index] = Word(out[c.index]+samples[c.first+t]);
            }
        }
        return words;
    }
};

// The same two buffers are shared by all previews. Hold the lock only while
// copying a frame into the caller's private buffer, never while painting.
#ifdef _WIN32
struct LayerLock {
    SRWLOCK lock_ = SRWLOCK_INIT;
    void lock() noexcept { AcquireSRWLockExclusive(&lock_); }
    void unlock() noexcept { ReleaseSRWLockExclusive(&lock_); }
};
#else
using LayerLock = std::mutex; // Portable decoder tests.
#endif

inline unsigned unpack(Word* out, Track track, float elapsed) {
    if (!track.frames || track.layer > 1) return 0;
    unsigned target = static_cast<unsigned>(std::clamp(elapsed*60.f+.5f,0.f,float(track.frames-1)));
    // Front and back layers alternate. A different preview, interrupted clip
    // or backward seek can always reconstruct its own frame independently.
    struct Layer { LayerLock mutex; LayerCache cache; };
    static Layer layers[2]{};
    auto& slot = layers[track.layer];
    std::lock_guard<LayerLock> guard(slot.mutex);
    return slot.cache.frame(out, track, target);
}
} // namespace secretart
