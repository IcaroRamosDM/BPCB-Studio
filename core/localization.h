#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* Valores persistidos pelo editor. A ordem também é a do seletor de idioma. */
typedef enum { BS_PT_BR = 0, BS_EN, BS_ES } bs_language;

bs_language bs_current_language(void);
void bs_select_language(bs_language language);
const char *bs_language_tag(void);
int bs_use_language_tag(const char *tag);

/* Somente textos do programa. IDs, nomes, fórmulas, unidades e dados importados
 * passam pelo protocolo sem alterações. O ponteiro retornado nunca é alocado. */
const char *bs_text(const char *source);

#ifdef __cplusplus
}
#endif
