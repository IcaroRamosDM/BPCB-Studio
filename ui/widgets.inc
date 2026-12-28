struct Palette {
    Fl_Color bg, card, ink, muted, line, accent, soft, error;
    Fl_Color frame, violet, selected, warning;
};

static Palette pal;
static bool dark = false;
static bool high_contrast = false;

static constexpr Fl_Color graphite = 0x18181600;
static constexpr Fl_Color black = 0x07070700;
static constexpr Fl_Color blue = 0x0254FD00;
static constexpr Fl_Color sky = 0x0B81FF00;
static constexpr Fl_Color violet = 0x7427F300;
static constexpr Fl_Color lilac = 0x8D43E300;
static constexpr Fl_Color yellow = 0xFFD21A00;

static void draw_field_frame(int x, int y, int width, int height, Fl_Color fill) {
    fl_color(fill);
    fl_rounded_rectf(x, y, width, height, 6);
    fl_color(pal.frame);
    fl_rounded_rect(x, y, width, height, 6);
}

static constexpr Fl_Boxtype text_frame = FL_FREE_BOXTYPE;
static constexpr Fl_Boxtype control_frame = static_cast<Fl_Boxtype>(FL_FREE_BOXTYPE + 1);

static void colors() {
    if (high_contrast)
        pal = {black,      black,      FL_WHITE, FL_WHITE,   FL_WHITE, yellow,
               0x14376500, 0xFFADAA00, FL_WHITE, 0xD3B8FF00, yellow,   0x340B1000};
    else if (dark)
        pal = {0x0E101600, graphite,   0xF7F8FD00, 0xC0C5D100, 0x39414E00, 0x88BCFF00,
               0x17355F00, 0xFFABAA00, 0x7A879B00, 0xC9ABFF00, sky,        0x411C2400};
    else
        pal = {0xF4F6FB00, FL_WHITE,   graphite,   0x48556A00, 0xDDE2EC00, blue,
               0xE3EDFF00, 0xAB203100, 0x737E9100, violet,     blue,       0xFFECEF00};

    unsigned char r, g, b;
    Fl::get_color(pal.bg, r, g, b);
    Fl::background(r, g, b);
    Fl::get_color(pal.card, r, g, b);
    Fl::background2(r, g, b);
    Fl::get_color(pal.ink, r, g, b);
    Fl::foreground(r, g, b);
    Fl::set_color(FL_SELECTION_COLOR, dark ? yellow : blue);
    Fl::set_boxtype(text_frame, draw_field_frame, 12, 10, 24, 20);
    Fl::set_boxtype(control_frame, draw_field_frame, 5, 3, 10, 6);
}

// Os testes em tela virtual não devem ler nem modificar as preferências de uso.
static void preferences(bool save) {
    Fl_Preferences settings(Fl_Preferences::USER, "BPCB", "Studio");
    if (save) {
        settings.set("language", static_cast<int>(bs_current_language()));
        settings.set("theme", high_contrast ? 2 : dark ? 1 : 0);
        return;
    }
    int locale = 0, theme = 0;
    settings.get("language", locale, 0);
    settings.get("theme", theme, 0);
    if (locale >= 0 && locale <= 2)
        bs_select_language(static_cast<bs_language>(locale));
    high_contrast = theme == 2;
    dark = theme == 1 || high_contrast;
}

struct Action : Fl_Button {
    std::function<void()> action;
    bool primary = false;
    bool save_action = false;
    bool navigation = false;
    bool destructive = false;
    bool hovered = false;

    Action(int x, int y, int w, int h, const char *text, std::function<void()> cb = {},
           bool strong = false)
        : Fl_Button(x, y, w, h), action(std::move(cb)), primary(strong) {
        copy_label(text);
        box(FL_FLAT_BOX);
        down_box(FL_FLAT_BOX);
        labelsize(14);
        callback([](Fl_Widget *w, void *) {
            auto f = static_cast<Action *>(w)->action;
            if (f)
                f();
        });
    }

    int handle(int event) override {
        if (event == FL_ENTER || event == FL_LEAVE) {
            hovered = event == FL_ENTER;
            redraw();
        }
        if (event == FL_KEYDOWN &&
            (Fl::event_key() == FL_Enter || Fl::event_key() == FL_KP_Enter)) {
            do_callback();
            return 1;
        }
        return Fl_Button::handle(event);
    }

    void draw() override {
        const bool enabled = active_r() != 0;
        const bool strong = enabled && primary && !navigation;
        const bool selected = enabled && primary && navigation;
        const bool hot = enabled && (hovered || value() != 0);
        Fl_Color fill = (selected || hot) ? pal.soft : pal.card;
        Fl_Color ink = enabled ? pal.ink : pal.muted;
        if (enabled && destructive)
            ink = pal.error;
        if (strong) {
            fill = save_action ? yellow : pal.selected;
            ink = (save_action || dark) ? black : FL_WHITE;
            if (hot && !high_contrast)
                fill = fl_color_average(fill, ink == black ? FL_WHITE : black, 0.90f);
        } else if (selected)
            ink = dark ? pal.ink : pal.accent;
        if (!enabled)
            fill = pal.bg;

        fl_push_clip(x(), y(), w(), h());
        fl_color(fill);
        fl_rounded_rectf(x(), y(), w(), h(), 6);
        if (!navigation) {
            fl_color(!enabled ? pal.line
                     : strong ? (save_action && !dark ? 0xA4730000 : fill)
                     : hot    ? pal.accent
                              : pal.frame);
            fl_rounded_rect(x(), y(), w(), h(), 6);
        } else if (selected) {
            fl_color(pal.selected);
            fl_rectf(x(), y() + 7, 4, h() - 14);
        }
        fl_color(ink);
        const int inset = navigation ? 14 : 6;
        int font = (strong || selected) ? FL_HELVETICA_BOLD : FL_HELVETICA;
        fl_font(font, labelsize());
        if (fl_width(label()) > w() - 2 * inset)
            fl_font(font, labelsize() - 1);
        fl_draw(label(), x() + inset, y(), w() - 2 * inset, h(),
                (navigation ? FL_ALIGN_LEFT : FL_ALIGN_CENTER) | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
        if (enabled && Fl::focus() == this) {
            fl_color(strong ? ink : high_contrast ? yellow : dark ? sky : lilac);
            fl_rounded_rect(x() + 3, y() + 3, w() - 6, h() - 6, 4);
            fl_rounded_rect(x() + 4, y() + 4, w() - 8, h() - 8, 3);
        }
        fl_pop_clip();
    }
};

static Fl_Box *ui_label(int x, int y, int w, int h, const std::string &text, int size = 14,
                        Fl_Color color = 0) {
    auto *b = new Fl_Box(x, y, w, h);
    b->copy_label(text.c_str());
    b->labelsize(size);
    if (size >= 19)
        b->labelfont(FL_HELVETICA_BOLD);
    b->labelcolor(color ? color : pal.ink);
    b->align(FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    return b;
}

static void field_style(Fl_Input_ *i) {
    i->box(control_frame);
    i->color(pal.card);
    i->textcolor(pal.ink);
    i->textsize(14);
    i->selection_color(FL_SELECTION_COLOR);
}

// O FLTK continua responsável pelo menu e pelo teclado. O controle fechado
// segue o mesmo contorno dos outros campos, inclusive em alto contraste.
struct Selector : Fl_Choice {
    using Fl_Choice::Fl_Choice;

    void draw() override {
        draw_field_frame(x(), y(), w(), h(), active_r() ? pal.card : pal.bg);
        const int width = std::max(1, w() - 36);
        if (mvalue() && mvalue()->label()) {
            fl_color(active_r() ? pal.ink : pal.muted);
            fl_font(textfont(), textsize());
            if (fl_width(mvalue()->label()) > width)
                fl_font(textfont(), textsize() - 1);
            fl_draw(mvalue()->label(), x() + 10, y(), width, h(),
                    FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
        }
        fl_color(pal.muted);
        const int ax = x() + w() - 17, ay = y() + h() / 2;
        fl_line_style(FL_SOLID | FL_CAP_ROUND, 2);
        fl_line(ax - 4, ay - 2, ax, ay + 2, ax + 4, ay - 2);
        fl_line_style(0);
        if (active_r() && Fl::focus() == this) {
            fl_color(high_contrast ? yellow : dark ? sky : lilac);
            fl_rounded_rect(x() + 2, y() + 2, w() - 4, h() - 4, 5);
            fl_rounded_rect(x() + 3, y() + 3, w() - 6, h() - 6, 4);
        }
    }
};

static void choice_style(Fl_Choice *i) {
    i->box(control_frame);
    i->color(pal.card);
    i->textcolor(pal.ink);
    i->textsize(14);
    i->labelcolor(pal.ink);
    i->selection_color(FL_SELECTION_COLOR);
}

struct FrameControls {
    template <class Field> static void field(Field *control) {
        control->box(control_frame);
        control->color(pal.card);
        control->textcolor(pal.ink);
        control->labelcolor(pal.muted);
        control->selection_color(pal.soft);
    }

    static Fl_Choice *choice(int x, int y, int w) {
        auto *control = new Selector(x, y, w, 32);
        choice_style(control);
        return control;
    }

    static Fl_Button *action(int x, int y, int w, const char *text, bool primary) {
        return new Action(x, y, w, 34, text, {}, primary);
    }
};

using WorkbenchFrameEditor = FrameEditor<FrameControls>;

class Check : public Fl_Check_Button {
public:
    using Fl_Check_Button::Fl_Check_Button;

    void draw() override {
        const int left = x() + 3;
        const int top = y() + (h() - 16) / 2;
        const bool enabled = active_r();
        fl_push_clip(x(), y(), w(), h());
        fl_color(value() && enabled ? pal.selected : pal.card);
        fl_rounded_rectf(left, top, 16, 16, 4);
        fl_color(value() && enabled ? pal.selected : pal.frame);
        fl_rounded_rect(left, top, 16, 16, 4);
        if (value()) {
            fl_color(!enabled ? pal.muted : dark ? black : FL_WHITE);
            fl_line_style(FL_SOLID | FL_CAP_ROUND, 2);
            fl_line(left + 3, top + 8, left + 7, top + 12, left + 13, top + 4);
            fl_line_style(0);
        }
        if (label() && w() > 26) {
            fl_color(enabled ? pal.ink : pal.muted);
            fl_font(labelfont(), labelsize());
            fl_draw(label(), x() + 24, y(), w() - 24, h(),
                    FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP | FL_ALIGN_CLIP);
        }
        if (enabled && Fl::focus() == this) {
            fl_color(high_contrast ? yellow : dark ? sky : lilac);
            fl_rounded_rect(left - 3, top - 3, 22, 22, 5);
        }
        fl_pop_clip();
    }
};

class SectionTabs : public Fl_Tabs {
public:
    SectionTabs(int x, int y, int w, int h) : Fl_Tabs(x, y, w, h) {
        box(FL_FLAT_BOX);
    }

protected:
    void draw_tab(int left, int right, int, int height, Fl_Widget *page, int, int) override {
        const int width = right - left;
        if (height <= 0 || width <= 0)
            return;
        left += tab_offset;
        const bool current = page->visible();
        fl_push_clip(left, y(), width, height);
        fl_color(current || page == push() ? pal.soft : pal.bg);
        fl_rectf(left, y(), width, height);
        fl_color(current ? pal.selected : pal.line);
        const int line = current ? 3 : 1;
        fl_rectf(left, y() + height - line, width, line);
        fl_color(current ? pal.accent : pal.ink);
        fl_font(page->labelfont(), page->labelsize());
        fl_draw(page->label(), left, y(), width, height - 2,
                FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
        if (current && Fl::focus() == this) {
            fl_color(high_contrast ? yellow : dark ? sky : lilac);
            fl_rounded_rect(left + 1, y() + 1, width - 2, height - 2, 4);
        }
        fl_pop_clip();
    }
};

static std::vector<std::string> wrap(const std::string &s, int width, int size = 14) {
    std::vector<std::string> lines;
    std::string line;
    fl_font(FL_HELVETICA, size);
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        size_t n = c < 128 ? 1 : ((c & 0xe0) == 0xc0 ? 2 : ((c & 0xf0) == 0xe0 ? 3 : 4));
        n = std::min(n, s.size() - i);
        if (c == '\n') {
            lines.push_back(line);
            line.clear();
            i++;
            continue;
        }
        std::string token = s.substr(i, n);
        if (!line.empty() && fl_width((line + token).c_str()) > width) {
            auto space = line.find_last_of(" ");
            if (space != std::string::npos && space > line.size() / 3) {
                lines.push_back(line.substr(0, space));
                line = line.substr(space + 1);
            } else {
                lines.push_back(line);
                line.clear();
            }
        }
        line += token;
        i += n;
    }
    lines.push_back(line);
    return lines;
}

struct Grid : Fl_Table_Row {
    std::vector<std::string> headings;
    std::vector<std::vector<std::string>> items;
    std::vector<double> fractions;
    std::function<void(int, bool)> selected;

    Grid(int x, int y, int w, int h) : Fl_Table_Row(x, y, w, h) {
        box(FL_BORDER_FRAME);
        table_box(FL_NO_BOX);
        color(pal.card);
        selection_color(pal.soft);
        row_header(0);
        col_header(1);
        col_header_height(34);
        row_resize(0);
        col_resize(0);
        type(SELECT_SINGLE);
        when(FL_WHEN_RELEASE);
        callback([](Fl_Widget *w, void *) {
            auto *g = static_cast<Grid *>(w);
            if (g->callback_context() != CONTEXT_CELL)
                return;
            int r = g->callback_row();
            if (r >= 0 && r < (int)g->items.size() && g->selected)
                g->selected(r, Fl::event_clicks() > 0);
        });
        end();
    }

    void sizes() {
        int total = std::max(100, w() - 24), used = 0;
        for (int c = 0; c < (int)headings.size(); c++) {
            int cw =
                c == (int)headings.size() - 1 ? total - used : (int)(total * fractions[(size_t)c]);
            col_width(c, std::max(50, cw));
            used += cw;
        }
        for (int r = 0; r < (int)items.size(); r++) {
            int h = 38;
            for (int c = 0; c < (int)items[(size_t)r].size(); c++)
                h = std::max(
                    h, 14 + (int)wrap(items[(size_t)r][(size_t)c], std::max(30, col_width(c) - 24))
                                    .size() *
                                18);
            row_height(r, h);
        }
    }

    void data(std::vector<std::string> heads, std::vector<std::vector<std::string>> rows_,
              std::vector<double> widths = {}) {
        headings = std::move(heads);
        items = std::move(rows_);
        fractions = std::move(widths);
        if (fractions.size() != headings.size())
            fractions.assign(headings.size(), 1.0 / (double)std::max((size_t)1, headings.size()));
        cols((int)headings.size());
        rows((int)items.size());
        select_all_rows(0);
        sizes();
        redraw();
    }

    void resize(int x, int y, int w, int h) override {
        Fl_Table_Row::resize(x, y, w, h);
        sizes();
    }

    void rect(int row, int &x, int &y, int &w, int &h) {
        find_cell(CONTEXT_CELL, row, 0, x, y, w, h);
        w = this->w() - 24;
    }

    void head_rect(int &x, int &y, int &w, int &h) {
        find_cell(CONTEXT_COL_HEADER, 0, 0, x, y, w, h);
        w = this->w() - 24;
    }

    void draw_cell(TableContext ctx, int r, int c, int x, int y, int w, int h) override {
        if (ctx == CONTEXT_STARTPAGE) {
            fl_font(FL_HELVETICA, 14);
            return;
        }
        if (ctx != CONTEXT_CELL && ctx != CONTEXT_COL_HEADER)
            return;
        fl_push_clip(x, y, w, h);
        bool head = ctx == CONTEXT_COL_HEADER;
        fl_color(head ? pal.bg : (row_selected(r) ? pal.soft : pal.card));
        fl_rectf(x, y, w, h);
        if (!head && c == 0 && row_selected(r)) {
            fl_color(pal.accent);
            fl_rectf(x, y + 3, 4, h - 6);
        }
        fl_color(pal.line);
        fl_line(x, y + h - 1, x + w, y + h - 1);
        fl_color(head ? pal.muted : pal.ink);
        fl_font(FL_HELVETICA, head ? 12 : 14);
        std::string text;
        if (c >= 0 && c < (int)headings.size()) {
            if (head)
                text = headings[(size_t)c];
            else if (r >= 0 && r < (int)items.size() && c < (int)items[(size_t)r].size())
                text = items[(size_t)r][(size_t)c];
        }
        auto lines = wrap(text, w - 24, head ? 12 : 14);
        int yy = y + 23;
        for (auto &l : lines) {
            fl_draw(l.c_str(), x + 12, yy);
            yy += 18;
        }
        fl_pop_clip();
    }
};

struct TextPanel : Fl_Text_Display {
    Fl_Text_Buffer buffer;

    TextPanel(int x, int y, int w, int h, const std::string &s = "") : Fl_Text_Display(x, y, w, h) {
        Fl_Text_Display::buffer(&buffer);
        buffer.text(s.c_str());
        box(text_frame);
        color(pal.card);
        textcolor(pal.ink);
        textfont(FL_HELVETICA);
        textsize(14);
        wrap_mode(WRAP_AT_BOUNDS, 0);
    }

    ~TextPanel() {
        Fl_Text_Display::buffer(nullptr);
    }

    void text(const std::string &s) {
        buffer.text(s.c_str());
    }
};

static void message(const std::string &title, const std::string &text) {
    Fl_Double_Window win(700, 450, title.c_str());
    win.color(pal.bg);
    ui_label(24, 22, 652, 42, title, 23);
    auto *display = new TextPanel(24, 76, 652, 298, text);
    auto *close = new Action(536, 394, 140, 36, tr("Fechar", "Close", "Cerrar"), [&] {
        win.hide();
    });
    win.end();
    win.resizable(display);
    win.size_range(580, 350);
    win.set_modal();
    win.show();
    close->take_focus();
    while (win.shown())
        Fl::wait();
}

static bool question(const std::string &title, const std::string &text,
                     const char *cancel = nullptr, const char *accept = nullptr) {
    bool yes = false;
    Fl_Double_Window win(640, 340, title.c_str());
    win.color(pal.bg);
    ui_label(24, 22, 592, 44, title, 22);
    auto *body = new TextPanel(24, 78, 592, 194, text);
    auto *back =
        new Action(178, 288, 220, 36, cancel ? cancel : tr("Cancelar", "Cancel", "Cancelar"), [&] {
            win.hide();
        });
    auto *confirm = new Action(
        410, 288, 206, 36, accept ? accept : tr("Continuar", "Continue", "Continuar"),
        [&] {
            yes = true;
            win.hide();
        },
        accept == nullptr);
    confirm->destructive = accept != nullptr;
    win.end();
    win.resizable(body);
    win.size_range(600, 320);
    win.set_modal();
    win.show();
    back->take_focus();
    while (win.shown())
        Fl::wait();
    return yes;
}

static std::string parent_path(std::string p) {
    char *absolute = g_canonicalize_filename(p.c_str(), nullptr),
         *dir = g_path_get_dirname(absolute);
    std::string result = dir;
    g_free(dir);
    g_free(absolute);
    return result;
}

static std::string basename_path(const std::string &p) {
    auto slash = p.find_last_of('/');
    return slash == std::string::npos ? p : p.substr(slash + 1);
}

static void retire_task(bs_task *task, bool remove_preview = false) {
    if (!task)
        return;
    unwatch_work(task, bs_task_fd(task));

    struct Retirement {
        bs_task *task;
        bool remove;
    };

    auto cleanup = [](int, void *ctx) {
        auto *r = static_cast<Retirement *>(ctx);
        if (!bs_task_done(r->task))
            return;
        unwatch_work(r->task, bs_task_fd(r->task));
        bc_error ignored = {{0}};
        json_object *result = bs_task_result(r->task, &ignored);
        if (r->remove)
            bs_remove_temp(bc_str(result, "root"));
        json_object_put(result);
        bs_task_free(r->task);
        delete r;
    };
    auto *r = new Retirement{task, remove_preview};
    if (bs_task_done(task))
        cleanup(0, r);
    else
        watch_work(task, bs_task_fd(task), cleanup, r);
}
