#pragma once

#include <memory>
#include <string>
#include <vector>

#include <hunspell/hunspell.hxx>

#include "BigramModel.h"
#include "Converter.h"

// Owns everything needed to decide "was this word typed in the wrong
// layout": the physical-key decode tables for both layouts, the Hunspell
// dictionaries, and the bigram-typicality fallback for words in neither
// dictionary. Deliberately knows nothing about active windows or the
// keyboard-reading loop - just "given these raw keys and which layout is
// supposedly active, should this be corrected".
class AutoCorrector {
public:
    // Builds the EN/RU physical-key-position decode tables. Cheap, no I/O -
    // call once at startup regardless of whether dictionaries load OK.
    void init_char_tables();

    // Loads Hunspell dictionaries and, from the same files, the bigram
    // fallback model. Returns true only if both languages' dictionaries
    // loaded; the bigram fallback is optional (logged, not fatal) since
    // dictionary-only detection is still useful without it.
    bool load(const std::string &dict_en_aff, const std::string &dict_en_dic,
              const std::string &dict_ru_aff, const std::string &dict_ru_dic,
              int min_word_length, double bigram_threshold);

    bool dictionaries_ready() const { return en_dict_ && ru_dict_; }

    bool bigrams_ready() const { return en_bigrams_.ready() && ru_bigrams_.ready(); }

    size_t en_bigram_count() const { return en_bigrams_.bigram_count(); }

    size_t ru_bigram_count() const { return ru_bigrams_.bigram_count(); }

    // The decision. word_keys is one already-boundary-resolved word (see
    // Converter::get_last_word) - backspaces are already applied by the
    // time Converter hands it over, so this never has to think about them.
    bool should_correct(const std::vector<KeyEvent> &word_keys, bool current_is_ru) const;

private:
    static const int TABLE_SIZE = 256;
    std::string en_char_[TABLE_SIZE], en_char_shift_[TABLE_SIZE];
    std::string ru_char_[TABLE_SIZE], ru_char_shift_[TABLE_SIZE];

    std::unique_ptr<Hunspell> en_dict_;
    std::unique_ptr<Hunspell> ru_dict_;
    BigramModel en_bigrams_;
    BigramModel ru_bigrams_;

    int min_word_length_ = 4;
    double bigram_threshold_ = 1.2;

    // Decodes word_keys as both readings at once - one pass, shift state
    // tracked as we go. Returns joined UTF-8 strings (for Hunspell) and the
    // parallel per-character arrays (for the bigram model, which needs
    // logical characters, not bytes).
    void decode(const std::vector<KeyEvent> &word_keys,
                std::string &en_word, std::string &ru_word,
                std::vector<std::string> &en_chars, std::vector<std::string> &ru_chars) const;
};
