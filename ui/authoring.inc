    std::vector<std::string> undo_states, redo_states;

    void checkpoint() {
        if (!project)
            return;
        std::string state = json_object_to_json_string_ext(project, JSON_C_TO_STRING_PLAIN);
        if (undo_states.empty() || undo_states.back() != state)
            undo_states.push_back(std::move(state));
        size_t bytes = 0;
        for (const auto &item : undo_states)
            bytes += item.size();
        while (undo_states.size() > 50 || (bytes > 32 * 1024 * 1024 && undo_states.size() > 1)) {
            bytes -= undo_states.front().size();
            undo_states.erase(undo_states.begin());
        }
        redo_states.clear();
    }

    void history(bool redo) {
        if (busy() || !project)
            return;
        if (!apply_notes())
            return;
        auto &from = redo ? redo_states : undo_states;
        auto &to = redo ? undo_states : redo_states;
        if (from.empty())
            return;
        bc_error e = {{0}};
        json_object *restored = bc_parse_json(from.back().c_str(), from.back().size(), &e);
        if (!restored) {
            message(tr("Histórico de edição", "Edit history", "Historial de edición"), e.text);
            return;
        }
        to.emplace_back(json_object_to_json_string_ext(project, JSON_C_TO_STRING_PLAIN));
        from.pop_back();
        release_notes();
        json_object_put(project);
        project = restored;
        dirty = true;
        note_dirty = false;
        row = -1;
        render();
    }

    void duplicate(bool test) {
        if (busy() || !project)
            return;
        std::string kind = test ? "test" : current_kind();
        int index = row;
        if (test) {
            index = -1;
            json_object *a = bc_get(project, "tests");
            for (size_t i = 0; i < json_object_array_length(a); i++)
                if (!strcmp(bc_str(json_object_array_get_idx(a, i), "id"), test_id.c_str()))
                    index = (int)i;
        }
        checkpoint();
        bc_error e = {{0}};
        int added = bs_duplicate(project, kind.c_str(), test_id.c_str(), index, &e);
        if (added < 0) {
            message(tr("Duplicar", "Duplicate", "Duplicar"), e.text);
            return;
        }
        if (test)
            test_id =
                bc_str(json_object_array_get_idx(bc_get(project, "tests"), (size_t)added), "id");
        else
            row = added;
        dirty = true;
        render();
    }

    void validation_list(json_object *issues) {
        Fl_Double_Window dialog(
            900, 540,
            tr("BPCB Studio · Pendências", "BPCB Studio · Issues", "BPCB Studio · Pendientes"));
        dialog.color(pal.bg);
        dialog.begin();
        ui_label(24, 20, 852, 56,
                 tr("Selecione uma pendência e clique em Abrir item, ou dê dois cliques na linha.",
                    "Select an issue and choose Open item, or double-click the row.",
                    "Selecciona un problema y elige Abrir elemento o haz doble clic en la fila."),
                 17);
        auto *list = new Grid(24, 92, 852, 350);
        std::vector<std::vector<std::string>> rows;
        for (size_t i = 0; i < json_object_array_length(issues); i++) {
            json_object *issue = json_object_array_get_idx(issues, i);
            std::string location = bc_str(issue, "where");
            if (!strcmp(bc_str(issue, "kind"), "step")) {
                const std::string separator = " · etapa ";
                auto at = location.find(separator);
                if (at != std::string::npos)
                    location.replace(at, separator.size(), tr(" · etapa ", " · step ", " · paso "));
            }
            // Só os nomes de seções são fixos. Um identificador escolhido pelo
            // usuário pode ter a mesma grafia de uma palavra do catálogo.
            if (!*bc_str(issue, "test") && (!bc_get(issue, "index") || bc_num(issue, "index") < 0))
                location = bs_text(location.c_str());
            rows.push_back({location, bc_str(issue, "message")});
        }
        list->data({tr("LOCAL", "LOCATION", "UBICACIÓN"),
                    tr("O QUE REVISAR", "WHAT TO CHECK", "QUÉ REVISAR")},
                   rows, {.35, .65});
        int selected = rows.empty() ? -1 : 0;
        if (selected >= 0)
            list->select_row(selected);
        bool open = false;
        list->selected = [&](int i, bool twice) {
            selected = i;
            if (twice) {
                open = true;
                dialog.hide();
            }
        };
        new Action(564, 470, 148, 38, tr("Voltar", "Back", "Volver"), [&] {
            dialog.hide();
        });
        new Action(
            728, 470, 148, 38, tr("Abrir item", "Open item", "Abrir elemento"),
            [&] {
                if (selected >= 0) {
                    open = true;
                    dialog.hide();
                }
            },
            true);
        dialog.end();
        dialog.set_modal();
        dialog.show();
        while (dialog.shown())
            Fl::wait();
        if (!open || selected < 0)
            return;
        json_object *issue = json_object_array_get_idx(issues, (size_t)selected);
        page = bc_str(issue, "page");
        test_id = bc_str(issue, "test");
        row = (int)bc_num(issue, "index");
        std::string kind = bc_str(issue, "kind");
        tab = kind == "parameter" || kind == "formula" ? kind : "step";
        render();
        if (grid && row >= 0)
            grid->select_row(row);
        if (kind == "board")
            edit_board();
        else if (kind == "test")
            edit_test(false);
        else if (row >= 0)
            edit_item(false, comparison_field(bc_str(issue, "message")));
    }

    void reuse() {
        if (busy() || !project)
            return;
        if (!apply_notes())
            return;
        std::string file = FilePicker::pick(tr("Reaproveitar teste de outro projeto",
                                               "Reuse a test from another project",
                                               "Reutilizar una prueba de otro proyecto"),
                                            start_folder(), "project");
        if (file.empty())
            return;
        launch(
            "load", "",
            [this](json_object *source) {
                auto *tests = bc_get(source, "tests");
                if (!json_object_array_length(tests)) {
                    message(tr("Projeto sem testes", "No tests in this project",
                               "Proyecto sin pruebas"),
                            tr("Escolha um projeto que contenha pelo menos um teste.",
                               "Choose a project with at least one test.",
                               "Elige un proyecto que tenga al menos una prueba."));
                    return;
                }
                Fl_Double_Window dialog(
                    720, 320,
                    tr("Reaproveitar sequência", "Reuse sequence", "Reutilizar secuencia"));
                dialog.color(pal.bg);
                dialog.begin();
                ui_label(
                    24, 22, 672, 96,
                    tr("O teste será copiado com os componentes, dispositivos e sinais da origem. "
                       "Identificadores iguais precisam ter cadastros iguais. Documentos "
                       "permanecem no projeto de origem.",
                       "Copies the test with its components, devices and signals. Matching IDs "
                       "must have identical definitions. Documents stay in the source project.",
                       "Se copiarán la prueba, sus componentes, dispositivos y señales. Los "
                       "identificadores iguales deben tener los mismos datos. Los documentos se "
                       "quedan en el proyecto de origen."),
                    15);
                auto *choice = new Selector(24, 140, 672, 40);
                choice_style(choice);
                for (size_t i = 0; i < json_object_array_length(tests); i++)
                    choice->add(bc_str(json_object_array_get_idx(tests, i), "title"));
                choice->value(0);
                bool accepted = false;
                new Action(378, 250, 150, 38, tr("Cancelar", "Cancel", "Cancelar"), [&] {
                    dialog.hide();
                });
                new Action(
                    546, 250, 150, 38, tr("Copiar teste", "Copy test", "Copiar prueba"),
                    [&] {
                        accepted = true;
                        dialog.hide();
                    },
                    true);
                dialog.end();
                dialog.set_modal();
                dialog.show();
                while (dialog.shown())
                    Fl::wait();
                if (!accepted)
                    return;
                bc_error e = {{0}};
                json_object *merged = bs_reuse_test(
                    project, source,
                    bc_str(json_object_array_get_idx(tests, (size_t)choice->value()), "id"), &e);
                if (!merged) {
                    message(tr("Reaproveitamento não concluído", "Could not reuse this test",
                               "No se pudo reutilizar la prueba"),
                            e.text);
                    return;
                }
                checkpoint();
                json_object_put(project);
                project = merged;
                dirty = true;
                page = "tests";
                auto *all = bc_get(project, "tests");
                test_id =
                    bc_str(json_object_array_get_idx(all, json_object_array_length(all) - 1), "id");
                render();
            },
            file);
    }

    std::string artifact_file(const char *title, const char *filter, const char *suggested,
                              bool save_file) {
        Fl_Native_File_Chooser chooser;
        chooser.title(title);
        chooser.filter(filter);
        chooser.type(save_file ? Fl_Native_File_Chooser::BROWSE_SAVE_FILE
                               : Fl_Native_File_Chooser::BROWSE_FILE);
        chooser.directory(start_folder().c_str());
        if (suggested)
            chooser.preset_file(suggested);
        return chooser.show() == 0 && chooser.filename() ? chooser.filename() : "";
    }

    void backup() {
        if (busy() || !project)
            return;
        if (!apply_notes())
            return;
        if (path.empty()) {
            message(tr("Salve o projeto", "Save the project", "Guarda el proyecto"),
                    tr("Salve o projeto antes de criar uma cópia com documentos.",
                       "Save the project before backing up its documents.",
                       "Guarda el proyecto antes de hacer una copia con sus documentos."));
            return;
        }
        auto file = artifact_file(
            tr("Backup do projeto e documentos", "Back up project and documents",
               "Crear copia del proyecto y los documentos"),
            tr("Backup Studio\t*.bpcbstudio", "Studio backup\t*.bpcbstudio",
               "Copia de Studio\t*.bpcbstudio"),
            tr("projeto.bpcbstudio", "project.bpcbstudio", "proyecto.bpcbstudio"), true);
        if (file.empty())
            return;
        launch("backup", file, [file](json_object *) {
            message(
                tr("Backup verificado", "Backup verified", "Copia verificada"),
                file + tr("\n\nO projeto e os documentos foram relidos e conferidos por SHA-256.",
                          "\n\nThe project and documents were read back and verified with SHA-256.",
                          "\n\nSe volvieron a leer el proyecto y los documentos para verificar su "
                          "integridad con SHA-256."));
        });
    }

    void restore() {
        if (busy())
            return;
        auto file = artifact_file(
            tr("Conferir backup do Studio", "Verify Studio backup", "Verificar copia de Studio"),
            tr("Backup Studio\t*.bpcbstudio", "Studio backup\t*.bpcbstudio",
               "Copia de Studio\t*.bpcbstudio"),
            nullptr, false);
        if (file.empty())
            return;
        launch("backup-preview", file, [this, file](json_object *preview) {
            json_object *restored = bc_get(preview, "project"), *board = bc_get(restored, "board");
            std::string text =
                std::string(bc_str(board, "pcb")) + " · " + bc_str(board, "revision") +
                tr(" · versão ", " · version ", " · versión ") + bc_str(board, "version") +
                tr("\n\nIntegridade dos arquivos confirmada.\nDiferenças em relação ao projeto "
                   "aberto:\n",
                   "\n\nFile integrity verified.\nChanges from the open project:\n",
                   "\n\nIntegridad de los archivos verificada.\nDiferencias con el proyecto "
                   "abierto:\n");
            const char *keys[] = {"components", "devices", "signals", "tests", "documents"},
                       *labels[] = {tr("Componentes", "Components", "Componentes"),
                                    tr("Dispositivos", "Devices", "Dispositivos"),
                                    tr("Sinais", "Signals", "Señales"),
                                    tr("Testes", "Tests", "Pruebas"),
                                    tr("Documentos", "Documents", "Documentos")};
            for (unsigned k = 0; k < 5; k++) {
                auto *before = bc_get(project, keys[k]), *after = bc_get(restored, keys[k]);
                text += std::string(labels[k]) + ": " +
                        std::to_string(before ? json_object_array_length(before) : 0) + " → " +
                        std::to_string(json_object_array_length(after)) +
                        (json_object_equal(before, after)
                             ? tr(" (iguais)", " (unchanged)", " (iguales)")
                             : tr(" (diferentes)", " (different)", " (diferentes)")) +
                        "\n";
            }
            text += tr("\nA cópia será restaurada em uma pasta nova. O projeto atual continuará no "
                       "seu local.",
                       "\nThe backup will be restored to a new folder. The open project will stay "
                       "where it is.",
                       "\nLa copia se restaurará en una carpeta nueva. El proyecto abierto seguirá "
                       "en su ubicación actual.");
            if (!question(tr("Prévia da restauração", "Restore preview",
                             "Vista previa de la restauración"),
                          text) ||
                !discard())
                return;
            auto chosen = artifact_file(
                tr("Nome da nova pasta restaurada", "Name the new restore folder",
                   "Nombre de la nueva carpeta de destino"),
                tr("Pasta nova\t*", "New folder\t*", "Carpeta nueva\t*"),
                tr("projeto-restaurado", "restored-project", "proyecto-restaurado"), true);
            if (chosen.empty())
                return;
            if (!project)
                project = bs_new();
            json_object_object_add(project, "restore_digest",
                                   json_object_new_string(bc_str(preview, "digest")));
            launch(
                "restore", file,
                [this, chosen](json_object *p) {
                    adopt(p, chosen + "/project.bpcb", false);
                    say(tr("Projeto restaurado em pasta nova.", "Project restored to a new folder.",
                           "Proyecto restaurado en una carpeta nueva."));
                },
                chosen);
            json_object_object_del(project, "restore_digest");
        });
    }

    void manual() {
        if (busy() || !project)
            return;
        if (!apply_notes())
            return;
        auto file = artifact_file(
            tr("Gerar manual da bancada", "Create test bench manual", "Generar manual del banco"),
            "PDF\t*.pdf", tr("manual-bancada.pdf", "bench-manual.pdf", "manual-banco.pdf"), true);
        if (file.empty())
            return;
        launch("manual", file, [file](json_object *) {
            message(tr("Manual gerado", "Manual created", "Manual generado"),
                    file + tr("\n\nInclui versão, preparação, conexões, componentes, parâmetros, "
                              "fórmulas, etapas e critérios cadastrados.",
                              "\n\nIncludes the version, setup, wiring, components, parameters, "
                              "formulas, steps and criteria.",
                              "\n\nIncluye versión, preparación, conexiones, componentes, "
                              "parámetros, fórmulas, pasos y criterios registrados."));
        });
    }

    void tools_page() {
        ui_label(240, 110, w() - 264, 42,
                 tr("Ferramentas do projeto", "Project tools", "Herramientas del proyecto"), 27);
        ui_label(
            240, 166, w() - 264, 56,
            tr("Reaproveite procedimentos, gere a documentação e preserve uma cópia completa do "
               "projeto.",
               "Reuse procedures, create documentation and keep a complete copy of the project.",
               "Reutiliza procedimientos, genera documentación y guarda una copia completa del "
               "proyecto."),
            15, pal.muted);
        new Action(240, 244, 270, 40, tr("Reaproveitar teste", "Reuse a test", "Reutilizar prueba"),
                   [this] {
                       reuse();
                   });
        new Action(530, 244, 270, 40, tr("Manual em PDF", "PDF manual", "Manual en PDF"), [this] {
            manual();
        });
        new Action(
            240, 308, 270, 40,
            tr("Criar backup verificado", "Create verified backup", "Crear copia verificada"),
            [this] {
                backup();
            });
        new Action(530, 308, 270, 40,
                   tr("Conferir e restaurar backup", "Check and restore backup",
                      "Verificar y restaurar copia"),
                   [this] {
                       restore();
                   });
        new Action(240, 372, 270, 40,
                   tr("Configurar roteiro da sessão", "Set up the session", "Configurar la sesión"),
                   [this] {
                       edit_board();
                   });
        ui_label(240, 444, w() - 280, 116,
                 tr("Desfazer com Ctrl+Z e refazer com Ctrl+Y.\nCrie uma cópia editável com "
                    "Ctrl+Shift+S.\nUm backup .bpcbstudio inclui o projeto e os documentos.\nA "
                    "sessão exportada requer BPCB 0.11 ou mais recente.",
                    "Undo with Ctrl+Z and redo with Ctrl+Y.\nCreate an editable copy with "
                    "Ctrl+Shift+S.\nA .bpcbstudio backup includes the project and its "
                    "documents.\nThe exported session requires BPCB 0.11 or later.",
                    "Usa Ctrl+Z para deshacer y Ctrl+Y para rehacer.\nCrea una copia editable con "
                    "Ctrl+Shift+S.\nUna copia .bpcbstudio contiene el proyecto y sus "
                    "documentos.\nLa sesión exportada requiere BPCB 0.11 o posterior."),
                 15, pal.muted);
    }
