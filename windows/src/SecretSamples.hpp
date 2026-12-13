#pragma once
#include <cstdint>

// Only reads the compiled motion tables, never a skin or user-provided bytes.
// Each coordinate is an exact 16-bit integer in the original recording.
namespace secret_samples {
struct Numbers {
    const unsigned char* pos;
    const unsigned char* end;
    bool ok = true;

    unsigned next() {
        unsigned value = 0;
        for (unsigned shift = 0; shift <= 14 && pos < end; shift += 7) {
            unsigned b = *pos++;
            value |= (b & 127) << shift;
            if (b < 128 && value <= 65535) return value;
        }
        ok = false;
        return 0;
    }
    int difference() {
        unsigned code = next();
        int magnitude = int(code >> 1);
        return code & 1 ? -1 - magnitude : magnitude;
    }
    bool done() const { return ok && pos == end; }
};
} // namespace secret_samples
