#include "AutoCorrector.h"
#include "Utf8.h"

#include <iostream>
#include <linux/input-event-codes.h>

namespace {
    void set_key(std::string en[], std::string en_s[], std::string ru[], std::string ru_s[],
                 int code, const char *e, const char *es, const char *r, const char *rs) {
        en[code] = e;
        en_s[code] = es;
        ru[code] = r;
        ru_s[code] = rs;
    }
}

// Physical-key mapping between standard US QWERTY and standard RU
// (Windows) ЙЦУКЕН layout - same table as the Pascal fork, same
// intentional simplifications: digit row and backslash left identical
// between readings (word validity essentially never hinges on them), the
// punctuation keys that double as Cyrillic letters ([, ], ;, ', `) are
// fully mapped since those really do change which word you're looking at.
void AutoCorrector::init_char_tables() {
    for (int i = 0; i < TABLE_SIZE; ++i) {
        en_char_[i] = en_char_shift_[i] = ru_char_[i] = ru_char_shift_[i] = "";
    }

    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_1, "1", "!", "1", "!");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_2, "2", "@", "2", "@");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_3, "3", "#", "3", "#");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_4, "4", "$", "4", "$");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_5, "5", "%", "5", "%");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_6, "6", "^", "6", "^");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_7, "7", "&", "7", "&");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_8, "8", "*", "8", "*");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_9, "9", "(", "9", "(");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_0, "0", ")", "0", ")");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_MINUS, "-", "_", "-", "_");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_EQUAL, "=", "+", "=", "+");

    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_Q, "q", "Q", "\u0439", "\u0419");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_W, "w", "W", "\u0446", "\u0426");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_E, "e", "E", "\u0443", "\u0423");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_R, "r", "R", "\u043a", "\u041a");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_T, "t", "T", "\u0435", "\u0415");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_Y, "y", "Y", "\u043d", "\u041d");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_U, "u", "U", "\u0433", "\u0413");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_I, "i", "I", "\u0448", "\u0428");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_O, "o", "O", "\u0449", "\u0429");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_P, "p", "P", "\u0437", "\u0417");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_LEFTBRACE, "[", "{", "\u0445", "\u0425");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_RIGHTBRACE, "]", "}", "\u044a", "\u042a");

    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_A, "a", "A", "\u0444", "\u0424");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_S, "s", "S", "\u044b", "\u042b");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_D, "d", "D", "\u0432", "\u0412");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_F, "f", "F", "\u0430", "\u0410");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_G, "g", "G", "\u043f", "\u041f");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_H, "h", "H", "\u0440", "\u0420");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_J, "j", "J", "\u043e", "\u041e");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_K, "k", "K", "\u043b", "\u041b");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_L, "l", "L", "\u0434", "\u0414");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_SEMICOLON, ";", ":", "\u0436", "\u0416");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_APOSTROPHE, "'", "\"", "\u044d", "\u042d");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_GRAVE, "`", "~", "\u0451", "\u0401");

    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_BACKSLASH, "\\", "|", "\\", "|");

    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_Z, "z", "Z", "\u044f", "\u042f");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_X, "x", "X", "\u0447", "\u0427");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_C, "c", "C", "\u0441", "\u0421");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_V, "v", "V", "\u043c", "\u041c");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_B, "b", "B", "\u0438", "\u0418");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_N, "n", "N", "\u0442", "\u0422");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_M, "m", "M", "\u044c", "\u042c");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_COMMA, ",", "<", "\u0431", "\u0411");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_DOT, ".", ">", "\u044e", "\u042e");
    set_key(en_char_, en_char_shift_, ru_char_, ru_char_shift_, KEY_SLASH, "/", "?", ".", ",");
}

bool AutoCorrector::load(const std::string &dict_en_aff, const std::string &dict_en_dic,
                          const std::string &dict_ru_aff, const std::string &dict_ru_dic,
                          int min_word_length, double bigram_threshold) {
    min_word_length_ = min_word_length;
    bigram_threshold_ = bigram_threshold;

    try {
        en_dict_ = std::make_unique<Hunspell>(dict_en_aff.c_str(), dict_en_dic.c_str());
        ru_dict_ = std::make_unique<Hunspell>(dict_ru_aff.c_str(), dict_ru_dic.c_str());
    } catch (...) {
        std::cerr << "auto-mode: failed to load Hunspell dictionaries" << std::endl;
        en_dict_.reset();
        ru_dict_.reset();
        return false;
    }

    // Hunspell's constructor does NOT throw on a bad aff/dic path - it just
    // logs "error: ... cannot open" to stderr on its own and hands back a
    // non-null but functionally empty object (spell() on it just always
    // says "not a word", it doesn't crash - so the try/catch above can't
    // catch this case at all). The only way to actually tell is to spell-
    // check something that MUST be a real word if the dictionary is real.
    bool en_sane = en_dict_->spell(std::string("test"));
    bool ru_sane = ru_dict_->spell(std::string("\u0442\u0435\u0441\u0442")); // "test" (RU)
    if (!en_sane || !ru_sane) {
        std::cerr << "auto-mode: dictionary sanity check failed ("
                << (en_sane ? "" : "en ") << (ru_sane ? "" : "ru ")
                << "did not load despite no exception) - check dict-*-aff/dic paths"
                << std::endl;
        en_dict_.reset();
        ru_dict_.reset();
        return false;
    }

    bool bg_en = en_bigrams_.load(dict_en_dic, 27 * 27);
    bool bg_ru = ru_bigrams_.load(dict_ru_dic, 34 * 34);
    if (!(bg_en && bg_ru)) {
        std::cerr << "auto-mode: bigram fallback unavailable, dictionary-only detection still works"
                << std::endl;
    }

    return true;
}

void AutoCorrector::decode(const std::vector<KeyEvent> &word_keys,
                            std::string &en_word, std::string &ru_word,
                            std::vector<std::string> &en_chars, std::vector<std::string> &ru_chars) const {
    en_word.clear();
    ru_word.clear();
    en_chars.clear();
    ru_chars.clear();
    bool shift_active = false;

    for (const auto &ev: word_keys) {
        if (ev.code == KEY_LEFTSHIFT || ev.code == KEY_RIGHTSHIFT) {
            shift_active = (ev.value == 1);
            continue;
        }
        if (ev.code < 0 || ev.code >= TABLE_SIZE) continue;

        const std::string &e = shift_active ? en_char_shift_[ev.code] : en_char_[ev.code];
        const std::string &r = shift_active ? ru_char_shift_[ev.code] : ru_char_[ev.code];
        if (e.empty() && r.empty()) continue; // key we have no mapping for (e.g. keypad) - skip

        en_chars.push_back(e);
        ru_chars.push_back(r);
        en_word += e;
        ru_word += r;
    }
}

bool AutoCorrector::should_correct(const std::vector<KeyEvent> &word_keys, bool current_is_ru) const {
    if (!dictionaries_ready()) return false;

    std::string en_word, ru_word;
    std::vector<std::string> en_chars, ru_chars;
    decode(word_keys, en_word, ru_word, en_chars, ru_chars);

    if (static_cast<int>(en_chars.size()) < min_word_length_) return false;

    bool current_ok = current_is_ru ? ru_dict_->spell(ru_word) : en_dict_->spell(en_word);
    bool other_ok = current_is_ru ? en_dict_->spell(en_word) : ru_dict_->spell(ru_word);

    if (current_ok) return false;   // known word on screen - never touch
    if (other_ok) return true;      // known word the other way - correct, as before

    if (!bigrams_ready()) return false;
    double current_score = current_is_ru ? ru_bigrams_.score(ru_chars) : en_bigrams_.score(en_chars);
    double other_score = current_is_ru ? en_bigrams_.score(en_chars) : ru_bigrams_.score(ru_chars);

    return (other_score - current_score) > bigram_threshold_;
}
