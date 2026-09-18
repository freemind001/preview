#pragma once

#include <string>
#include <vector>

// Minimal UTF-8 character-boundary splitting - only needs to be correct
// for the alphabet this project ever produces: single-byte ASCII and
// two-byte Cyrillic (U+0400 block), so a length-from-lead-byte branch is
// enough, no real validation needed. Same approach as the Pascal fork's
// MiniUTF8CharLen/MiniUTF8CharAt, ported rather than pulled from a
// library, to keep this dependency-free.
namespace Utf8 {
    inline int char_len(const std::string &s, size_t pos) {
        unsigned char b = static_cast<unsigned char>(s[pos]);
        if (b < 0x80) return 1;
        if ((b & 0xE0) == 0xC0) return 2;
        if ((b & 0xF0) == 0xE0) return 3;
        if ((b & 0xF8) == 0xF0) return 4;
        return 1; // malformed lead byte - advance by 1 rather than loop forever
    }

    inline std::vector<std::string> split(const std::string &s) {
        std::vector<std::string> out;
        size_t i = 0;
        while (i < s.size()) {
            int len = char_len(s, i);
            if (i + len > s.size()) len = 1; // truncated tail, don't overrun
            out.push_back(s.substr(i, len));
            i += len;
        }
        return out;
    }
}
