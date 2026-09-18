#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

// Letter-bigram frequency model built from a Hunspell .dic word list.
// Same idea validated in the Pascal fork: not a real text corpus, just
// "does this letter pair show up in a lot of dictionary words for this
// language" - cheap to build from a file we need anyway, good enough to
// separate "typical for this language" from "not", nothing more precise
// than that is being claimed.
class BigramModel {
public:
    // Parses dic_path (a Hunspell .dic file: first line is a word count,
    // each following line is "word" or "word/AFFIXFLAGS"), builds
    // ^word$-bounded bigram counts over the word list. alphabet_size is
    // the Laplace-smoothing denominator term - pass roughly
    // (letters_in_alphabet+1)^2, larger for Russian than English.
    bool load(const std::string &dic_path, int alphabet_size);

    // Normalized (per-bigram) log-probability of a word, given as a
    // sequence of logical (possibly multi-byte UTF-8) characters - see
    // Utf8::split() in AutoCorrector for how those get produced. Returns
    // a large negative sentinel if the model isn't ready or chars is empty.
    double score(const std::vector<std::string> &chars) const;

    bool ready() const { return ready_; }

    size_t bigram_count() const { return counts_.size(); }

    int64_t total() const { return total_; }

private:
    std::unordered_map<std::string, int64_t> counts_;
    int64_t total_ = 0;
    int alphabet_size_ = 1000;
    bool ready_ = false;
};
