#include "localization.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *source;
    const char *english;
    const char *spanish;
} translation;

#include "translations/fields.h"
#include "translations/messages.h"
#include "translations/diagnostics.h"

/* A fila de trabalho lê o idioma sem consultar preferências nem tocar no FLTK. */
static _Atomic(bs_language) selected = BS_PT_BR;
static const char *const tags[] = {"pt-BR", "en", "es"};

bs_language bs_current_language(void) {
    return atomic_load(&selected);
}

void bs_select_language(bs_language language) {
    if (language == BS_PT_BR || language == BS_EN || language == BS_ES)
        atomic_store(&selected, language);
}

const char *bs_language_tag(void) {
    return tags[bs_current_language()];
}

int bs_use_language_tag(const char *tag) {
    for (size_t i = 0; tag && i < sizeof tags / sizeof *tags; i++) {
        if (!strcmp(tag, tags[i])) {
            bs_select_language((bs_language)i);
            return 0;
        }
    }
    return -1;
}

static int compare_source(const void *source, const void *entry) {
    return strcmp(source, ((const translation *)entry)->source);
}

const char *bs_text(const char *source) {
    const bs_language language = bs_current_language();
    if (!source || language == BS_PT_BR)
        return source;

    /* As tabelas são ordenadas em UTF-8 e verificadas pela suíte. As mensagens
     * de diagnóstico são traduzidas antes de inserir nomes e valores do projeto. */
    static const struct {
        const translation *entries;
        size_t count;
    } tables[] = {{fields, sizeof fields / sizeof *fields},
                  {messages, sizeof messages / sizeof *messages},
                  {diagnostics, sizeof diagnostics / sizeof *diagnostics}};

    for (size_t i = 0; i < sizeof tables / sizeof *tables; i++) {
        const translation *row =
            bsearch(source, tables[i].entries, tables[i].count, sizeof *row, compare_source);
        if (row)
            return language == BS_EN ? row->english : row->spanish;
    }
    return source;
}
