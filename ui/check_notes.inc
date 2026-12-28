static void wait_for_save(Studio &app) {
    for (int attempt = 0; attempt < 500 && app.task; ++attempt)
        tick(.01);
    require(!app.task, "save operation did not finish");
    tick();
}

static void check_selection(Studio &app, const std::string &expected) {
    int start = 0, end = 0;
    require(app.notes && app.notes->selection_position(&start, &end), "note selection lost");
    require(start == 31998 && end == (int)expected.size(), "selection bytes changed");
    require(app.note_editor->insert_position() == end, "caret moved");
    char *text = app.notes->text();
    bool matches = text && expected == text;
    free(text);
    require(matches, "UTF-8 note changed");
}

static void check_notes(Studio &app, const std::string &output) {
    char directory[4096];
    bc_error error = {{0}};
    require(bs_temp_dir(directory, "edit", &error) == 0, "temporary directory");
    try {
        std::string original = std::string(directory) + "/original.bpcb";
        std::string copy = std::string(directory) + "/outra/copia.bpcb";
        json_object *project = bs_example();
        int saved = bs_save(original.c_str(), project, &error);
        app.adopt(project, original, false);
        json_object_put(project);
        require(saved == 0, "save original");
        char before[65], after[65];
        require(bc_sha_file(original.c_str(), before, &error) == 0, "original hash");
        capture(&app, output + "/overview.png");
        app.go("notes");
        app.focus_note();
        capture(&app, output + "/notas.png");
        app.notes->text("");
        require(app.has_draft() && strstr(app.note_count->label(), "0 / 32.000"), "empty draft");
        const std::string valid = std::string(31998, 'a') + "á";
        const std::string decomposed = std::string(31998, 'a') + "a\xCC\x81";
        app.notes->text((valid + "!!").c_str());
        require(strstr(app.note_notice->label(), "2 bytes."), "plural byte count");
        for (const auto &draft : {valid + "!", decomposed}) {
            app.notes->text(draft.c_str());
            app.notes->select(31998, 32001);
            app.note_editor->insert_position(32001);
            app.note_editor->show_insert_position();
            tick();
            click(&app, app.save_button->x() + 30, app.save_button->y() + 12);
            require(!app.task && app.note_dirty && app.has_draft(), "save accepted invalid note");
            require(strstr(app.note_notice->label(), "1 byte.") != nullptr, "show exact excess");
            check_selection(app, draft);
            capture(&app, output + "/recusa.png");
            click(&app, app.note_action->x() + 30, app.note_action->y() + 14);
            require(Fl::focus() == app.note_editor, "edit action must restore focus");
            check_selection(app, draft);
            app.save_to(copy, true);
            require(!app.task && access(copy.c_str(), F_OK) < 0, "invalid copy");
            // Uma escrita real no local original também seria indevida antes da correção.
            require(bc_sha_file(original.c_str(), after, &error) == 0 && !strcmp(before, after),
                    "invalid draft changed the original");
        }
        const char *languages[] = {"pt", "en", "es"};
        const char *themes[] = {"light", "dark", "contrast"};
        const char *controls[] = {"Editar nota", "Edit note", "Editar nota"};
        for (int locale = 0; locale < 3; ++locale) {
            for (int theme = 0; theme < 3; ++theme) {
                app.change_preferences(locale, theme);
                app.resize(app.x(), app.y(), 1020, 700);
                tick();
                check_selection(app, decomposed);
                require(Fl::focus() == app.note_editor, "focus after resize");
                require(!strcmp(app.note_action->label(), controls[locale]), "localized action");
                require(strstr(app.note_notice->label(), "1 byte"), "localized byte count");
                capture(&app, output + "/note-" + languages[locale] + "-" + themes[theme] + ".png");
                app.resize(app.x(), app.y(), 1280, 820);
                tick();
                check_selection(app, decomposed);
            }
        }
        app.change_preferences(0, 1);
        capture(&app, output + "/tema.png");
        app.change_preferences(0, 0);
        app.notes->text(valid.c_str());
        app.notes->select(31998, 32000);
        app.note_editor->insert_position(32000);
        // Um arquivo regular como diretório produz a mesma recusa mesmo sob root.
        app.save_to(original + "/invalido.bpcb", false);
        wait_for_save(app);
        require(app.save_failure == BS_SAVE_DESTINATION && app.has_draft() &&
                    app.path == original && strstr(app.notes_tab->label(), "Rascunho") &&
                    !strcmp(app.note_action->label(), "Salvar cópia…"),
                "show recovery only after destination failure");
        check_selection(app, valid);
        capture(&app, output + "/destino.png");
        app.save_to(original, true);
        wait_for_save(app);
        require(app.save_failure == BS_SAVE_DESTINATION && app.has_draft(),
                "copy must not replace original");
        check_selection(app, valid);
        app.change_preferences(1, 1);
        require(!strcmp(app.note_action->label(), "Save a copy…"), "localize recovery");
        app.save_to(copy, true);
        wait_for_save(app);
        require(!app.has_draft() && app.path == copy && app.save_failure == BS_SAVE_OK &&
                    strstr(app.note_state->label(), "Saved in copia.bpcb"),
                "copy becomes active after success");
        check_selection(app, valid);
        capture(&app, output + "/saved.png");
        json_object *reopened = bs_load(copy.c_str(), &error);
        bool matches = reopened && valid == bc_str(bc_get(reopened, "board"), "notes");
        json_object_put(reopened);
        require(matches, "reopen copy with exact bytes");
        require(bc_sha_file(original.c_str(), after, &error) == 0 && !strcmp(before, after),
                "copy modified original");
        app.change_preferences(0, 0);
        app.go("components");
        app.row = 0;
        app.grid->select_row(0);
        app.change_preferences(2, 1);
        require(app.grid->row_selected(0), "keep selected row after language and theme switch");
        app.change_preferences(0, 0);
        puts("PASS: 32000/32001 UTF-8, selection, cursor, resize, 3 languages x 3 themes, "
             "write refusal, protected original and recovery copy.");
    } catch (...) {
        bs_remove_temp(directory);
        throw;
    }
    bs_remove_temp(directory);
}
