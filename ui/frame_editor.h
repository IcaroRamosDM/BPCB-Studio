#pragma once
#include "workbench.h"
#include "language.h"
#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Text_Display.H>
#include <FL/fl_ask.H>
#include <cerrno>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <deque>
#include <utility>

/* Independent editor: owns its draft; Cancel never mutates its caller. */
template <class Controls> struct FrameEditor : Fl_Double_Window {
    json_object *draft = nullptr, *result = nullptr;
    Fl_Input *name, *length, *prefix, *offset, *start, *count, *preview_bytes;
    Fl_Choice *checksum, *endian;
    Fl_Hold_Browser *rows;
    Fl_Text_Buffer buffer;
    Fl_Text_Display *preview;

    // Os endereços dos callbacks permanecem estáveis ao acrescentar botões.
    std::deque<std::function<void()>> callbacks;

    static Fl_Input *input(int x, int y, int w, const char *label, const char *value) {
        auto *r = new Fl_Input(x, y, w, 32);
        Controls::field(r);
        r->copy_label(label);
        r->align(FL_ALIGN_TOP_LEFT);
        r->value(value);
        r->textsize(14);
        return r;
    }

    static Fl_Choice *choice(int x, int y, int w, const char *label, const char *values) {
        auto *r = Controls::choice(x, y, w);
        r->copy_label(label);
        r->align(FL_ALIGN_TOP_LEFT);
        r->add(values);
        r->value(0);
        return r;
    }

    void button(int x, int y, int w, const char *title, std::function<void()> fn,
                bool primary = false) {
        auto *b = Controls::action(x, y, w, title, primary);
        callbacks.push_back(std::move(fn));
        b->callback(
            [](Fl_Widget *, void *context) {
                (*static_cast<std::function<void()> *>(context))();
            },
            &callbacks.back());
    }

    void error(const char *s) {
        buffer.text(s);
    }

    static bool number(const char *s, double &v) {
        if (!s || !*s)
            return false;
        char *end = nullptr;
        errno = 0;
        v = strtod(s, &end);
        return end != s && !*end && !errno && std::isfinite(v);
    }

    FrameEditor(json_object *initial)
        : Fl_Double_Window(
              900, 820, tr("Formato de quadro UART", "UART frame format", "Formato de trama UART")),
          draft(initial && bc_frame_validate(initial, nullptr) == 0 ? bc_clone(initial)
                                                                    : bs_frame_example()) {
        size_range(900, 700);
        begin();
        auto *scroll = new Fl_Scroll(8, 8, 884, 750);
        scroll->type(Fl_Scroll::VERTICAL);
        auto *body = new Fl_Group(8, 8, 854, 1120);
        body->resizable(nullptr);
        name = input(28, 40, 520, tr("Nome do formato", "Format name", "Nombre del formato"),
                     bc_str(draft, "name"));
        length = input(570, 40, 120, tr("Bytes totais", "Total bytes", "Bytes totales"),
                       std::to_string((int)bc_num(draft, "length")).c_str());
        prefix = input(28, 105, 800,
                       tr("Prefixo (hexadecimal; opcional)", "Prefix (hex, optional)",
                          "Prefijo (hexadecimal opcional)"),
                       bc_str(draft, "prefix"));
        rows = new Fl_Hold_Browser(28, 160, 800, 180);
        rows->textsize(14);
        Controls::field(rows);
        rows->tooltip(tr("Identificador · posição em bytes · tipo · unidade",
                         "ID · byte offset · type · unit",
                         "Identificador · posición en bytes · tipo · unidad"));
        button(28, 352, 150, tr("Adicionar campo", "Add field", "Añadir campo"), [this] {
            edit_field(false);
        });
        button(192, 352, 150, tr("Editar campo", "Edit field", "Editar campo"), [this] {
            edit_field(true);
        });
        button(356, 352, 150, tr("Remover campo", "Remove field", "Eliminar campo"), [this] {
            int i = rows->value() - 1;
            if (i < 0)
                return;
            json_object_array_del_idx(bc_get(draft, "fields"), (size_t)i, 1);
            refresh();
        });
        checksum = choice(28, 430, 260, tr("Checksum", "Checksum", "Suma de control"),
                          tr("Nenhum|Soma 8 bits|XOR 8 bits|CRC-16 Modbus",
                             "None|8-bit sum|8-bit XOR|CRC-16 Modbus",
                             "Ninguna|Suma de 8 bits|XOR de 8 bits|CRC-16 Modbus"));
        endian =
            choice(310, 430, 200, tr("Ordem do CRC", "CRC byte order", "Orden del CRC"),
                   tr("Little endian|Big endian", "Least significant first|Most significant first",
                      "Menor peso primero|Mayor peso primero"));
        auto *c = bc_get(draft, "checksum");
        const char *types[] = {"none", "sum8", "xor8", "crc16_modbus"};
        for (int i = 0; i < 4; i++)
            if (!strcmp(types[i], bc_str(c, "type")))
                checksum->value(i);
        endian->value(!strcmp(bc_str(c, "endian"), "big"));
        offset =
            input(28, 498, 240,
                  tr("Posição do checksum", "Checksum offset", "Posición de la suma de control"),
                  std::to_string(c ? (int)bc_num(c, "offset") : 7).c_str());
        start = input(290, 498, 240,
                      tr("Início da faixa coberta", "Start of covered range",
                         "Inicio del intervalo cubierto"),
                      std::to_string((int)bc_num(c, "start")).c_str());
        count = input(552, 498, 276, tr("Bytes cobertos", "Bytes covered", "Bytes cubiertos"),
                      std::to_string(c ? (int)bc_num(c, "length") : 7).c_str());
        preview_bytes = input(28, 565, 800,
                              tr("Quadro para prévia (hex; sem transmitir)",
                                 "Preview frame (hex, no transmission)",
                                 "Trama de vista previa (hex, sin transmitir)"),
                              "AA 55 C4 09 E4 0C 01 BD");
        button(28, 613, 180, tr("Decodificar prévia", "Decode preview", "Decodificar trama"),
               [this] {
                   decode();
               });
        button(224, 613, 180, tr("Importar formato…", "Import format…", "Importar formato…"),
               [this] {
                   load();
               });
        button(420, 613, 180, tr("Exportar formato…", "Export format…", "Exportar formato…"),
               [this] {
                   save_file();
               });
        preview = new Fl_Text_Display(28, 670, 800, 400);
        preview->buffer(&buffer);
        Controls::field(preview);
        preview->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
        preview->textsize(14);
        error(tr("Posições começam em zero. Campos, prefixo e checksum não podem se sobrepor. A "
                 "prévia não acessa portas.",
                 "Offsets start at zero. Fields, prefix and checksum must not overlap. Preview "
                 "does not access any ports.",
                 "Las posiciones empiezan en cero. Los campos, el prefijo y la suma de control no "
                 "pueden solaparse. La vista previa no accede a ningún puerto."));
        body->end();
        scroll->end();
        button(560, 776, 140, tr("Cancelar", "Cancel", "Cancelar"), [this] {
            hide();
        });
        button(
            714, 776, 160, tr("Aplicar formato", "Apply format", "Aplicar formato"),
            [this] {
                auto *r = collect();
                if (!r)
                    return;
                json_object_put(result);
                result = r;
                hide();
            },
            true);
        end();
        resizable(scroll);
        set_modal();
        refresh();
        int sx = 0, sy = 0, sw = 0, sh = 0;
        Fl::screen_work_area(sx, sy, sw, sh, 0);
        (void)sx;
        (void)sy;
        (void)sw;
        if (sh > 0 && sh < 860)
            size(w(), std::max(700, std::min(820, sh - 40)));
    }

    ~FrameEditor() {
        preview->buffer(nullptr);
        json_object_put(draft);
        json_object_put(result);
    }

    void refresh() {
        int selected = rows->value();
        rows->clear();
        auto *a = bc_get(draft, "fields");
        for (size_t i = 0; i < json_object_array_length(a); i++) {
            auto *f = json_object_array_get_idx(a, i);
            std::string text = std::string(bc_str(f, "id")) + " · byte " +
                               std::to_string((int)bc_num(f, "offset")) + " · " +
                               bc_str(f, "type") + " · " + bc_str(f, "unit");
            rows->add(text.c_str());
        }
        rows->value(selected);
    }

    json_object *collect() {
        auto *r = bc_clone(draft);
        json_object_object_add(r, "name", json_object_new_string(name->value()));
        json_object_object_add(r, "prefix", json_object_new_string(prefix->value()));
        double n;
        if (!number(length->value(), n) || n < 1 || n > 4096 || floor(n) != n) {
            json_object_put(r);
            error(tr("Comprimento deve ser inteiro entre 1 e 4096 bytes.",
                     "Length must be a whole number from 1 to 4096 bytes.",
                     "La longitud debe ser un número entero de 1 a 4096 bytes."));
            return nullptr;
        }
        json_object_object_add(r, "length", json_object_new_int((int)n));
        auto *c = json_object_new_object();
        const char *types[] = {"none", "sum8", "xor8", "crc16_modbus"};
        json_object_object_add(c, "type", json_object_new_string(types[checksum->value()]));
        if (checksum->value()) {
            Fl_Input *inputs[] = {offset, start, count};
            const char *keys[] = {"offset", "start", "length"};
            for (int i = 0; i < 3; i++) {
                if (!number(inputs[i]->value(), n) || n < 0 || n > 4096 || floor(n) != n) {
                    json_object_put(r);
                    json_object_put(c);
                    error(tr("Posições e tamanho do checksum devem ser inteiros válidos.",
                             "Use valid integers for offsets and checksum length.",
                             "Usa números enteros válidos para las posiciones y la longitud de la "
                             "suma de control."));
                    return nullptr;
                }
                json_object_object_add(c, keys[i], json_object_new_int((int)n));
            }
            if (checksum->value() == 3)
                json_object_object_add(c, "endian",
                                       json_object_new_string(endian->value() ? "big" : "little"));
        }
        json_object_object_add(r, "checksum", c);
        bc_error e = {{0}};
        if (bc_frame_validate(r, &e) < 0) {
            error(e.text);
            json_object_put(r);
            return nullptr;
        }
        return r;
    }

    void edit_field(bool edit) {
        auto *a = bc_get(draft, "fields");
        int index = rows->value() - 1;
        if (edit && (index < 0 || (size_t)index >= json_object_array_length(a)))
            return;
        if (!edit && json_object_array_length(a) >= 32) {
            error(tr("Limite de 32 campos.", "Maximum of 32 fields.", "Límite de 32 campos."));
            return;
        }
        auto *f = edit ? bc_clone(json_object_array_get_idx(a, (size_t)index))
                       : json_tokener_parse(
                             "{\"id\":\"campo\",\"label\":\"Campo\",\"offset\":0,\"type\":\"u8\","
                             "\"endian\":\"little\",\"scale\":1,\"bias\":0,\"unit\":\"\"}");
        if (!edit && f)
            json_object_object_add(f, "label", json_object_new_string(bs_text("Campo")));
        Fl_Double_Window dialog(600, 650,
                                tr("Campo do quadro", "Frame field", "Campo de la trama"));
        dialog.begin();
        const char *keys[] = {"id", "label", "offset", "unit", "scale", "bias", "min", "max"};
        const char *labels[] = {tr("Identificador", "Identifier", "Identificador"),
                                tr("Nome apresentado", "Display name", "Nombre visible"),
                                tr("Posição em bytes", "Byte offset", "Posición en bytes"),
                                tr("Unidade", "Unit", "Unidad"),
                                tr("Escala (valor = bruto × escala + ajuste)",
                                   "Scale (value = raw × scale + offset)",
                                   "Escala (valor = bruto × escala + ajuste)"),
                                tr("Ajuste", "Offset", "Ajuste"),
                                tr("Mínimo (opcional)", "Minimum (optional)", "Mínimo (opcional)"),
                                tr("Máximo (opcional)", "Maximum (optional)", "Máximo (opcional)")};
        Fl_Input *inputs[8];
        for (int i = 0; i < 8; i++) {
            auto *v = bc_get(f, keys[i]);
            inputs[i] = input(28, 32 + i * 61, 540, labels[i], v ? json_object_get_string(v) : "");
        }
        auto *t = choice(28, 530, 260, tr("Tipo numérico", "Numeric type", "Tipo numérico"),
                         "u8|s8|u16|s16|u32|s32|f32");
        auto *order =
            choice(310, 530, 258, tr("Ordem dos bytes", "Byte order", "Orden de bytes"),
                   tr("Little endian|Big endian", "Least significant first|Most significant first",
                      "Menor peso primero|Mayor peso primero"));
        const char *types[] = {"u8", "s8", "u16", "s16", "u32", "s32", "f32"};
        for (int i = 0; i < 7; i++)
            if (!strcmp(types[i], bc_str(f, "type")))
                t->value(i);
        order->value(!strcmp(bc_str(f, "endian"), "big"));
        auto *cancel = Controls::action(280, 600, 130, tr("Cancelar", "Cancel", "Cancelar"), false);
        auto *apply = Controls::action(426, 600, 142, tr("Aplicar", "Apply", "Aplicar"), true);
        bool accepted = false;
        cancel->callback(
            [](Fl_Widget *, void *p) {
                static_cast<Fl_Window *>(p)->hide();
            },
            &dialog);
        std::function<void()> fn = [&] {
            auto *r = bc_clone(f);
            for (int i = 0; i < 8; i++) {
                if (i == 0 || i == 1 || i == 3)
                    json_object_object_add(r, keys[i], json_object_new_string(inputs[i]->value()));
                else {
                    double v;
                    if (i >= 6 && !*inputs[i]->value()) {
                        json_object_object_del(r, keys[i]);
                        continue;
                    }
                    if (!number(inputs[i]->value(), v) ||
                        (i == 2 && (v < 0 || v > 4095 || floor(v) != v))) {
                        json_object_put(r);
                        fl_alert(
                            tr("Número inválido: %s", "Invalid number: %s", "Número no válido: %s"),
                            labels[i]);
                        return;
                    }
                    json_object_object_add(r, keys[i],
                                           i == 2 ? json_object_new_int((int)v)
                                                  : json_object_new_double(v));
                }
            }
            json_object_object_add(r, "type", json_object_new_string(types[t->value()]));
            json_object_object_add(r, "endian",
                                   json_object_new_string(order->value() ? "big" : "little"));
            json_object_put(f);
            f = r;
            accepted = true;
            dialog.hide();
        };
        apply->callback(
            [](Fl_Widget *, void *p) {
                (*static_cast<std::function<void()> *>(p))();
            },
            &fn);
        dialog.end();
        dialog.set_modal();
        dialog.show();
        while (dialog.shown())
            Fl::wait();
        if (accepted) {
            if (edit)
                json_object_array_put_idx(a, (size_t)index, f);
            else
                json_object_array_add(a, f);
            refresh();
        } else
            json_object_put(f);
    }

    void decode() {
        auto *r = collect();
        if (!r)
            return;
        bc_error e = {{0}};
        uint8_t bytes[4096];
        size_t n = 0;
        auto *decoded = bc_comm_hex(preview_bytes->value(), bytes, sizeof bytes, &n, &e) < 0
                            ? nullptr
                            : bc_frame_decode(r, bytes, n, "", &e);
        if (!decoded)
            error(e.text);
        else {
            std::string report =
                json_object_get_boolean(bc_get(decoded, "matched"))
                    ? tr("Quadro válido", "Valid frame", "Trama válida")
                    : tr("Quadro não aprovado", "Frame rejected", "Trama rechazada");
            report += " · " + std::to_string(n) + " bytes\n" + bs_text(bc_str(decoded, "message"));
            report += "\n\n";
            auto *readings = bc_get(decoded, "readings");
            json_object_object_foreach(readings, id, reading) {
                std::string label = bc_str(reading, "label");
                if (label == id) {
                    if (label == "temperature")
                        label = tr("Temperatura", "Temperature", "Temperatura");
                    else if (label == "voltage")
                        label = tr("Tensão", "Voltage", "Tensión");
                    else if (label == "status")
                        label = tr("Estado", "Status", "Estado");
                }
                char value[100], raw[100];
                snprintf(value, sizeof value, "%.9g", bc_num(reading, "value"));
                snprintf(raw, sizeof raw, "%.9g", bc_num(reading, "raw"));
                report += label + " [" + id + "]: " +
                          (bc_get(reading, "value")
                               ? value
                               : tr("valor inválido", "invalid value", "valor no válido")) +
                          " " + bc_str(reading, "unit") + " — " +
                          (json_object_get_boolean(bc_get(reading, "matched"))
                               ? tr("dentro dos limites", "within limits", "dentro de los límites")
                               : tr("fora dos limites ou não finito", "out of range or not finite",
                                    "fuera de límites o no finito")) +
                          tr("\n    Valor bruto: ", "\n    Raw value: ", "\n    Valor bruto: ") +
                          raw + "\n\n";
            }
            error(report.c_str());
        }
        json_object_put(decoded);
        json_object_put(r);
    }

    void load() {
        Fl_Native_File_Chooser c;
        c.title(
            tr("Importar formato de quadro", "Import frame format", "Importar formato de trama"));
        c.type(Fl_Native_File_Chooser::BROWSE_FILE);
        c.filter("JSON\t*.json");
        if (c.show() || !c.filename())
            return;
        bc_error e = {{0}};
        auto *r = bc_read_json(c.filename(), &e);
        if (!r || bc_frame_validate(r, &e) < 0) {
            error(e.text);
            json_object_put(r);
            return;
        }
        auto *edited = FrameEditor::edit(r);
        json_object_put(r);
        if (edited) {
            json_object_put(result);
            result = edited;
            hide();
        }
    }

    void save_file() {
        auto *r = collect();
        if (!r)
            return;
        Fl_Native_File_Chooser c;
        c.title(
            tr("Exportar formato de quadro", "Export frame format", "Exportar formato de trama"));
        c.type(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
        c.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM);
        c.filter("JSON\t*.json");
        c.preset_file(tr("formato-uart.json", "uart-format.json", "formato-uart.json"));
        if (!c.show() && c.filename()) {
            bc_error e = {{0}};
            error(bc_write_json(c.filename(), r, &e) < 0
                      ? e.text
                      : tr("Formato exportado.", "Format exported.", "Formato exportado."));
        }
        json_object_put(r);
    }

    static json_object *edit(json_object *initial) {
        FrameEditor d(initial);
        d.show();
        while (d.shown())
            Fl::wait();
        return d.result ? bc_clone(d.result) : nullptr;
    }
};
