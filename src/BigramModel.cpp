#include "BigramModel.h"
#include "Utf8.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>

static std::string to_lower_ascii(std::string w) {
    // only folds ASCII case; Cyrillic entries in the .dic files are
    // already lowercase (the handful of exceptions - proper nouns etc -
    // are a rounding error for a frequency model, not worth a real
    // UTF-8-aware case-folding routine here)
    std::transform(w.begin(), w.end(), w.begin(),
                    [](unsigned char c) { return std::tolower(c); });
    return w;
}

bool BigramModel::load(const std::string &dic_path, int alphabet_size) {
    alphabet_size_ = alphabet_size;
    counts_.clear();
    total_ = 0;
    ready_ = false;

    std::ifstream f(dic_path);
    if (!f.is_open()) return false;

    std::string line;
    std::getline(f, line); // first line is hunspell's word-count header, skip it

    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back(); // CRLF safety
        size_t slash = line.find('/');
        std::string w = (slash == std::string::npos) ? line : line.substr(0, slash);
        // trim whitespace
        size_t b = w.find_first_not_of(" \t");
        size_t e = w.find_last_not_of(" \t");
        if (b == std::string::npos) continue;
        w = w.substr(b, e - b + 1);
        if (w.empty()) continue;

        std::string padded = "^" + to_lower_ascii(w) + "$";
        auto chars = Utf8::split(padded);
        for (size_t i = 0; i + 1 < chars.size(); ++i) {
            std::string bg = chars[i] + chars[i + 1];
            counts_[bg]++;
            total_++;
        }
    }

    ready_ = total_ > 0;
    return ready_;
}

double BigramModel::score(const std::vector<std::string> &chars) const {
    if (!ready_ || chars.empty()) return -999.0;

    std::vector<std::string> padded;
    padded.reserve(chars.size() + 2);
    padded.push_back("^");
    for (const auto &c: chars) padded.push_back(c);
    padded.push_back("$");

    double logp = 0.0;
    for (size_t i = 0; i + 1 < padded.size(); ++i) {
        std::string bg = padded[i] + padded[i + 1];
        auto it = counts_.find(bg);
        int64_t cnt = (it == counts_.end()) ? 0 : it->second;
        logp += std::log(static_cast<double>(cnt + 1) / (total_ + alphabet_size_));
    }
    return logp / static_cast<double>(padded.size() - 1);
}
