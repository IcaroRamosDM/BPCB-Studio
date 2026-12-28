struct NoteEditor : Fl_Text_Editor {
    using Fl_Text_Editor::Fl_Text_Editor;

    int handle(int event) override {
        if (event == FL_FOCUS || event == FL_UNFOCUS)
            redraw();
        return Fl_Text_Editor::handle(event);
    }

    void draw() override {
        Fl_Text_Editor::draw();
        if (Fl::focus() == this) {
            fl_color(high_contrast ? yellow : dark ? sky : blue);
            fl_rounded_rect(x(), y(), w(), h(), 6);
            fl_rounded_rect(x() + 1, y() + 1, w() - 2, h() - 2, 5);
        }
    }
};

struct NoteNotice : Fl_Box {
    using Fl_Box::Fl_Box;

    void draw() override {
        fl_color(color());
        fl_rounded_rectf(x(), y(), w(), h(), 6);
        fl_color(labelcolor());
        fl_rectf(x() + 1, y() + 10, 3, h() - 20);
        fl_font(FL_HELVETICA, labelsize());
        fl_draw(label(), x() + 17, y(), w() - 32, h(),
                FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP | FL_ALIGN_CLIP);
    }
};

bool Studio::has_draft() const {
    return project && (dirty || note_dirty || path.empty());
}

std::string Studio::file_caption() const {
    if (has_draft())
        return tr("Rascunho nesta janela", "Draft in this window", "Borrador en esta ventana");
    return tr("Salvo em ", "Saved in ", "Guardado en ") + basename_path(path);
}

std::string Studio::save_message() const {
    switch (save_failure) {
        case BS_SAVE_DESTINATION:
            return tr("Não foi possível gravar nesse destino. Escolha outro nome ou pasta.",
                      "Could not write to this location. Choose another name or folder.",
                      "No se pudo guardar en este destino. Elige otro nombre o carpeta.");
        case BS_SAVE_NOTES:
            return tr("Revise o texto da nota antes de salvar.", "Check the note before saving.",
                      "Revisa el texto de la nota antes de guardar.");
        case BS_SAVE_DOCUMENTS:
            return tr("Confira os documentos na pasta assets do projeto.",
                      "Check the documents in the project's assets folder.",
                      "Revisa los documentos en la carpeta assets del proyecto.");
        case BS_SAVE_SIZE:
            return tr("O projeto excede 8 MiB. Reduza o conteúdo antes de salvar.",
                      "The project exceeds 8 MiB. Reduce its size before saving.",
                      "El proyecto supera los 8 MiB. Reduce el contenido antes de guardar.");
        default:
            return tr("Não foi possível preparar o projeto.", "Could not prepare the project.",
                      "No se pudo preparar el proyecto.");
    }
}

void Studio::focus_note() {
    if (note_editor && !task) {
        note_editor->take_focus();
        note_editor->show_insert_position();
    }
}

void Studio::recovery_action() {
    if (busy())
        return;
    if (notes && notes->length() > BS_TEXT_MAX_BYTES)
        focus_note();
    else if (save_failure == BS_SAVE_DESTINATION || save_failure == BS_SAVE_OK)
        save(true);
    else if (save_failure == BS_SAVE_NOTES) {
        if (note_editor)
            focus_note();
        else
            later([this] {
                go("notes");
            });
    } else
        message(tr("Detalhes da falha", "Error details", "Detalles del error"), save_detail);
}

void Studio::save(bool copy) {
    if (!project || busy() || !apply_notes())
        return;
    std::string destination = path;
    if (copy || destination.empty()) {
        const char *title =
            copy ? tr("Salvar uma cópia em um arquivo novo", "Save a copy to a new file",
                      "Guardar una copia en un archivo nuevo")
                 : tr("Salvar projeto BPCB Studio", "Save BPCB Studio project",
                      "Guardar proyecto BPCB Studio");
        destination = FilePicker::pick(title, start_folder(), "project", true, copy);
    }
    if (destination.empty()) {
        refresh_state();
        focus_note();
        return;
    }
    save_to(destination, copy);
}

void Studio::save_to(const std::string &destination, bool copy) {
    if (!project || destination.empty() || busy() || !apply_notes())
        return;
    launch(
        copy ? "save-copy" : "save", copy ? path : "",
        [this, destination](json_object *) {
            // Só o retorno do gravador muda a versão usada no próximo Ctrl+S.
            path = destination;
            saved_note = bc_str(bc_get(project, "board"), "notes");
            dirty = false;
            save_failure = BS_SAVE_OK;
            save_detail.clear();
            render();
            focus_note();
        },
        destination);
}

void Studio::refresh_state() {
    if (!project) {
        say(tr("BPCB Studio prepara os testes. O BPCB executa o pacote exportado.",
               "BPCB Studio prepares tests. BPCB runs the exported package.",
               "BPCB Studio prepara las pruebas. BPCB ejecuta el paquete exportado."));
        copy_label("BPCB Studio");
        return;
    }
    const int bytes = notes ? notes->length()
                            : static_cast<int>(strlen(bc_str(bc_get(project, "board"), "notes")));
    const int excess = bytes - BS_TEXT_MAX_BYTES;
    const bool invalid_note = excess > 0;
    const bool failed = save_failure != BS_SAVE_OK;
    const auto caption = file_caption();
    const std::string filename = basename_path(path);
    const auto title = std::string(has_draft() ? "* " : "") +
                       (filename.empty() ? tr("Sem nome", "Untitled", "Sin título") : filename) +
                       " · BPCB Studio";
    if (!label() || title != label())
        copy_label(title.c_str());
    if (file_state) {
        const std::string text =
            path.empty()
                ? caption
                : (has_draft() ? caption + "  ·  " : tr("Salvo em ", "Saved in ", "Guardado en ")) +
                      path;
        file_state->copy_label(text.c_str());
    }
    std::string tab_name = tr("Notas", "Notes", "Notas");
    if (invalid_note)
        tab_name += tr("  ·  Revisar", "  ·  Review", "  ·  Revisar");
    else if (note_dirty || saved_note != bc_str(bc_get(project, "board"), "notes"))
        tab_name += tr("  ·  Rascunho", "  ·  Draft", "  ·  Borrador");
    else if (bytes)
        tab_name += "  ●";
    if (notes_tab && tab_name != notes_tab->label())
        notes_tab->copy_label(tab_name.c_str());
    if (status) {
        status->labelcolor(failed || invalid_note ? pal.error : pal.muted);
        if (invalid_note)
            say(tr("Limite da nota: ", "Note limit: ", "Límite de la nota: ") + note_limit());
        else if (failed && !note_editor)
            say(save_message());
        else if (failed)
            say(tr("Não foi possível salvar.", "Could not save the project.",
                   "No se pudo guardar el proyecto."));
        else
            say(caption);
    }
    const char *edit = tr("Editar nota", "Edit note", "Editar nota");
    const char *copy = tr("Salvar cópia…", "Save a copy…", "Guardar copia…");
    const char *details = tr("Detalhes", "Details", "Detalles");
    const char *recover = invalid_note || save_failure == BS_SAVE_NOTES ? edit
                          : save_failure == BS_SAVE_DESTINATION         ? copy
                                                                        : details;
    if (recovery)
        recovery->copy_label(recover);
    if (note_editor && note_notice)
        refresh_note_panel(bytes, caption, invalid_note || failed ? recover : copy);
}

void Studio::refresh_note_panel(int bytes, const std::string &caption, const char *action) {
    const int excess = bytes - BS_TEXT_MAX_BYTES;
    const bool invalid_note = excess > 0;
    const bool failed = save_failure != BS_SAVE_OK;
    const std::string filename = basename_path(path);
    note_state->copy_label(caption.c_str());
    note_state->labelcolor(has_draft() ? pal.violet : pal.ink);
    const std::string hint =
        has_draft() && !filename.empty() ? tr("Última versão gravada em ", "Last saved version in ",
                                              "Última versión guardada en ") +
                                               filename
        : has_draft()
            ? tr("Use Salvar para gravar o projeto.", "Choose Save to write the project to disk.",
                 "Usa Guardar para guardar el proyecto en disco.")
            : tr("O texto está no arquivo do projeto.", "The project file contains this text.",
                 "El archivo del proyecto contiene este texto.");
    note_hint->copy_label(hint.c_str());
    std::string amount = byte_count(bytes) + " / " + note_limit() + " · UTF-8";
    note_count->copy_label(amount.c_str());
    note_count->labelcolor(invalid_note ? pal.error : pal.muted);
    const bool warning = invalid_note || failed;
    note_notice->color(warning ? pal.warning : pal.soft);
    note_notice->labelcolor(warning ? pal.error : pal.ink);
    const std::string notice =
        invalid_note ? note_excess(excess)
        : failed
            ? save_message()
            : tr("Escreva orientações para quem vai executar os testes. A nota é opcional.",
                 "Write instructions for the person running the tests. The note is optional.",
                 "Escribe instrucciones para quien realizará las pruebas. La nota es opcional.");
    note_notice->copy_label(notice.c_str());
    note_action->copy_label(action);
    note_action->primary = warning;
    note_action->redraw();
}

void Studio::notes_page() {
    const int left = 244, width = w() - left - 26;
    ui_label(left, 108, width, 40,
             tr("Notas da bancada", "Test bench notes", "Notas del banco de pruebas"), 25);
    note_state = ui_label(left, 165, width - 286, 26, "", 16);
    note_state->labelfont(FL_HELVETICA_BOLD);
    note_state->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    note_hint = ui_label(left, 194, width, 24, "", 14, pal.muted);
    note_hint->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    note_count = ui_label(w() - 312, 165, 286, 26, "", 14, pal.muted);
    note_count->labelfont(FL_COURIER);
    note_count->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
    note_notice = new NoteNotice(left, 231, width - 176, 62, "");
    note_notice->labelsize(14);
    note_notice->labelcolor(pal.ink);
    note_action = new Action(w() - 192, 241, 166, 42, "", [this] {
        recovery_action();
    });
    if (!notes) {
        notes = new Fl_Text_Buffer();
        notes->text(bc_str(bc_get(project, "board"), "notes"));
        notes->add_modify_callback(
            [](int, int inserted, int deleted, int, const char *, void *ctx) {
                if (!inserted && !deleted)
                    return;
                auto *app = static_cast<Studio *>(ctx);
                app->note_dirty = true;
                if (app->save_failure == BS_SAVE_NOTES || app->save_failure == BS_SAVE_SIZE)
                    app->save_failure = BS_SAVE_OK;
                app->refresh_state();
            },
            this);
    }
    if (note_editor) {
        body->add(note_editor);
        note_editor->resize(left, 309, width, h() - 451);
    } else {
        note_editor = new NoteEditor(left, 309, width, h() - 451);
        note_editor->buffer(notes);
        note_editor->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
        note_editor->tab_nav(1);
    }
    note_editor->box(text_frame);
    note_editor->color(pal.card);
    note_editor->textcolor(pal.ink);
    note_editor->cursor_color(pal.accent);
    note_editor->selection_color(FL_SELECTION_COLOR);
    note_editor->textfont(FL_HELVETICA);
    note_editor->textsize(16);
    ui_label(left, h() - 123, width - 204, 40,
             tr("Ctrl+S salva o projeto. Ctrl+Shift+S grava uma cópia em outro arquivo.",
                "Ctrl+S saves the project. Ctrl+Shift+S saves a copy to another file.",
                "Ctrl+S guarda el proyecto. Ctrl+Shift+S crea una copia en otro archivo."),
             13, pal.muted);
    new Action(w() - 214, h() - 127, 188, 38,
               tr("Aplicar sem salvar", "Apply without saving", "Aplicar sin guardar"), [this] {
                   if (apply_notes())
                       later([this] {
                           render();
                           focus_note();
                       });
               });
}
