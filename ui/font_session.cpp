#include "font_session.h"
#include <FL/Fl.H>
#include <FL/platform.H>
#include <X11/Xft/Xft.h>
#include <pango/pangocairo.h>
#include <algorithm>
#include <vector>

namespace {
    // No FLTK 1.4.5 estático, cada abertura de face/tamanho adquire uma referência.
    // A mesma fonte pode aparecer várias vezes. Só a thread da interface usa essa lista.
    std::vector<XftFont *> open_fonts;
}

extern "C" XftFont *__real_XftFontOpenPattern(Display *, FcPattern *);
extern "C" void __real_XftFontClose(Display *, XftFont *);

extern "C" XftFont *__wrap_XftFontOpenPattern(Display *display, FcPattern *pattern) {
    auto *font = __real_XftFontOpenPattern(display, pattern);
    if (font && display == fl_display) {
        try {
            open_fonts.push_back(font);
        } catch (...) {
            __real_XftFontClose(display, font);
            return nullptr;
        }
    }
    return font;
}

extern "C" void __wrap_XftFontClose(Display *display, XftFont *font) {
    if (display == fl_display) {
        const auto found = std::find(open_fonts.begin(), open_fonts.end(), font);
        if (found != open_fonts.end())
            open_fonts.erase(found);
    }
    __real_XftFontClose(display, font);
}

// Inicie o mapa usado pelos PDFs antes de o Xft adquirir a configuração de fontes.
// Ambos vivem até o encerramento da interface, inclusive quando ela exporta documentos.
FontSession::FontSession()
    : initialized(pango_cairo_font_map_get_default() != nullptr && XftInit(nullptr)) {
}

FontSession::~FontSession() {
    if (!initialized)
        return;
    // Nenhuma janela ou exportação de PDF pode continuar usando as fontes a partir daqui.
    if (fl_display) {
        for (auto *font : open_fonts)
            __real_XftFontClose(fl_display, font);
        open_fonts.clear();
        fl_close_display();
        fl_display = nullptr;
    }
    pango_cairo_font_map_set_default(nullptr);
    cairo_debug_reset_static_data();
    FcFini();
}
