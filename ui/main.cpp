#include "studio.h"
#include <FL/Fl.H>
#include <FL/platform.H>
#ifndef _WIN32
#include <X11/Xutil.h>
#include <spawn.h>
#include <sys/wait.h>
#endif
#include <cairo.h>
#include <glib.h>
#include <chrono>
#include <stdexcept>
#include <csignal>
#ifndef _WIN32
extern char **environ;
#endif
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Check_Browser.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Text_Editor.H>
#include <FL/Fl_Table_Row.H>
#include <FL/Fl_Tooltip.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <fontconfig/fontconfig.h>
#ifdef BS_XFT_SESSION
#include "font_session.h"
#endif
#include <algorithm>
#include <charconv>
#include <functional>
#include <vector>
#include <map>
#include <string>
#include <memory>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <unistd.h>
#include <clocale>

#include "language.h"
#include "frame_editor.h"
#include "platform.inc"
#include "widgets.inc"
#include "picker.inc"
#include "form.inc"
#include "chart.inc"
#include "simulation.inc"
#include "document.inc"

struct Studio : Fl_Double_Window {
    json_object *project = nullptr;
    std::string path, worker, page = "overview", test_id, tab = "step";
    bool dirty = false, note_dirty = false;
    Fl_Group *header = nullptr, *sidebar = nullptr, *body = nullptr, *footer = nullptr;
    Fl_Box *status = nullptr;
    Grid *grid = nullptr;
    Fl_Text_Buffer *notes = nullptr;
    Fl_Text_Editor *note_editor = nullptr;
    Fl_Choice *test_choice = nullptr, *locale_choice = nullptr, *theme_choice = nullptr;
    Fl_Box *note_state = nullptr, *note_hint = nullptr, *note_count = nullptr;
    Fl_Box *note_notice = nullptr, *file_state = nullptr;
    Action *notes_tab = nullptr, *note_action = nullptr, *recovery = nullptr;
    Action *save_button = nullptr, *about_button = nullptr;
    bs_save_status save_failure = BS_SAVE_OK;
    bool testing = false;
    std::string save_detail, saved_note;

    void build_header();
    void build_sidebar();
    void build_footer();
    void welcome();
    void overview();
    void notes_page();
    void refresh_state();
    void refresh_note_panel(int bytes, const std::string &caption, const char *action);
    void focus_note();
    void change_preferences(int locale, int theme);
    void about();
    void save(bool copy = false);
    void save_to(const std::string &destination, bool copy);
    bool has_draft() const;
    std::string save_message() const;
    std::string file_caption() const;
    void recovery_action();
    bs_task *task = nullptr;
    std::function<void(json_object *)> task_callback;
    std::string operation;
    int row = -1;
#include "authoring.inc"
    unsigned draws = 0;

    void draw() override {
        draws++;
        Fl_Double_Window::draw();
    }

    explicit Studio(bool checking = false)
        : Fl_Double_Window(1280, 820, "BPCB Studio"), testing(checking) {
        xclass("bpcb-studio");
        colors();
        color(pal.bg);
        size_range(1020, 700);
        char executable[4096];
        if (bs_worker_path(executable, nullptr) == 0)
            worker = executable;
        callback(
            [](Fl_Widget *, void *p) {
                ((Studio *)p)->close_requested();
            },
            this);
        render();
    }

    ~Studio() {
        if (task) {
            unwatch_work(task, bs_task_fd(task));
            bs_task_free(task);
        }
        release_notes();
        json_object_put(project);
    }

    void say(const std::string &s) {
        if (status)
            status->copy_label(s.c_str());
    }

    int handle(int event) override {
        if ((event == FL_KEYDOWN || event == FL_SHORTCUT) && Fl::event_state(FL_CTRL) &&
            Fl::event_key() == 's') {
            if (!busy())
                save(Fl::event_state(FL_SHIFT) != 0);
            return 1;
        }
        return Fl_Double_Window::handle(event);
    }

    bool busy() {
        if (task) {
            say(tr("Aguarde a operação em andamento.", "Wait for the operation to finish.",
                   "Espera a que termine la operación."));
            return true;
        }
        return false;
    }

    void release_notes() {
        if (note_editor)
            note_editor->buffer(nullptr);
        delete notes;
        notes = nullptr;
        note_editor = nullptr;
    }

    bool apply_notes() {
        if (!note_dirty)
            return true;
        if (!notes || !project)
            return false;
        if (notes->length() > BS_TEXT_MAX_BYTES) {
            refresh_state();
            focus_note();
            return false;
        }
        char *text = notes->text();
        json_object *board = bc_clone(bc_get(project, "board"));
        json_object *value = text ? json_object_new_string(text) : nullptr;
        free(text);
        if (!board || !value || json_object_object_add(board, "notes", value) < 0) {
            json_object_put(value);
            json_object_put(board);
            say(tr("Não foi possível aplicar a nota.", "Could not apply the note.",
                   "No se pudo aplicar la nota."));
            focus_note();
            return false;
        }
        bc_error error = {{0}};
        json_object *normalized = nullptr;
        int result = bs_form("board", board, &normalized, &error);
        json_object_put(board);
        if (result < 0) {
            say(error.text);
            focus_note();
            return false;
        }
        // O histórico só avança quando todo o rascunho é aceito.
        checkpoint();
        json_object_object_add(project, "board", normalized);
        dirty = true;
        note_dirty = false;
        refresh_state();
        return true;
    }

    bool discard() {
        if (!has_draft())
            return true;
        bool discard_now = question(
            tr("Descartar o rascunho?", "Discard this draft?", "¿Descartar el borrador?"),
            tr("As alterações estão apenas nesta janela. Volte à edição para salvar o projeto. "
               "Se descartar, as alterações serão perdidas.",
               "Your changes are only in this window. Return to the editor to save the project. "
               "Discarding will delete these changes.",
               "Los cambios solo están en esta ventana. Vuelve al editor para guardar el proyecto. "
               "Si los descartas, perderás los cambios."),
            tr("Voltar à edição", "Keep editing", "Volver al editor"),
            tr("Descartar", "Discard", "Descartar"));
        if (!discard_now)
            focus_note();
        return discard_now;
    }

    void close_requested() {
        if (busy())
            return;
        if (discard())
            hide();
    }

    std::string start_folder() {
        return path.empty() ? home_folder() : parent_path(path);
    }

    void go(const std::string &p) {
        if (busy())
            return;
        if (!apply_notes())
            return;
        page = p;
        row = -1;
        render();
        if (note_editor)
            focus_note();
    }

    void later(std::function<void()> f) {
        auto *fn = new std::function<void()>(std::move(f));
        Fl::add_timeout(
            0,
            [](void *p) {
                std::unique_ptr<std::function<void()>> cb((std::function<void()> *)p);
                (*cb)();
            },
            fn);
    }

    void launch(const std::string &op, const std::string &arg,
                std::function<void(json_object *)> done, const std::string &custom_path = "") {
        if (busy())
            return;
        operation = op;
        task_callback = std::move(done);
        task =
            bs_task_start(op.c_str(), project, (custom_path.empty() ? path : custom_path).c_str(),
                          arg.c_str(), worker.c_str());
        if (!task) {
            task_callback = {};
            message(tr("Operação não iniciada", "Operation not started", "Operación no iniciada"),
                    tr("Não foi possível criar a tarefa.", "Could not start the task.",
                       "No se pudo iniciar la tarea."));
            return;
        }
        header->deactivate();
        sidebar->deactivate();
        body->deactivate();
        footer->deactivate();
        say(tr("Processando…", "Working…", "Procesando…"));
        watch_work(
            task, bs_task_fd(task),
            [](int, void *ctx) {
                ((Studio *)ctx)->task_done();
            },
            this);
    }

    void task_done() {
        if (!task || !bs_task_done(task))
            return;
        unwatch_work(task, bs_task_fd(task));
        bc_error e = {{0}};
        json_object *r = bs_task_result(task, &e);
        auto result = bs_task_save_status(task);
        bs_task_free(task);
        task = nullptr;
        header->activate();
        sidebar->activate();
        body->activate();
        footer->activate();
        auto done = std::move(task_callback);
        task_callback = {};
        if (!r && (operation == "save" || operation == "save-copy")) {
            save_failure = result == BS_SAVE_OK ? BS_SAVE_CONTENT : result;
            save_detail = e.text;
            render();
            focus_note();
        } else if (!r) {
            say(tr("Operação não concluída.", "Operation failed.", "La operación falló."));
            message(tr("Confira estas informações", "Review the details", "Revisa estos datos"),
                    e.text);
        } else {
            say(tr("Operação concluída.", "Done.", "Operación completada."));
            if (done)
                done(r);
        }
        json_object_put(r);
    }

    void adopt(json_object *p, const std::string &file, bool changed) {
        undo_states.clear();
        redo_states.clear();
        release_notes();
        json_object_put(project);
        project = json_object_get(p);
        path = file;
        saved_note = file.empty() ? "" : bc_str(bc_get(project, "board"), "notes");
        save_failure = BS_SAVE_OK;
        save_detail.clear();
        dirty = changed;
        note_dirty = false;
        page = "overview";
        row = -1;
        test_id = "";
        tab = "step";
        render();
    }

    void new_project(bool example = false) {
        if (busy() || !discard())
            return;
        json_object *p = example ? bs_example() : bs_new();
        if (!example) {
            json_object *b = Form::edit("board", p, bc_get(p, "board"),
                                        tr("Qual placa será testada?", "Which board will you test?",
                                           "¿Qué placa vas a probar?"));
            if (!b) {
                json_object_put(p);
                return;
            }
            bc_error e = {{0}};
            bs_put(p, "board", "", -1, b, &e);
            json_object_put(b);
        }
        adopt(p, "", true);
        json_object_put(p);
        if (!example)
            save();
    }

    void open() {
        if (busy() || !discard())
            return;
        std::string f = FilePicker::pick(tr("Abrir projeto BPCB Studio", "Open BPCB Studio project",
                                            "Abrir proyecto BPCB Studio"),
                                         start_folder(), "project");
        if (f.empty())
            return;
        launch(
            "load", "",
            [this, f](json_object *r) {
                adopt(r, f, false);
            },
            f);
    }

    void import_package() {
        if (busy() || !discard())
            return;
        std::string package =
            FilePicker::pick(tr("Importar bancada editável", "Import editable test bench",
                                "Importar banco de pruebas editable"),
                             start_folder(), "package");
        if (package.empty())
            return;
        std::string destination = FilePicker::pick(
            tr("Salvar projeto importado", "Save imported project", "Guardar proyecto importado"),
            start_folder(), "project", true);
        if (destination.empty())
            return;
        launch(
            "import", package,
            [this, destination](json_object *r) {
                adopt(r, destination, false);
            },
            destination);
    }

    void validate() {
        if (!project || busy())
            return;
        if (!apply_notes())
            return;
        launch("validate", "", [this](json_object *r) {
            if (!json_object_array_length(r)) {
                message(
                    tr("Projeto válido", "Valid project", "Proyecto válido"),
                    tr("As referências, os limites e as etapas estão consistentes.\n\n"
                       "A validação do projeto não substitui a validação elétrica da placa. "
                       "Use Simular teste para revisar as instruções e as respostas esperadas.",
                       "References, limits and steps are consistent.\n\n"
                       "The project check does not verify the electrical behavior of your board. "
                       "Use Simulate test to review the instructions and expected responses.",
                       "Las referencias, los límites y los pasos son coherentes.\n\n"
                       "La validación del proyecto no sustituye la comprobación eléctrica de la "
                       "placa. "
                       "Usa Simular prueba para revisar las instrucciones y respuestas "
                       "previstas."));
                return;
            }
            validation_list(r);
        });
    }

    bool ready() {
        if (!project)
            return false;
        if (!apply_notes())
            return false;
        if (path.empty()) {
            message(
                tr("Salve o projeto", "Save the project", "Guarda el proyecto"),
                tr("Clique em Salvar e escolha um nome para o projeto .bpcb "
                   "antes de exportar ou simular.",
                   "Choose Save and name the .bpcb project before exporting or simulating.",
                   "Elige Guardar y da un nombre al proyecto .bpcb antes de exportar o simular."));
            return false;
        }
        bc_error e = {{0}};
        if (bs_check(project, &e) < 0) {
            validate();
            return false;
        }
        return true;
    }

    void export_package() {
        if (busy() || !ready())
            return;
        std::string f =
            FilePicker::pick(tr("Exportar para o BPCB", "Export to BPCB", "Exportar a BPCB"),
                             start_folder(), "package", true);
        if (f.empty())
            return;
        launch("export", f, [f](json_object *) {
            message(
                tr("Bancada exportada", "Test bench exported", "Banco exportado"),
                f +
                    tr("\n\nO pacote inclui as etapas, o executor em C, os valores dos componentes "
                       "e os documentos.\n\nNo BPCB, use Instalar bancada e selecione este "
                       "arquivo. Plataforma de execução: ",
                       "\n\nThis package includes the steps, the C runner, the component values "
                       "and the documents.\n\nIn BPCB, select Install test bench and choose this "
                       "file. Target platform: ",
                       "\n\nEl paquete incluye los pasos, el ejecutor en C, los valores de los "
                       "componentes y los documentos.\n\nEn BPCB, elige Instalar banco y "
                       "selecciona este archivo. Plataforma de ejecución: ") +
                    BS_PLATFORM_LABEL +
                    tr(". Para outro sistema, abra o .bpcb nesse sistema e exporte novamente.",
                       ". For another system, open the .bpcb file there and export it again.",
                       ". Para otro sistema, abre el .bpcb en ese sistema y vuelve a exportarlo."));
        });
    }

    void simulate(bool debug = false) {
        if (busy() || !ready())
            return;
        json_object *tests = bc_get(project, "tests");
        if (test_id.empty() && json_object_array_length(tests))
            test_id = bc_str(json_object_array_get_idx(tests, 0), "id");
        std::string selected = test_id;
        if (!bs_find(tests, selected.c_str())) {
            message(tr("Selecione um teste", "Select a test", "Elige una prueba"),
                    tr("Abra Testes e etapas e selecione o teste que deseja simular.",
                       "Open Tests and steps and select the test to simulate.",
                       "Abre Pruebas y pasos y elige la prueba que quieres simular."));
            return;
        }
        launch("simulate", "", [this, selected, debug](json_object *r) {
            Simulation s(bc_str(r, "root"), bc_str(bc_get(project, "board"), "id"), selected, debug,
                         bc_get(bs_find(bc_get(project, "tests"), selected.c_str()), "steps"));
            s.show();
            while (s.shown())
                Fl::wait();
            say(tr("Simulação encerrada. Nenhuma operação física foi executada.",
                   "Simulation ended. No hardware was used.",
                   "Simulación finalizada. No se utilizó equipo físico."));
        });
    }

    std::string current_kind() {
        if (page == "components")
            return "component";
        if (page == "devices")
            return "device";
        if (page == "signals")
            return "signal";
        if (page == "documents")
            return "document";
        return tab;
    }

    json_object *current_rows() {
        return bs_rows(project, current_kind().c_str(), test_id.c_str());
    }

    json_object *selected_item() {
        auto *a = current_rows();
        return a && row >= 0 && (size_t)row < json_object_array_length(a)
                   ? json_object_array_get_idx(a, (size_t)row)
                   : nullptr;
    }

    json_object *draft(const std::string &kind) {
        json_object *v = bs_defaults(kind.c_str());
        const char *key = kind == "component" ? "ref" : "id";
        if (kind != "document" && kind != "board") {
            json_object *a = bs_rows(project, kind.c_str(), test_id.c_str());
            unsigned i = 1;
            std::string id;
            do {
                id = (kind == "component"   ? "R"
                      : kind == "test"      ? "teste"
                      : kind == "step"      ? "etapa"
                      : kind == "signal"    ? "sinal"
                      : kind == "device"    ? "dispositivo"
                      : kind == "parameter" ? "parametro"
                                            : "previsao") +
                     std::to_string(i++);
            } while (bs_find(a, id.c_str()));
            json_object_object_add(v, key, json_object_new_string(id.c_str()));
        }
        return v;
    }

    void edit_item(bool add, const std::string &focus_field = "") {
        if (busy())
            return;
        std::string kind = current_kind();
        json_object *old = add ? nullptr : selected_item();
        if (!add && !old)
            return;
        if (kind == "document") {
            if (add) {
                add_document();
                return;
            }
            json_object *d = bc_clone(old);
            json_object_object_add(
                d, "source",
                json_object_new_string((parent_path(path) + "/" + bc_str(old, "file")).c_str()));
            json_object *v = Form::edit(
                "document", project, d,
                tr("Descrição do documento", "Document description", "Descripción del documento"));
            json_object_put(d);
            if (v) {
                checkpoint();
                json_object_object_add(old, "title", json_object_new_string(bc_str(v, "title")));
                json_object_object_add(old, "role", json_object_new_string(bc_str(v, "role")));
                json_object_put(v);
                dirty = true;
                render();
            }
            return;
        }
        json_object *d = add ? draft(kind) : json_object_get(old);
        json_object *test = bs_find(bc_get(project, "tests"), test_id.c_str());
        if (test)
            json_object_object_add(project, "editing_test", json_object_get(test));
        const auto title = !focus_field.empty()
                               ? tr("Editar comparação", "Edit comparison", "Editar comparación")
                               : std::string(add ? tr("Adicionar · ", "Add · ", "Añadir · ")
                                                 : tr("Editar · ", "Edit · ", "Editar · ")) +
                                     bs_kind_label(kind.c_str());
        json_object *v = Form::edit(kind, project, d, title, focus_field);
        json_object_object_del(project, "editing_test");
        json_object_put(d);
        if (!v)
            return;
        checkpoint();
        bc_error e = {{0}};
        if (bs_put(project, kind.c_str(), test_id.c_str(), add ? -1 : row, v, &e) < 0)
            message(tr("Revisar item", "Review item", "Revisar elemento"), e.text);
        else {
            dirty = true;
            row = -1;
            render();
        }
        json_object_put(v);
    }

    void remove_item() {
        if (busy() || !selected_item())
            return;
        if (!question(tr("Remover item?", "Remove item?", "¿Eliminar el elemento?"),
                      tr("O item será retirado do projeto. As referências a ele serão verificadas "
                         "quando você clicar em Validar.",
                         "This removes the item from the project. Choose Validate to check "
                         "references to it.",
                         "Se eliminará el elemento del proyecto. Pulsa Validar para comprobar sus "
                         "referencias.")))
            return;
        checkpoint();
        bc_error e = {{0}};
        if (bs_delete(project, current_kind().c_str(), test_id.c_str(), row, &e) < 0)
            message(tr("Não foi possível remover", "Could not remove item",
                       "No se pudo eliminar el elemento"),
                    e.text);
        else {
            dirty = true;
            row = -1;
            render();
        }
    }

    void move_item(int dir) {
        if (busy() || row < 0 || (dir != -1 && dir != 1))
            return;
        auto *rows = current_rows();
        const size_t count = rows ? json_object_array_length(rows) : 0;
        if ((size_t)row >= count || (dir < 0 ? row == 0 : (size_t)row + 1 >= count))
            return;
        checkpoint();
        if (bs_move(rows, row, dir) == 0) {
            row += dir;
            dirty = true;
            render();
            grid->select_row(row);
        }
    }

    void edit_board() {
        json_object *v =
            Form::edit("board", project, bc_get(project, "board"),
                       tr("Identificação e preparação da placa", "Board details and setup",
                          "Datos y preparación de la placa"));
        if (!v)
            return;
        checkpoint();
        bc_error e = {{0}};
        if (bs_put(project, "board", "", -1, v, &e) < 0)
            message(tr("Revisar placa", "Review board", "Revisar placa"), e.text);
        else {
            dirty = true;
            render();
        }
        json_object_put(v);
    }

    void edit_test(bool add) {
        json_object *old = bs_find(bc_get(project, "tests"), test_id.c_str());
        if (!old && !add)
            return;
        json_object *d = add ? draft("test") : json_object_get(old);
        if (old)
            json_object_object_add(project, "editing_test", json_object_get(old));
        json_object *v = Form::edit(
            "test", project, d,
            add ? tr("Que teste deseja criar?", "Which test do you want to create?",
                     "¿Qué prueba quieres crear?")
                : tr("Configuração do teste", "Test settings", "Configuración de la prueba"));
        json_object_object_del(project, "editing_test");
        json_object_put(d);
        if (!v)
            return;
        int idx = -1;
        json_object *a = bc_get(project, "tests");
        for (size_t i = 0; i < json_object_array_length(a); i++)
            if (json_object_array_get_idx(a, i) == old)
                idx = (int)i;
        checkpoint();
        bc_error e = {{0}};
        if (bs_put(project, "test", "", add ? -1 : idx, v, &e) < 0)
            message(tr("Revisar teste", "Review test", "Revisar prueba"), e.text);
        else {
            test_id = bc_str(v, "id");
            dirty = true;
            row = -1;
            render();
        }
        json_object_put(v);
    }

    void remove_test() {
        auto *a = bc_get(project, "tests");
        int idx = -1;
        for (size_t i = 0; i < json_object_array_length(a); i++)
            if (!strcmp(bc_str(json_object_array_get_idx(a, i), "id"), test_id.c_str()))
                idx = (int)i;
        if (idx < 0 || !question(tr("Remover teste?", "Remove test?", "¿Eliminar prueba?"),
                                 tr("O teste e suas etapas serão removidos do projeto.",
                                    "The test and its steps will be removed from the project.",
                                    "Se eliminarán la prueba y sus pasos del proyecto.")))
            return;
        checkpoint();
        bc_error e = {{0}};
        if (bs_delete(project, "test", "", idx, &e) == 0) {
            test_id = "";
            dirty = true;
            render();
        }
    }

    void add_document() {
        if (path.empty()) {
            message(tr("Salve o projeto", "Save the project", "Guarda el proyecto"),
                    tr("Salve primeiro. Os documentos serão copiados para assets/ na mesma pasta "
                       "do projeto.",
                       "Save first. Documents will be copied to assets/ in the project folder.",
                       "Guarda primero. Los documentos se copiarán en assets/ dentro de la carpeta "
                       "del proyecto."));
            return;
        }
        std::string source =
            FilePicker::pick(tr("Adicionar esquemático ou PCB Print", "Add schematic or PCB print",
                                "Añadir esquema o impresión de la placa"),
                             start_folder(), "document");
        if (source.empty())
            return;
        json_object *d = bs_defaults("document");
        json_object_object_add(d, "source", json_object_new_string(source.c_str()));
        json_object_object_add(d, "title", json_object_new_string(basename_path(source).c_str()));
        json_object *v = Form::edit(
            "document", project, d,
            tr("Descreva o documento", "Describe the document", "Describe el documento"));
        json_object_put(d);
        if (!v)
            return;
        json_object_object_add(project, "pending_document", json_object_get(v));
        std::string file = bc_str(v, "source");
        json_object_put(v);
        launch("document", file, [this](json_object *r) {
            checkpoint();
            json_object_put(project);
            project = json_object_get(r);
            dirty = true;
            render();
        });
        json_object_object_del(project, "pending_document");
    }

    void view_document() {
        json_object *d = selected_item();
        if (!d || current_kind() != "document")
            return;
        std::string file = parent_path(path) + "/" + bc_str(d, "file");
        DocumentViewer viewer(file, bc_str(d, "title"));
        viewer.show();
        while (viewer.shown())
            Fl::wait();
    }

    void refresh_rows() {
        if (!grid)
            return;
        std::vector<std::vector<std::string>> lines;
        const std::string k = current_kind();
        // Uma cópia por tabela. Os rótulos mudam de idioma, os IDs continuam no projeto.
        std::unique_ptr<json_object, decltype(&json_object_put)> catalog(
            bs_display_catalog(k.c_str()), json_object_put);
        json_object *a = current_rows();
        for (size_t i = 0; a && i < json_object_array_length(a); i++) {
            json_object *v = json_object_array_get_idx(a, i);
            auto option = [&](const char *key) {
                return bs_choice_label(catalog.get(), key, bc_str(v, key));
            };
            if (k == "component")
                lines.push_back({bc_str(v, "ref"), bc_str(v, "value"), bc_str(v, "description")});
            else if (k == "device") {
                char address[30];
                snprintf(address, sizeof address, "0x%02X", (unsigned)bc_num(v, "address"));
                lines.push_back({bc_str(v, "name"), std::string(option("driver")) + " · " + address,
                                 option("transport")});
            } else if (k == "signal")
                lines.push_back({bc_str(v, "label"),
                                 std::string(bc_str(v, "location")) + " / " + bc_str(v, "return"),
                                 std::string(option("direction")) + " · " + bc_str(v, "device")});
            else if (k == "step") {
                const std::string type = bc_str(v, "type");
                const char *action = option("type");
                std::string detail = bc_str(v, "expression");
                if (type == "confirm" || type == "manual" || type == "message")
                    detail = bc_str(v, "message");
                else if (type == "read" || type == "wait")
                    detail = std::string(bc_str(v, "signal")) + " → " + bc_str(v, "variable");
                else if (type == "write")
                    detail = std::string(bc_str(v, "signal")) + " = " + bc_str(v, "expression");
                else if (type == "initialize")
                    detail = bc_str(v, "device");
                else if (type == "delay")
                    detail = std::to_string(bc_num(v, "seconds")) + " s";
                lines.push_back(
                    {std::to_string(i + 1) + ". " + bc_str(v, "title"), action, detail});
            } else if (k == "parameter") {
                char value[150];
                snprintf(value, sizeof value, "%.8g %s (%.8g..%.8g)", bc_num(v, "default"),
                         bc_str(v, "unit"), bc_num(v, "min"), bc_num(v, "max"));
                lines.push_back({bc_str(v, "label"), value, bc_str(v, "help")});
            } else if (k == "formula")
                lines.push_back(
                    {bc_str(v, "id"), bc_str(v, "expression"),
                     tr("Calculada antes do teste; use componentes e parâmetros.",
                        "Calculated before the test. Use components and parameters.",
                        "Se calcula antes de la prueba. Usa componentes y parámetros.")});
            else if (k == "document")
                lines.push_back(
                    {bc_str(v, "title"), option("role"), basename_path(bc_str(v, "file"))});
        }
        grid->data(
            k == "component"
                ? std::vector<std::string>{tr("COMPONENTE", "COMPONENT", "COMPONENTE"),
                                           tr("VALOR", "VALUE", "VALOR"),
                                           tr("DESCRIÇÃO", "DESCRIPTION", "DESCRIPCIÓN")}
            : k == "step" ? std::vector<std::string>{tr("ETAPA", "STEP", "PASO"),
                                                     tr("AÇÃO", "ACTION", "ACCIÓN"),
                                                     tr("CONFIGURAÇÃO", "SETUP", "CONFIGURACIÓN")}
            : k == "parameter"
                ? std::vector<std::string>{tr("PARÂMETRO", "PARAMETER", "PARÁMETRO"),
                                           tr("VALOR INICIAL", "INITIAL VALUE", "VALOR INICIAL"),
                                           tr("ORIENTAÇÃO", "INSTRUCTIONS", "INDICACIONES")}
                : std::vector<std::string>{tr("NOME", "NAME", "NOMBRE"),
                                           tr("CONFIGURAÇÃO", "SETUP", "CONFIGURACIÓN"),
                                           tr("DETALHE", "DETAILS", "DETALLE")},
            lines,
            k == "component" ? std::vector<double>{.15, .22, .63}
                             : std::vector<double>{.28, .29, .43});
    }

    void list_page(const std::string &title, const std::string &intro, int top = 0) {
        int x = 240, y = 110 + top, width = w() - 264;
        ui_label(x, y, width, 40, title, 26);
        ui_label(x, y + 48, width, 54, intro, 14, pal.muted);
        new Action(
            x, y + 118, 140, 36, tr("Adicionar", "Add", "Añadir"),
            [this] {
                edit_item(true);
            },
            true);
        new Action(x + 152, y + 118, 110, 36, tr("Editar", "Edit", "Editar"), [this] {
            edit_item(false);
        });
        new Action(x + 274, y + 118, 110, 36, tr("Remover", "Remove", "Eliminar"), [this] {
            remove_item();
        });
        if (current_kind() == "document")
            new Action(x + 400, y + 118, 148, 36, tr("Visualizar", "View", "Ver"), [this] {
                view_document();
            });
        if (current_kind() == "step") {
            new Action(x + 400, y + 118, 80, 36, "↑", [this] {
                move_item(-1);
            });
            new Action(x + 492, y + 118, 80, 36, "↓", [this] {
                move_item(1);
            });
        }
        if (current_kind() != "document")
            new Action(x + width - 148, y + 118, 148, 36,
                       tr("Duplicar item", "Duplicate item", "Duplicar elemento"), [this] {
                           duplicate(false);
                       });
        grid = new Grid(x, y + 170, width, h() - (y + 170) - 84);
        grid->selected = [this](int i, bool twice) {
            row = i;
            if (twice)
                later([this] {
                    if (current_kind() == "document")
                        view_document();
                    else
                        edit_item(false);
                });
        };
        refresh_rows();
        if (row >= 0 && row < grid->rows())
            grid->select_row(row);
    }

    void render() {
        // Preserve a instância do editor, inclusive a âncora da seleção, a rolagem
        // e a pilha de desfazer do texto, quando só a apresentação mudar.
        const bool keep_editor = note_editor && page == "notes";
        const bool restore_focus = keep_editor && Fl::focus() == note_editor;
        if (keep_editor)
            body->remove(note_editor);
        else
            release_notes();
        note_state = note_hint = note_count = note_notice = file_state = nullptr;
        notes_tab = note_action = recovery = save_button = about_button = nullptr;
        clear();
        header = sidebar = body = footer = nullptr;
        grid = nullptr;
        status = nullptr;
        test_choice = nullptr;
        color(pal.bg);
        begin();
        build_header();
        build_sidebar();
        body = new Fl_Group(224, 98, w() - 224, h() - 174);
        body->resizable(nullptr);
        if (!project)
            welcome();
        else if (page == "overview")
            overview();
        else if (page == "components")
            list_page(tr("Componentes substituíveis", "Replaceable components",
                         "Componentes reemplazables"),
                      tr("Valores e descrições seguem no pacote. R, C e indutores podem ser usados "
                         "nas fórmulas pelo identificador.",
                         "The package includes values and descriptions. Use part IDs for "
                         "resistors, capacitors and inductors in formulas.",
                         "El paquete incluye valores y descripciones. Usa los identificadores de "
                         "resistencias, condensadores e inductores en las fórmulas."));
        else if (page == "devices")
            list_page(tr("Dispositivos da placa", "Board devices", "Dispositivos de la placa"),
                      tr("Escolha o circuito e o transporte. O catálogo atual inclui TCA9534A, "
                         "MCP4728, ADS7924 e registros I²C simples.",
                         "Choose the circuit and transport. The catalog includes TCA9534A, "
                         "MCP4728, ADS7924 and simple I²C registers.",
                         "Elige el circuito y el transporte. El catálogo incluye TCA9534A, "
                         "MCP4728, ADS7924 y registros I²C simples."));
        else if (page == "signals")
            list_page(tr("Conexões e sinais", "Wiring and signals", "Conexiones y señales"),
                      tr("Defina onde medir ou conectar, a referência elétrica, "
                         "os limites e o comando de encerramento de cada saída.",
                         "Specify where to measure or connect, the electrical reference, limits "
                         "and shutdown command for each output.",
                         "Define dónde medir o conectar, la referencia eléctrica, los límites y la "
                         "orden de apagado para cada salida."));
        else if (page == "documents")
            list_page(tr("Esquemáticos e PCB Prints", "Schematics and PCB prints",
                         "Esquemas e impresiones de la placa"),
                      tr("Adicione PDF ou SVG. O pacote preserva o original e inclui a versão "
                         "visualizável pelo BPCB.",
                         "Add PDF or SVG files. The package includes the original and a version "
                         "readable by BPCB.",
                         "Añade archivos PDF o SVG. El paquete conserva el original y una versión "
                         "que se puede leer en BPCB."));
        else if (page == "tools")
            tools_page();
        else if (page == "notes") {
            notes_page();
        } else if (page == "tests") {
            json_object *tests = bc_get(project, "tests");
            if (!bs_find(tests, test_id.c_str()))
                test_id = json_object_array_length(tests)
                              ? bc_str(json_object_array_get_idx(tests, 0), "id")
                              : "";
            ui_label(240, 106, w() - 264, 36,
                     tr("Testes da bancada", "Test bench procedures", "Pruebas del banco"), 25);
            test_choice = new Selector(240, 154, w() - 640, 38);
            choice_style(test_choice);
            int current = 0;
            for (size_t i = 0; i < json_object_array_length(tests); i++) {
                json_object *t = json_object_array_get_idx(tests, i);
                form_menu_add(test_choice, bc_str(t, "title"));
                if (!strcmp(bc_str(t, "id"), test_id.c_str()))
                    current = (int)i;
            }
            test_choice->value(current);
            test_choice->callback(
                [](Fl_Widget *, void *ctx) {
                    auto *s = (Studio *)ctx;
                    int i = s->test_choice->value();
                    auto *a = bc_get(s->project, "tests");
                    if (i >= 0 && (size_t)i < json_object_array_length(a)) {
                        s->test_id = bc_str(json_object_array_get_idx(a, (size_t)i), "id");
                        s->row = -1;
                        s->later([s] {
                            s->render();
                        });
                    }
                },
                this);
            new Action(
                w() - 386, 154, 120, 38, tr("Novo teste", "New test", "Nueva prueba"),
                [this] {
                    edit_test(true);
                },
                true);
            new Action(w() - 254, 154, 108, 38, tr("Configurar", "Configure", "Configurar"),
                       [this] {
                           edit_test(false);
                       });
            new Action(w() - 134, 154, 110, 38, tr("Remover", "Remove", "Eliminar"), [this] {
                remove_test();
            });
            if (!test_id.empty()) {
                new Action(
                    240, 212, 130, 34, tr("Etapas", "Steps", "Pasos"),
                    [this] {
                        tab = "step";
                        row = -1;
                        render();
                    },
                    tab == "step");
                new Action(
                    382, 212, 148, 34, tr("Parâmetros", "Parameters", "Parámetros"),
                    [this] {
                        tab = "parameter";
                        row = -1;
                        render();
                    },
                    tab == "parameter");
                new Action(
                    542, 212, 148, 34, tr("Previsões", "Predictions", "Previsiones"),
                    [this] {
                        tab = "formula";
                        row = -1;
                        render();
                    },
                    tab == "formula");
                new Action(706, 212, 164, 34,
                           tr("Duplicar teste", "Duplicate test", "Duplicar prueba"), [this] {
                               duplicate(true);
                           });
                list_page(
                    tab == "step" ? tr("Sequência do teste", "Test sequence", "Secuencia de prueba")
                    : tab == "parameter"
                        ? tr("O que o operador pode ajustar?", "What can the operator adjust?",
                             "¿Qué puede ajustar el operador?")
                        : tr("Cálculos antes da execução", "Calculations before running",
                             "Cálculos previos a la ejecución"),
                    tab == "step"
                        ? tr("Cada linha é uma ação. Use pausas para instruções e medições; as "
                             "condições podem interromper ou desviar o fluxo.",
                             "Each row is an action. Pause for instructions or measurements. "
                             "Conditions can stop the sequence or redirect it.",
                             "Cada fila representa una acción. Usa pausas para instrucciones o "
                             "medidas. Las condiciones pueden detener o desviar la secuencia.")
                    : tab == "parameter"
                        ? tr("Defina os campos do BPCB, com valor inicial, "
                             "unidade, limites e explicação.",
                             "Set each BPCB field, its initial value, unit, limits and "
                             "instructions.",
                             "Define los campos de BPCB, los valores iniciales, las unidades, los "
                             "límites y las instrucciones.")
                        : tr("Use expressões matemáticas e nomes dos "
                             "componentes/parâmetros. Exemplo: tensao / R1.",
                             "Use expressions with components and parameters, such as tensao / R1.",
                             "Usa expresiones con componentes y parámetros, como tensao / R1."),
                    162);
            } else
                ui_label(
                    240, 278, w() - 264, 80,
                    tr("Crie o primeiro teste. Depois adicione parâmetros, previsões e as etapas "
                       "do procedimento.",
                       "Create the first test, then add parameters, predictions and steps.",
                       "Crea la primera prueba y añade parámetros, previsiones y pasos."),
                    17, pal.muted);
        }
        body->end();
        build_footer();
        end();
        refresh_state();
        if (restore_focus)
            focus_note();
        resizable(nullptr);
        redraw();
    }

    void resize(int x, int y, int w, int h) override {
        bool size = w != this->w() || h != this->h();
        Fl_Double_Window::resize(x, y, w, h);
        if (size && header && !task)
            render();
    }
};

#include "shell.inc"
#include "notes.inc"
#ifndef _WIN32
#include "check_ui.inc"
#endif

int main(int argc, char **argv) {
    bs_platform_init();
    bc_set_wakeup([] {
        Fl::awake();
    });
    const bool checking = argc == 3 && !strcmp(argv[1], "--ui-check");
    if (!checking)
        preferences(false);
    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");
#ifdef BS_XFT_SESSION
    FontSession fonts;
    if (!fonts.ready()) {
#else
    if (!FcInit()) {
#endif
        std::fputs(tr("Não foi possível iniciar as fontes do BPCB Studio.\n",
                      "Could not load BPCB Studio fonts.\n",
                      "No se pudieron cargar las fuentes de BPCB Studio.\n"),
                   stderr);
        return 1;
    }
    Fl::scheme("gtk+");
    Fl::lock();
    Fl_Tooltip::disable();
    Fl::set_font(FL_HELVETICA, "DejaVu Sans");
    Fl::set_font(FL_HELVETICA_BOLD, "BDejaVu Sans");
    Fl::set_font(FL_COURIER, "DejaVu Sans Mono");
    Studio app(checking);
#ifndef _WIN32
    if (checking)
        return ui_check(app, argv[2]);
#endif
    if (argc == 2) {
        bc_error e = {{0}};
        json_object *p = bs_load(argv[1], &e);
        if (p) {
            app.adopt(p, argv[1], false);
            json_object_put(p);
        } else
            message(tr("Abrir projeto", "Open project", "Abrir proyecto"), e.text);
    }
    app.show();
    return Fl::run();
}
