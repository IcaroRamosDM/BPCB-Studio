#pragma once
#include <FL/Fl_Preferences.H>

enum class Language { Portuguese, English, Spanish };
static Language language = Language::Portuguese;

static const char *tr(const char *pt, const char *en, const char *es) {
    switch (language) {
        case Language::English:
            return en;
        case Language::Spanish:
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
    if (!strcmp(message, BS_INVALID_EXPECTATION))
        return "comm_expect";
    if (!strcmp(message, BS_EMPTY_COMPARISON) || !strcmp(message, BS_INVALID_MASK) ||
        !strcmp(message, BS_MASK_WITHOUT_EXPECTATION))
        return "comm_mask";
    return "";
}

static const char *issue_message(const char *message) {
    if (!strcmp(message, BS_EMPTY_COMPARISON))
        return tr(
            message,
            "Comparison inconclusive. The mask selects no bits from the response. Select at "
            "least one bit. To receive data only, clear the expected response and the mask.",
            "Comparación no concluyente. La máscara no selecciona ningún bit de la lectura. "
            "Selecciona al menos un bit. Para solo recibir datos, borra la respuesta esperada "
            "y la máscara.");
    if (!strcmp(message, BS_INVALID_MASK))
        return tr(message,
                  "Comparison inconclusive. Enter one hexadecimal mask byte per expected byte. "
                  "Leave the mask blank to compare all bits.",
                  "Comparación no concluyente. Usa un byte hexadecimal de máscara por cada byte "
                  "esperado. Deja la máscara vacía para comparar todos los bits.");
    if (!strcmp(message, BS_INVALID_EXPECTATION))
        return tr(message,
                  "Comparison inconclusive. Enter the expected response in hexadecimal, with "
                  "the same number of bytes as the read.",
                  "Comparación no concluyente. Escribe la respuesta esperada en hexadecimal con "
                  "la misma cantidad de bytes que la lectura.");
    if (!strcmp(message, BS_MASK_WITHOUT_EXPECTATION))
        return tr(message,
                  "Comparison inconclusive. Enter an expected response or clear the mask to "
                  "receive data only.",
                  "Comparación no concluyente. Escribe la respuesta esperada o borra la máscara "
                  "para solo recibir datos.");
    return message;
}

// A tradução identifica campos do catálogo pelo contrato, sem alterar dados do projeto.
static const char *field_text(const std::string &kind, json_object *field, const char *property) {
    const char *base = bc_str(field, property);
    const std::string key = bc_str(field, "key");
    const bool title = !strcmp(property, "label");
    if (kind == "step" && key == "comm_expect")
        return title ? tr(base, "Expected response (optional hex)",
                          "Respuesta esperada (hex opcional)")
                     : tr(base, "Use the same byte count as the read. A mismatch stops the test.",
                          "Usa la misma cantidad de bytes que la lectura. Una diferencia detiene "
                          "la prueba.");
    if (kind == "step" && key == "comm_simulated")
        return title
                   ? tr(base, "Simulated response (hex)", "Respuesta simulada (hex)")
                   : tr(base,
                        "Use the exact length of the read. Simulation checks the mask without USB.",
                        "Usa la longitud exacta de la lectura. La simulación comprueba la máscara "
                        "sin USB.");
    if (kind == "step" && key == "comm_decode")
        return title ? tr(base, "Numeric response value", "Valor numérico de la respuesta")
                     : tr(base,
                          "The variable holds a byte count or an integer. The full response is "
                          "recorded.",
                          "La variable recibe la cantidad de bytes o un entero. Se registra la "
                          "respuesta completa.");
    if (kind == "step" && key == "comm_mask")
        return title ? tr(base, "Comparison mask (optional hex)",
                          "Máscara de comparación (hex opcional)")
                     : tr(base,
                          "FF compares all bits of a byte. 00 skips that byte. Select at least one "
                          "bit "
                          "or clear both the mask and the expected response to receive data only.",
                          "FF compara todos los bits del byte. 00 omite ese byte. Selecciona al "
                          "menos "
                          "un bit o borra la máscara y la respuesta esperada para solo recibir "
                          "datos.");
    if (kind != "board" || language == Language::Portuguese)
        return base;
    if (key == "id")
        return title ? tr(base, "Package ID", "Identificador del paquete")
                     : tr(base, "Use a stable name without accents or spaces to identify updates.",
                          "Usa un nombre estable sin acentos ni espacios para identificar las "
                          "actualizaciones.");
    if (key == "pcb")
        return title ? tr(base, "Board name", "Nombre de la placa")
                     : tr(base, "The name that operators will see in BPCB.",
                          "El nombre que verá el operador en BPCB.");
    if (key == "revision")
        return title ? tr(base, "Board revision", "Revisión de la placa")
                     : tr(base, "Match the revision to the schematic and wiring.",
                          "La revisión debe corresponder al esquema y a las conexiones.");
    if (key == "version")
        return title ? tr(base, "Package version", "Versión del paquete")
                     : tr(base, "Increase this value for a new release, such as 1.0.1.",
                          "Aumenta este valor al publicar una versión, como 1.0.1.");
    if (key == "author")
        return title ? tr(base, "Engineer or team", "Ingeniero o equipo responsable")
                     : tr(base, "Who set the instructions and limits?",
                          "¿Quién definió las instrucciones y los límites?");
    if (key == "connections")
        return title ? tr(base, "Setup and power supply", "Preparación y alimentación")
                     : tr(base,
                          "List the supply, voltage, current limit, polarity, connectors and "
                          "instruments.",
                          "Indica fuente, tensión, límite de corriente, polaridad, conectores e "
                          "instrumentos.");
    return base;
}
