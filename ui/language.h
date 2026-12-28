#pragma once
#include "studio.h"
#include <FL/Fl_Preferences.H>
#include <string>
#include <cstring>

static const char *tr(const char *pt, const char *en, const char *es) {
    switch (bs_current_language()) {
        case BS_EN:
            return en;
        case BS_ES:
            return es;
        default:
            return pt;
    }
}

static std::string byte_count(int number) {
    std::string amount = std::to_string(number);
    for (int pos = static_cast<int>(amount.size()) - 3; pos > 0; pos -= 3)
        amount.insert(static_cast<size_t>(pos), tr(".", ",", " "));
    return amount;
}

static std::string note_limit() {
    return byte_count(BS_TEXT_MAX_BYTES) + " bytes";
}

static std::string note_excess(int amount) {
    auto size = byte_count(amount) + (amount == 1 ? " byte" : " bytes");
    return tr("A nota excede o limite em ", "The note is ", "La nota supera el límite en ") + size +
           tr(". O texto continua nesta janela.",
              " over the limit. Your text is still in this window.",
              ". El texto sigue en esta ventana.");
}

static const char *comparison_field(const char *message) {
    if (!strcmp(message, bs_text(BS_INVALID_EXPECTATION)))
        return "comm_expect";
    if (!strcmp(message, bs_text(BS_EMPTY_COMPARISON)) ||
        !strcmp(message, bs_text(BS_INVALID_MASK)) ||
        !strcmp(message, bs_text(BS_MASK_WITHOUT_EXPECTATION)))
        return "comm_mask";
    return "";
}
