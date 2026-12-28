// Símbolo do editor. A trilha e o lápis distinguem o Studio do executor.
struct EditorMark : Fl_Box {
    EditorMark(int x, int y) : Fl_Box(x, y, 44, 44) {
    }

    void draw() override {
        fl_color(dark ? lilac : violet);
        fl_rounded_rectf(x(), y(), w(), h(), 11);
        fl_line_style(FL_SOLID, 2);
        fl_color(FL_WHITE);
        fl_xyline(x() + 9, y() + 12, x() + 19, y() + 21, x() + 33);
        fl_xyline(x() + 9, y() + 22, x() + 13, y() + 32, x() + 21);
        for (auto point : {std::pair<int, int>{9, 12}, {33, 21}, {9, 22}, {21, 32}})
            fl_pie(x() + point.first - 3, y() + point.second - 3, 6, 6, 0, 360);
        fl_color(yellow);
        fl_line_style(FL_SOLID | FL_CAP_ROUND, 4);
        fl_line(x() + 25, y() + 15, x() + 33, y() + 7);
        fl_line_style(0);
    }
};

struct StepNumber : Fl_Box {
    StepNumber(int x, int y, int number) : Fl_Box(x, y, 32, 32) {
        copy_label(("0" + std::to_string(number)).c_str());
    }

    void draw() override {
        fl_color(pal.soft);
        fl_rounded_rectf(x(), y(), w(), h(), 8);
        fl_color(pal.accent);
        fl_font(FL_HELVETICA_BOLD, 14);
        fl_draw(label(), x(), y(), w(), h(), FL_ALIGN_CENTER | FL_ALIGN_INSIDE);
    }
};

static Fl_Box *strip(int x, int y, int width, int height, Fl_Color fill) {
    auto *box = new Fl_Box(FL_FLAT_BOX, x, y, width, height, nullptr);
    box->color(fill);
    return box;
}

static Fl_Box *section(int x, int y, int width, const char *text) {
    auto *heading = ui_label(x, y, width, 20, text, 12, pal.violet);
    heading->labelfont(FL_HELVETICA_BOLD);
    return heading;
}

void Studio::change_preferences(int locale, int theme) {
    if (locale < 0 || locale > 2 || theme < 0 || theme > 2 || busy())
        return;
    bs_select_language(static_cast<bs_language>(locale));
    dark = theme != 0;
    high_contrast = theme == 2;
    if (!testing)
        preferences(true);
    colors();
    render();
    focus_note();
}

void Studio::about() {
    const char *title = tr("Sobre o BPCB Studio", "About BPCB Studio", "Acerca de BPCB Studio");
    std::string body =
        std::string("BPCB Studio " BS_VERSION " · " BS_PLATFORM_LABEL "\n\n") +
        tr("Editor de procedimentos de teste de placas eletrônicas.",
           "Editor for circuit board test procedures.",
           "Editor de procedimientos de prueba de placas electrónicas.") +
        "\n\nÍcaro Ramos Rodrigues dos Santos\n" +
        tr("Engenheiro Eletrônico", "Electronic Engineer", "Ingeniero electrónico") +
        "\n\nicaroelt@gmail.com\nhttps://github.com/IcaroRamosDM\n"
        "https://www.linkedin.com/in/icaro-ramos-r/\n\n" +
        tr("© 2026. Todos os direitos reservados. Os componentes de terceiros mantêm suas "
           "licenças.",
           "© 2026. All rights reserved. Third-party components retain their own licenses.",
           "© 2026. Todos los derechos reservados. Los componentes de terceros conservan sus "
           "licencias.");
    message(title, body);
    if (about_button)
        about_button->take_focus();
}

void Studio::build_header() {
    header = new Fl_Group(0, 0, w(), 88);
    header->resizable(nullptr);
    strip(0, 0, w(), 87, pal.card);
    strip(0, 87, w(), 1, pal.line);
    new EditorMark(20, 21);
    ui_label(78, 16, 220, 32, "BPCB Studio", 23);
    ui_label(79, 50, 220, 21,
             tr("Editor de testes de placas", "Board test editor", "Editor de pruebas de placas"),
             13, pal.muted);
    const int right = w() - 24;
    const int controls = right - 300;
    ui_label(controls, 10, 140, 20, tr("Idioma", "Language", "Idioma"), 12, pal.muted);
    locale_choice = new Selector(controls, 32, 144, 36);
    choice_style(locale_choice);
    locale_choice->add("Português (BR)|English|Español");
    locale_choice->value(static_cast<int>(bs_current_language()));
    ui_label(controls + 156, 10, 144, 20, tr("Tema", "Theme", "Tema"), 12, pal.muted);
    theme_choice = new Selector(controls + 156, 32, 144, 36);
    choice_style(theme_choice);
    theme_choice->add(tr("Claro|Escuro|Alto contraste", "Light|Dark|High contrast",
                         "Claro|Oscuro|Alto contraste"));
    theme_choice->value(high_contrast ? 2 : dark ? 1 : 0);
    auto changed = [](Fl_Widget *, void *ctx) {
        auto *app = static_cast<Studio *>(ctx);
        const int locale = app->locale_choice->value();
        const int theme = app->theme_choice->value();
        app->later([app, locale, theme] {
            app->change_preferences(locale, theme);
        });
    };
    locale_choice->callback(changed, this);
    theme_choice->callback(changed, this);
    if (project) {
        auto *undo = new Action(controls - 392, 32, 42, 36, "↶", [this] {
            history(false);
        });
        undo->labelsize(20);
        undo->shortcut(FL_CTRL + 'z');
        if (undo_states.empty())
            undo->deactivate();
        auto *redo = new Action(controls - 344, 32, 42, 36, "↷", [this] {
            history(true);
        });
        redo->labelsize(20);
        redo->shortcut(FL_CTRL + 'y');
        if (redo_states.empty())
            redo->deactivate();
        new Action(controls - 290, 32, 78, 36, tr("Novo", "New", "Nuevo"), [this] {
            new_project();
        });
        new Action(controls - 204, 32, 78, 36, tr("Abrir", "Open", "Abrir"), [this] {
            open();
        });
        save_button = new Action(
            controls - 118, 32, 102, 36, tr("Salvar", "Save", "Guardar"),
            [this] {
                save();
            },
            true);
        save_button->save_action = true;
    }
    header->end();
}

void Studio::build_sidebar() {
    sidebar = new Fl_Group(0, 88, 216, h() - 152);
    sidebar->resizable(nullptr);
    strip(0, 88, 215, h() - 152, pal.card);
    strip(215, 88, 1, h() - 152, pal.line);
    section(24, 112, 176,
            project ? tr("PROJETO", "PROJECT", "PROYECTO") : tr("INÍCIO", "START", "INICIO"));
    if (project) {
        const std::pair<const char *, const char *> sections[] = {
            {"overview", tr("Visão geral", "Overview", "Resumen")},
            {"components", tr("Componentes", "Components", "Componentes")},
            {"devices", tr("Dispositivos", "Devices", "Dispositivos")},
            {"signals", tr("Conexões e sinais", "Wiring and signals", "Conexiones y señales")},
            {"tests", tr("Testes e etapas", "Tests and steps", "Pruebas y pasos")},
            {"documents", tr("Documentos", "Documents", "Documentos")},
            {"notes", tr("Notas", "Notes", "Notas")},
            {"tools", tr("Ferramentas", "Tools", "Herramientas")}};
        int y = 140;
        for (const auto &item : sections) {
            auto *action = new Action(
                12, y, 190, 40, item.second,
                [this, id = item.first] {
                    later([this, id] {
                        go(id);
                    });
                },
                page == item.first);
            action->navigation = true;
            if (!strcmp(item.first, "notes"))
                notes_tab = action;
            y += 45;
        }
    } else {
        new Action(16, 140, 182, 40, tr("Abrir projeto", "Open project", "Abrir proyecto"), [this] {
            open();
        });
        new Action(16, 192, 182, 40, tr("Criar projeto", "New project", "Crear proyecto"), [this] {
            new_project();
        });
    }
    strip(20, h() - 185, 172, 1, pal.line);
    auto *import =
        new Action(12, h() - 171, 190, 40,
                   tr("Importar .bancada", "Import .bancada", "Importar .bancada"), [this] {
                       import_package();
                   });
    import->navigation = true;
    about_button = new Action(12, h() - 123, 190, 40,
                              tr("Sobre o Studio", "About Studio", "Acerca de Studio"), [this] {
                                  about();
                              });
    about_button->navigation = true;
    sidebar->end();
}

void Studio::build_footer() {
    footer = new Fl_Group(0, h() - 64, w(), 64);
    footer->resizable(nullptr);
    strip(0, h() - 64, w(), 64, pal.card);
    strip(0, h() - 64, w(), 1, pal.line);
    status = ui_label(20, h() - 52, project ? w() - 680 : w() - 40, 42, "", 13, pal.muted);
    status->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP | FL_ALIGN_CLIP);
    if (project) {
        const bool show_details =
            save_failure == BS_SAVE_DESTINATION || (save_failure != BS_SAVE_OK && page != "notes");
        if (show_details) {
            status->resize(20, h() - 52, w() - 450, 42);
            if (page != "notes" &&
                (save_failure == BS_SAVE_DESTINATION || save_failure == BS_SAVE_NOTES))
                recovery = new Action(
                    w() - 412, h() - 50, 170, 36, "",
                    [this] {
                        recovery_action();
                    },
                    true);
            new Action(w() - 230, h() - 50, 206, 36,
                       tr("Detalhes da falha", "Error details", "Detalles del error"), [this] {
                           message(tr("Falha ao salvar", "Save failed", "Error al guardar"),
                                   save_detail);
                       });
        } else {
            new Action(w() - 654, h() - 50, 132, 36, tr("Depurar", "Debug", "Depurar"), [this] {
                simulate(true);
            });
            new Action(w() - 510, h() - 50, 132, 36, tr("Validar", "Validate", "Validar"), [this] {
                validate();
            });
            new Action(w() - 366, h() - 50, 150, 36,
                       tr("Simular teste", "Simulate test", "Simular prueba"), [this] {
                           simulate();
                       });
            new Action(w() - 204, h() - 50, 180, 36,
                       tr("Exportar .bancada", "Export .bancada", "Exportar .bancada"), [this] {
                           export_package();
                       });
        }
    }
    footer->end();
}

void Studio::welcome() {
    const int left = 256, width = w() - left - 42;
    section(left, 132, width, tr("PRIMEIROS PASSOS", "GETTING STARTED", "PRIMEROS PASOS"));
    ui_label(left, 164, width, 48,
             tr("Prepare um teste de placa", "Build a board test", "Prepara una prueba de placa"),
             30);
    ui_label(left, 224, width, 55,
             tr("Comece com o divisor de tensão de exemplo. Edite as notas e simule o teste "
                "sem conectar uma placa.",
                "Start with a sample voltage divider. Edit its notes and simulate the test "
                "without connecting a board.",
                "Empieza con un divisor de tensión de ejemplo. Edita las notas y simula la prueba "
                "sin conectar una placa."),
             16, pal.muted);
    auto *example = new Action(
        left, 298, 210, 44, tr("Abrir exemplo", "Open example", "Abrir ejemplo"),
        [this] {
            new_project(true);
        },
        true);
    example->save_action = true;
    ui_label(left + 229, 309, width - 229, 28,
             tr("O exemplo abre como rascunho.", "The example opens as a draft.",
                "El ejemplo se abre como borrador."),
             14, pal.muted);
    const char *titles[] = {
        tr("Descreva a placa", "Describe the board", "Describe la placa"),
        tr("Monte o procedimento", "Set up the procedure", "Prepara el procedimiento"),
        tr("Revise e simule", "Review and simulate", "Revisa y simula")};
    const char *hints[] = {
        tr("Identifique a revisão e os pontos de medição.",
           "Identify the revision and the measurement points.",
           "Indica la revisión y los puntos de medición."),
        tr("Organize as etapas e escreva notas para quem vai executar o teste.",
           "Order the steps and write notes for the person running the test.",
           "Ordena los pasos y escribe notas para quien realizará la prueba."),
        tr("Salve o projeto .bpcb antes de simular. Exporte o .bancada para usar no BPCB.",
           "Save the .bpcb project before simulating. Export a .bancada file to use in BPCB.",
           "Guarda el proyecto .bpcb antes de simular. Exporta el archivo .bancada para BPCB.")};
    for (int i = 0; i < 3; ++i) {
        const int y = 377 + 80 * i;
        strip(left, y, width, 1, pal.line);
        new StepNumber(left, y + 16, i + 1);
        auto *title = ui_label(left + 50, y + 12, width - 50, 26, titles[i], 16);
        title->labelfont(FL_HELVETICA_BOLD);
        ui_label(left + 50, y + 40, width - 50, 38, hints[i], 14, pal.muted);
    }
}

void Studio::overview() {
    auto *board = bc_get(project, "board");
    const int x = 244, width = w() - 276;
    const std::string name = std::string(bc_str(board, "pcb")) + " · " + bc_str(board, "revision");
    ui_label(x, 114, width, 42, name, 24)->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    file_state = ui_label(x, 162, width, 36, "", 14, pal.muted);
    file_state->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    new Action(x, 211, 236, 40, tr("Editar identificação", "Edit board details", "Editar datos"),
               [this] {
                   edit_board();
               });
    new Action(
        x + 250, 211, 206, 40, tr("Editar notas", "Edit notes", "Editar notas"),
        [this] {
            later([this] {
                go("notes");
            });
        },
        true);
    new Action(x + 470, 211, 230, 40,
               tr("Ver testes e etapas", "View tests and steps", "Ver pruebas y pasos"), [this] {
                   later([this] {
                       go("tests");
                   });
               });
    const std::pair<const char *, const char *> counts[] = {
        {"components", tr("Componentes", "Components", "Componentes")},
        {"devices", tr("Dispositivos", "Devices", "Dispositivos")},
        {"tests", tr("Testes", "Tests", "Pruebas")},
        {"documents", tr("Documentos", "Documents", "Documentos")}};
    const int span = width / 4;
    strip(x, 280, width, 88, pal.card);
    for (int i = 0; i < 4; ++i) {
        const int column = x + span * i;
        if (i)
            strip(column, 295, 1, 58, pal.line);
        ui_label(column + 16, 293, span - 22, 34,
                 std::to_string(json_object_array_length(bc_get(project, counts[i].first))), 22,
                 pal.violet);
        ui_label(column + 16, 330, span - 22, 25, counts[i].second, 14, pal.muted);
    }
    section(x, 404, width,
            tr("PREPARAÇÃO E CONEXÕES", "SETUP AND WIRING", "PREPARACIÓN Y CONEXIONES"));
    const char *instructions = bc_str(board, "connections");
    new TextPanel(x, 436, width, h() - 524,
                  *instructions
                      ? instructions
                      : tr("Use Editar identificação para descrever como conectar a placa.",
                           "Use Edit board details to describe how to connect your board.",
                           "Usa Editar datos para explicar cómo conectar la placa."));
}
