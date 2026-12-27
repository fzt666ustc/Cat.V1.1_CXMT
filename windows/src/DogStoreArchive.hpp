#pragma once
// Offline PotePup ZIP reader. All entries remain in memory. No path in an
// archive is given to the OS. Supported methods are Store and raw DEFLATE.
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace dogstore {
namespace archive {
constexpr size_t MiB = 1024 * 1024;
struct Bits {
    const unsigned char *data;
    size_t size, pos = 0;
    bool valid = true;
    unsigned read(unsigned count) {
        if (!valid || pos + count > size * 8) { valid = false; return 0; }
        unsigned value = 0;
        for (unsigned j = 0; j < count; ++j, ++pos)
            value |= ((unsigned(data[pos / 8]) >> (pos % 8)) & 1u) << j;
        return value;
    }
};
struct Tree {
    int counts[16]{}, symbols[288]{};
    bool build(const int *length, int n) {
        if (n > 288) return false;
        int freeCodes = 1, offset[16]{};
        for (int k = 0; k < n; ++k) if (length[k]) ++counts[length[k]];
        for (int k = 1; k <= 15; ++k) {
            freeCodes = 2 * freeCodes - counts[k];
            if (freeCodes < 0) return false;
            offset[k] = offset[k-1] + counts[k-1];
        }
        for (int k = 0; k < n; ++k) if (length[k]) symbols[offset[length[k]]++] = k;
        return true;
    }
    int decode(Bits& b) const {
        int code = 0, first = 0, base = 0;
        for (int k = 1; k <= 15 && b.valid; ++k) {
            code = (code << 1) | int(b.read(1));
            if (code < first + counts[k]) return symbols[base + code - first];
            base += counts[k];
            first = (first + counts[k]) << 1;
        }
        return -1;
    }
};
inline bool inflate(Bits b, size_t limit, std::string& dst) {
    dst.clear(); dst.reserve(limit);
    unsigned last = 0;
    do {
        last = b.read(1);
        const unsigned kind = b.read(2);
        if (!b.valid || kind == 3) return false;
        if (kind == 0) {
            b.pos = (b.pos + 7) & ~size_t(7);
            const unsigned len = b.read(16);
            if ((len ^ b.read(16)) != 65535 || !b.valid || b.pos / 8 + len > b.size || dst.size() + len > limit) return false;
            dst.append(reinterpret_cast<const char*>(b.data + b.pos / 8), len);
            b.pos += len * 8;
            continue;
        }
        int lengths[320]{}, nl = 288, nd = 32;
        if (kind == 1) {
            for (int j = 0; j < 320; ++j)
                lengths[j] = j < 144 ? 8 : j < 256 ? 9 : j < 280 ? 7 : j < 288 ? 8 : 5;
        } else {
            nl = 257 + int(b.read(5)); nd = 1 + int(b.read(5));
            int nc = 4 + int(b.read(4));
            if (!b.valid || nl > 286) return false;
            const int order[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
            int codes[19]{};
            for (int j = 0; j < nc; ++j) codes[order[j]] = int(b.read(3));
            Tree table;
            if (!table.build(codes,19)) return false;
            for (int j = 0; j < nl + nd;) {
                int token = table.decode(b);
                if (!b.valid || token < 0 || (token == 16 && j == 0)) return false;
                int count = token == 16 ? 3 + int(b.read(2)) : token == 17 ? 3 + int(b.read(3)) : token == 18 ? 11 + int(b.read(7)) : 1;
                if (count > nl + nd - j) return false;
                int value = token == 16 ? lengths[j-1] : token > 15 ? 0 : token;
                while (count--) lengths[j++] = value;
            }
        }
        Tree literals, distances;
        if (!lengths[256] || !literals.build(lengths,nl) || !distances.build(lengths+nl,nd)) return false;
        for (;;) {
            const int token = literals.decode(b);
            if (!b.valid || token < 0 || token > 285) return false;
            if (token == 256) break;
            if (token < 256) {
                if (dst.size() >= limit) return false;
                dst.push_back(static_cast<char>(token));
                continue;
            }
            const unsigned bases[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
            unsigned len = bases[token-257];
            if (token > 264 && token < 285) len += b.read(1 + (token - 265)/4);
            const int dist = distances.decode(b);
            if (dist < 0 || dist >= 30) return false;
            const unsigned extra = dist < 4 ? 0u : unsigned(dist / 2 - 1);
            const unsigned back = dist < 4 ? unsigned(dist+1) : 1u + ((2u + (dist & 1u)) << extra) + b.read(extra);
            if (!b.valid || back > dst.size() || dst.size() + len > limit) return false;
            while (len--) dst.push_back(dst[dst.size() - back]);
        }
    } while (!last);
    return dst.size() == limit && (b.pos + 7) / 8 == b.size;
}
inline uint32_t crc32(const std::string& bytes) {
    uint32_t crc = ~0u;
    for (unsigned char c : bytes) {
        crc ^= c;
        for (int b = 0; b < 8; ++b) crc = (crc >> 1) ^ ((0u - (crc & 1u)) & 0xedb88320u);
    }
    return ~crc;
}
inline std::string base64(const std::string& bytes) {
    const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string text;
    text.reserve((bytes.size()+2)/3*4);
    uint32_t v = 0; int bits = 0;
    for (unsigned char c : bytes) {
        v = (v<<8) | c; bits += 8;
        while (bits >= 6) { bits -= 6; text += alphabet[(v>>bits)&63]; }
    }
    if (bits) text += alphabet[(v<<(6-bits))&63];
    while (text.size()%4) text += '=';
    return text;
}
using Files = std::map<std::string,std::string>;
inline bool read(const std::string& raw, Files& files) {
    if (raw.size() < 22 || raw.size() > 8*MiB) return false;
    auto p = reinterpret_cast<const unsigned char*>(raw.data());
    auto word = [&](size_t i) { return unsigned(p[i]) + (unsigned(p[i+1])<<8); };
    auto dword = [&](size_t i) { return word(i) + (word(i+2)<<16); };
    size_t end = raw.size()-22;
    while (end > 0 && raw.size()-end <= 65557 && dword(end)!=0x06054b50) --end;
    if (!end || dword(end)!=0x06054b50 || dword(end+4) || word(end+20) + end + 22 != raw.size()) return false;
    size_t count = word(end+10), idx = dword(end+16), directory = idx, total = 0;
    if (!count || count > 64 || count != word(end+8) || directory+dword(end+12) != end) return false;
    std::set<std::string> seen;
    std::vector<std::pair<size_t,size_t>> sections;
    for (size_t i=0; i<count; ++i) {
        if (idx+46>end || dword(idx)!=0x02014b50 || word(idx+34)) return false;
        const size_t n = word(idx+28), at = dword(idx+42), packed = dword(idx+20), len = dword(idx+24);
        const unsigned method = word(idx+10), flags = word(idx+8), checksum = dword(idx+16);
        const unsigned type = (dword(idx+38)>>16) & 0170000;
        if (type && type != 0100000 && type != 0040000) return false;
        if (!n || n>240 || idx+46+n>end || at+30>directory || (flags & ~0x080eu) ||
            (method != 0 && method != 8) || dword(at)!=0x04034b50 || word(at+6)!=flags ||
            word(at+8)!=method || word(at+26)!=n) return false;
        const size_t start = at+30+n+word(at+28);
        if (start+packed>directory || raw.compare(at+30,n,raw,idx+46,n)) return false;
        if (!(flags&8) && (dword(at+14)!=checksum || dword(at+18)!=packed || dword(at+22)!=len)) return false;
        std::string name = raw.substr(idx+46,n), folded = name;
        idx += 46+n+word(idx+30)+word(idx+32);
        for (char& ch : folded) {
            if (static_cast<unsigned char>(ch)<32 || ch=='\\' || ch==':' || ch=='%') return false;
            if (ch>='A' && ch<='Z') ch+=32;
        }
        const bool dir = name.back()=='/';
        if (dir) folded.pop_back();
        if (folded.empty() || folded.front()=='/' || folded.front()=='~' || folded.find("//")!=std::string::npos ||
            ("/"+folded+"/").find("/../")!=std::string::npos || ("/"+folded+"/").find("/./")!=std::string::npos ||
            !seen.insert(folded).second) return false;
        for (const auto& r:sections) if (at<r.second && start+packed>r.first) return false;
        sections.emplace_back(at,start+packed);
        if (dir) { if (len) return false; continue; }
        auto suffix=[&](const std::string& s){return folded.size()>s.size() && folded.compare(folded.size()-s.size(),s.size(),s)==0;};
        if (name!="manifest.json" && !suffix(".png") && !suffix(".webp")) return false;
        total += len;
        if (!len || len>(name=="manifest.json"?MiB/2:2*MiB) || total>8*MiB) return false;
        auto& bytes=files[name];
        if (method==0) {
            if (len!=packed) return false;
            bytes.assign(raw,start,len);
        } else if (!inflate({p+start,packed},len,bytes)) return false;
        if (crc32(bytes)!=checksum) return false;
    }
    return idx==end && files.count("manifest.json");
}
} // namespace archive
} // namespace dogstore
