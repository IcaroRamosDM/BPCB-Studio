// O seletor real passa pelo callback assíncrono. O teste não grava preferências no perfil do
// usuário.
static void check_language(Studio &app, const std::string &output) {
    const char *titles[] = {"Resistência por divisor", "Resistor divider",
                            "Resistencia por divisor"};
    const char *actions[] = {"Receber uma medição externa", "Enter an external measurement",
                             "Recibir una medición externa"};
    const char *headers[] = {"Tipo de componente", "Component type", "Tipo de componente"};
    const char *errors[] = {"use letras", "use unaccented", "usa letras"};
    const char *frames[] = {"Quadro válido", "Valid frame", "Trama válida"};
    const char *faults[] = {"Comprimento do quadro divergente", "Frame length mismatch",
                            "La longitud de la trama no coincide"};
    const char *pauses[] = {"Pausado antes de", "Paused before", "En pausa antes de"};
    const char *finished[] = {"Operação concluída.", "Operation completed.",
                              "Operación completada."};
    for (int locale = 0; locale < 3; ++locale) {
        app.locale_choice->value(locale);
        app.locale_choice->do_callback();
        tick();
        require(bs_current_language() == locale, "selector did not update the language");
        const std::string prefix = output + "/" + bs_language_tag();
        std::unique_ptr<json_object, decltype(&json_object_put)> example(bs_example(),
                                                                         json_object_put);
        auto *test = bs_find(bc_get(example.get(), "tests"), "divisor");
        require(test && !strcmp(bc_str(test, "title"), titles[locale]), "localized example title");
        const std::string note = "Não traduzir • guardar • keep · Testes";
        json_object_object_add(bc_get(example.get(), "board"), "notes",
                               json_object_new_string(note.c_str()));
        app.adopt(example.get(), "", false);
        app.go("tests");
        require(app.grid && app.grid->items.size() == 4 && app.grid->items[1][1] == actions[locale],
                "translated action, stable step ID");
        capture(&app, prefix + "-tests.png");
        {
            Form form("component", app.project, nullptr, bs_kind_label("component"));
            form.show();
            tick();
            bool identified = false;
            for (auto &field : form.fields) {
                if (field.key == "kind")
                    identified = !strcmp(field.caption->label(), headers[locale]);
                if (field.key == "ref")
                    field.input->value("I D");
            }
            require(identified, "component field not translated");
            form.accept();
            require(!form.result && form.shown() && strstr(form.error->label(), errors[locale]),
                    "localized error must preserve invalid draft");
            capture(&form, prefix + "-invalid.png");
            form.hide();
        }
        {
            WorkbenchFrameEditor frame(nullptr);
            frame.show();
            tick();
            frame.decode();
            int found = 0;
            require(frame.buffer.search_forward(0, frames[locale], &found) != 0,
                    "decoded UART preview not translated");
            capture(&frame, prefix + "-frame.png");
            frame.preview_bytes->value("AA");
            frame.decode();
            require(frame.buffer.search_forward(0, faults[locale], &found) != 0,
                    "invalid UART frame error not translated");
            frame.hide();
        }
        char root[4096];
        bc_error error = {{0}};
        require(bs_temp_dir(root, "language", &error) == 0, "language temp directory");
        std::unique_ptr<char, decltype(&bs_remove_temp)> directory(root, bs_remove_temp);
        const std::string file = std::string(root) + "/example.bpcb";
        const std::string package = std::string(root) + "/example.bancada";
        require(bs_save(file.c_str(), example.get(), &error) == 0, error.text);
        require(bs_export(example.get(), file.c_str(), app.worker.c_str(), package.c_str(), 1,
                          &error) == 0,
                error.text);
        require(bc_install(root, package.c_str(), nullptr, &error) == 0, error.text);
        {
            Simulation sim(root, "exemplo_divisor", "divisor", true, bc_get(test, "steps"));
            directory.release();
            sim.show();
            for (int attempt = 0; attempt < 500 && !sim.debug_pending; ++attempt)
                tick(.01);
            require(sim.debug_pending && strstr(sim.debug_state->label(), pauses[locale]),
                    "missing translated debugger pause");
            capture(&sim, prefix + "-debug.png");
            sim.debug_release(true);
            for (int attempt = 0; attempt < 1000 && sim.job; ++attempt) {
                tick(.01);
                if (sim.prompt)
                    sim.answer();
            }
            require(!sim.job && sim.rows.size() == 1 &&
                        sim.rows[0][1].find("1000") != std::string::npos,
                    "resistor divider result changed");
            require(!strcmp(sim.state->label(), finished[locale]), "untranslated final state");
            sim.debug_tabs->value(sim.debug_results_page);
            capture(&sim, prefix + "-result.png");
            sim.hide();
        }
        app.change_preferences((locale + 1) % 3, 0);
        require(note == bc_str(bc_get(app.project, "board"), "notes") &&
                    !strcmp(bc_str(test, "title"), titles[locale]) &&
                    app.grid->items[1][1] == actions[(locale + 1) % 3],
                "language switch changed user data or left a stale action");
    }
    app.change_preferences(0, 0);
    puts("PASS: pt-BR/en/es selector, forms, errors, frame preview, debugger, result and user "
         "text.");
}
