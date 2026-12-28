#include "bancada.h"
#include "../../core/localization.h"
#include "communication.h"
#include <string.h>
#include <math.h>
#ifdef _WIN32
#undef isfinite
#define isfinite __builtin_isfinite
#endif
#include <stdio.h>
#include <float.h>

/* O texto JSON pode conter NUL. O conversor hexadecimal lê uma string C e
 * aceitaria apenas o prefixo, ignorando o restante do campo. */
static int read_byte_field(json_object *measurement, const char *key, uint8_t bytes[BC_COMM_MAX],
                           size_t *length) {
    json_object *field = bc_get(measurement, key);
    if (!json_object_is_type(field, json_type_string))
        return 0;
    const char *text = json_object_get_string(field);
    if (!text || strlen(text) != (size_t)json_object_get_string_len(field))
        return 0;
    bc_error error = {{0}};
    return bc_comm_hex(text, bytes, BC_COMM_MAX, length, &error) == 0 && *length > 0;
}

/* Comparacoes numericas ficam no nucleo, com criterio visivel e reproduzivel. */
void bc_assess(json_object *measurement) {
    const char *verdict = "none";
    char criterion[192];
    snprintf(criterion, sizeof criterion, "%s", bs_text("Sem referência definida"));
    /* O json-c representa null com um ponteiro nulo. A presença da chave ainda
       importa: um critério recebido sem valor não deve aprovar pelo protocolo. */
    json_object *reference = NULL;
    int has_reference = json_object_object_get_ex(measurement, "expected", &reference);
    double expected = json_object_get_double(reference), value = bc_num(measurement, "value");
    double percent = bc_num(measurement, "tolerance_pct"),
           absolute = bc_num(measurement, "tolerance_abs");
    if (reference &&
        (json_object_is_type(reference, json_type_int) ||
         json_object_is_type(reference, json_type_double)) &&
        isfinite(expected) && isfinite(percent) && isfinite(absolute) && percent >= 0 &&
        percent <= 100 && absolute >= 0) {
        /* Evite arredondar o produto antes da divisão, inclusive em 50% e 100%.
         * Sete bits extras de expoente comportam o fator máximo de 100. */
        const double magnitude = fabs(expected);
#if LDBL_MAX_EXP >= DBL_MAX_EXP + 7
        const double relative = (double)((long double)magnitude * percent / 100.0L);
#else
        const double relative = magnitude * (percent / 100.0);
#endif
        const double tolerance = fmax(relative, absolute);
        /* Desconte primeiro a maior parcela para preservar o menor desvio.
         * Sinais iguais exigem maior <= menor + margem. Com sinais opostos,
         * a soma das magnitudes é que precisa caber na margem. */
        const double measured = fabs(value);
        const double larger = fmax(magnitude, measured);
        const double smaller = fmin(magnitude, measured);
        const int same_sign = (value < 0.0) == (expected < 0.0);
        const int inside =
            isfinite(value) &&
            (same_sign ? larger - fmax(smaller, tolerance) <= fmin(smaller, tolerance)
                       : larger <= tolerance && smaller <= tolerance - larger);
        verdict = inside ? "pass" : "fail";
        snprintf(criterion, sizeof criterion, "%.6g ± %.3g %s", expected, tolerance,
                 bc_str(measurement, "unit"));
    }
    json_object *low = NULL, *high = NULL;
    int has_low = json_object_object_get_ex(measurement, "expected_min", &low);
    int has_high = json_object_object_get_ex(measurement, "expected_max", &high);
    if (low && high &&
        (json_object_is_type(low, json_type_double) || json_object_is_type(low, json_type_int)) &&
        (json_object_is_type(high, json_type_double) || json_object_is_type(high, json_type_int)) &&
        isfinite(json_object_get_double(low)) && isfinite(json_object_get_double(high)) &&
        json_object_get_double(low) <= json_object_get_double(high)) {
        double minimum = json_object_get_double(low), maximum = json_object_get_double(high);
        verdict = value >= minimum && value <= maximum ? "pass" : "fail";
        snprintf(criterion, sizeof criterion, bs_text("%.6g a %.6g %s"), minimum, maximum,
                 bc_str(measurement, "unit"));
    }
    json_object *comparison = NULL, *protocol = NULL;
    int has_comparison = json_object_object_get_ex(measurement, "byte_comparison", &comparison);
    int has_protocol = json_object_object_get_ex(measurement, "communication_valid", &protocol);
    if (has_comparison && !json_object_is_type(comparison, json_type_boolean)) {
        verdict = "none";
        snprintf(criterion, sizeof criterion, "%s",
                 bs_text("Indicador de comparação de bytes inválido"));
    } else if (json_object_get_boolean(comparison)) {
        uint8_t expected_bytes[BC_COMM_MAX], received[BC_COMM_MAX], mask[BC_COMM_MAX];
        size_t n = 0, r = 0, m = 0;
        int valid = read_byte_field(measurement, "expected_bytes", expected_bytes, &n) &&
                    read_byte_field(measurement, "received_bytes", received, &r) && r == n;
        memset(mask, 255, sizeof mask);
        if (json_object_object_get_ex(measurement, "mask_bytes", NULL))
            valid = valid && read_byte_field(measurement, "mask_bytes", mask, &m) && m == n;
        json_object *bits = NULL;
        if (json_object_object_get_ex(measurement, "comparison_bits", &bits)) {
            int64_t count = json_object_get_int64(bits);
            valid = valid && json_object_is_type(bits, json_type_int) && count > 0 &&
                    count <= (int64_t)n * 8 && count > (int64_t)(n - 1) * 8;
            if (valid && count % 8)
                mask[n - 1] &= (uint8_t)((1u << (unsigned)(count % 8)) - 1);
        }
        if (valid) {
            int matched = 1;
            for (size_t i = 0; i < n; i++)
                if ((expected_bytes[i] & mask[i]) != (received[i] & mask[i]))
                    matched = 0;
            verdict = matched ? "pass" : "fail";
            snprintf(criterion, sizeof criterion, bs_text("Comparação de %u bytes com máscara%s"),
                     (unsigned)n, bits ? bs_text(" e comprimento em bits") : "");
        } else {
            verdict = "none";
            snprintf(criterion, sizeof criterion, "%s",
                     bs_text("Comparação de bytes inválida ou incompleta; inconclusivo"));
        }
    }
    /* Receber um quadro válido não comprova que seus dados atendem ao ensaio. */
    else if (json_object_is_type(protocol, json_type_boolean) &&
             json_object_get_boolean(protocol) && !has_reference &&
             ((!has_low && !has_high) || (low && high && json_object_get_double(low) == -DBL_MAX &&
                                          json_object_get_double(high) == DBL_MAX))) {
        verdict = isfinite(value) ? "pass" : "fail";
        snprintf(criterion, sizeof criterion, "%s",
                 isfinite(value) ? bs_text("Resposta válida do protocolo/componente; limites "
                                           "elétricos no critério do ensaio")
                                 : bs_text("Valor de comunicação não finito"));
    }
    if (has_protocol &&
        (!json_object_is_type(protocol, json_type_boolean) || !json_object_get_boolean(protocol))) {
        verdict = "fail";
        snprintf(criterion, sizeof criterion, "%s",
                 bs_text("Protocolo/componente retornou resposta inválida ou incompleta"));
    }
    json_object_object_add(measurement, "verdict", json_object_new_string(verdict));
    json_object_object_add(measurement, "criterion", json_object_new_string(criterion));
}
