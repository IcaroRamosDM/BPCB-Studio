#include "studio.h"
#include <stdlib.h>
#include <string.h>

static int intact_text(json_object *value) {
    return json_object_is_type(value, json_type_string) &&
           (size_t)json_object_get_string_len(value) == strlen(json_object_get_string(value));
}

/* Antes de preencher os valores padrão, diferencie campo ausente de null explícito.
 * A conversão automática de números em texto também poderia criar uma máscara válida. */
int bs_comparison_fields(json_object *step, bc_error *error) {
    if (*bc_str(step, "lab_mode") && strcmp(bc_str(step, "lab_mode"), "raw"))
        return 0;
    json_object *value = NULL;
    if (json_object_object_get_ex(step, "comm_expect", &value) && !intact_text(value))
        return bc_fail(error, "%s", bs_text(BS_INVALID_EXPECTATION));
    if (json_object_object_get_ex(step, "comm_mask", &value) && !intact_text(value))
        return bc_fail(error, "%s", bs_text(BS_INVALID_MASK));
    return 0;
}

static int parse_bytes(json_object *value, uint8_t *bytes, size_t length) {
    size_t count = 0;
    return intact_text(value) &&
           bc_comm_hex(json_object_get_string(value), bytes, length, &count, NULL) == 0 &&
           count == length;
}

/* A operação já usa os nomes do contrato exportado. Ausência de expectativa
 * representa transporte sem comparação. Uma máscara nunca desativa o critério. */
int bs_comparison_read(json_object *operation, bs_comparison *comparison, bc_error *error) {
    json_object *expect = NULL, *mask = NULL, *bits = NULL;
    int has_mask = json_object_object_get_ex(operation, "mask", &mask);
    comparison->length = 0;
    if (!json_object_object_get_ex(operation, "expect", &expect)) {
        if (has_mask)
            return bc_fail(error, "%s", bs_text(BS_MASK_WITHOUT_EXPECTATION));
        return 0;
    }
    json_object *read = bc_get(operation, "read");
    int64_t length = json_object_get_int64(read);
    if (!json_object_is_type(read, json_type_int) || length < 1 || length > BC_COMM_MAX ||
        !parse_bytes(expect, comparison->expected, (size_t)length))
        return bc_fail(error, "%s", bs_text(BS_INVALID_EXPECTATION));

    comparison->length = (size_t)length;
    if (has_mask) {
        if (!parse_bytes(mask, comparison->mask, comparison->length))
            return bc_fail(error, "%s", bs_text(BS_INVALID_MASK));
    } else
        memset(comparison->mask, 0xff, comparison->length);

    /* Um scan JTAG parcial só observa os bits inferiores do último byte. */
    if (json_object_object_get_ex(operation, "bits", &bits)) {
        int64_t count = json_object_get_int64(bits);
        if (!json_object_is_type(bits, json_type_int) || count < 1 || count > BC_COMM_MAX * 8 ||
            (count + 7) / 8 != length)
            return bc_fail(error, "JTAG: confira a quantidade de bits e bytes da leitura.");
        if (count % 8)
            comparison->mask[comparison->length - 1] &=
                (uint8_t)((1u << (unsigned)(count % 8)) - 1);
    }
    for (size_t i = 0; i < comparison->length; i++)
        if (comparison->mask[i])
            return 0;
    return bc_fail(error, "%s", bs_text(BS_EMPTY_COMPARISON));
}

json_object *bs_replay_operation(json_object *capture, json_object *operation, json_object *fault,
                                 bc_error *error) {
    if (bc_get(operation, "kind"))
        return bc_replay_execute(capture, operation, fault, error);

    bs_comparison comparison;
    if (bs_comparison_read(operation, &comparison, error) < 0)
        return NULL;
    if (!comparison.length || json_object_get_int64(bc_get(operation, "bits")) % 8 == 0)
        return bc_replay_execute(capture, operation, fault, error);

    /* O reprodutor opera por bytes. Passe os bits efetivos em uma cópia local.
     * A operação original deve permanecer intacta na evidência e no projeto. */
    json_object *copy = bc_clone(operation);
    char *hex = bc_comm_format_bytes(comparison.mask, comparison.length, 1);
    json_object *effective = hex ? json_object_new_string(hex) : NULL;
    free(hex);
    if (!copy || !effective || json_object_object_add(copy, "mask", effective) < 0) {
        json_object_put(effective);
        json_object_put(copy);
        bc_fail(error, "Não foi possível preparar a comparação JTAG.");
        return NULL;
    }
    json_object *result = bc_replay_execute(capture, copy, fault, error);
    json_object_put(copy);
    return result;
}
