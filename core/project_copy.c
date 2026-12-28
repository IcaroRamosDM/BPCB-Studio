#define _XOPEN_SOURCE 700
#include "project_copy.h"
#include <glib.h>
#include <glib/gstdio.h>
#include <errno.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

/* Crie o nome definitivo só após ter gravado o arquivo inteiro. Um destino
 * criado entre a escolha do nome e a gravação nunca deve ser substituído. */
static int publish_new(const char *temporary, const char *destination, bc_error *error) {
#ifdef _WIN32
    gunichar2 *from = g_utf8_to_utf16(temporary, -1, NULL, NULL, NULL);
    gunichar2 *to = g_utf8_to_utf16(destination, -1, NULL, NULL, NULL);
    int ok = from && to && CreateHardLinkW((LPCWSTR)to, (LPCWSTR)from, NULL);
    g_free(from);
    g_free(to);
#else
    int ok = link(temporary, destination) == 0;
#endif
    if (!ok)
        return bc_fail(error, "Não foi possível criar a cópia. Escolha outro nome ou pasta.");
    return 0;
}

static int regular_folder(const char *path) {
    struct stat st;
    return lstat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static int same_content(const char *source, const char *destination, bc_error *error) {
    char expected[65], actual[65];
    return bc_sha_file(source, expected, error) == 0 &&
           bc_sha_file(destination, actual, error) == 0 && !strcmp(expected, actual);
}

/* Os documentos do Studio são relativos a assets/. Só reutilize um nome já
 * presente quando ambos os arquivos corresponderem byte por byte. */
static bs_save_status copy_document(const char *relative, const char *source_dir,
                                    const char *destination_dir, const char *staging,
                                    GPtrArray *created, bc_error *error) {
    char source[4096], destination[4096], temporary[4096];
    const char *extension = strrchr(relative, '.');
    if (!extension || (strcasecmp(extension, ".pdf") && strcasecmp(extension, ".svg")) ||
        strncmp(relative, "assets/", 7) || !bc_safe_path(relative) || strchr(relative + 7, '/') ||
        strchr(relative + 7, '\\') ||
        bc_path(source, sizeof source, source_dir, relative + 7, error) < 0 ||
        bc_path(destination, sizeof destination, destination_dir, relative + 7, error) < 0 ||
        bc_path(temporary, sizeof temporary, staging, relative + 7, error) < 0) {
        bc_fail(error, "Caminho de documento inválido.");
        return BS_SAVE_DOCUMENTS;
    }
    struct stat st;
    if (lstat(source, &st) < 0 || !S_ISREG(st.st_mode)) {
        bc_fail(error, "Não foi possível localizar o documento %s.", relative);
        return BS_SAVE_DOCUMENTS;
    }
    if (lstat(destination, &st) == 0) {
        if (S_ISREG(st.st_mode) && same_content(source, destination, error))
            return BS_SAVE_OK;
        bc_fail(error, "A pasta de destino já contém outro documento com o mesmo nome.");
        return BS_SAVE_DESTINATION;
    }
    if (errno != ENOENT)
        return BS_SAVE_DESTINATION;
    if (bs_copy(source, temporary, error) < 0 || !same_content(source, temporary, error)) {
        g_unlink(temporary);
        bc_fail(error, "Não foi possível copiar o documento %s.", relative);
        return BS_SAVE_DOCUMENTS;
    }
    if (publish_new(temporary, destination, error) < 0) {
        g_unlink(temporary);
        return BS_SAVE_DESTINATION;
    }
    g_ptr_array_add(created, g_strdup(destination));
    return BS_SAVE_OK;
}

static void finish_documents(GPtrArray *created, const char *staging, int success) {
    for (guint i = 0; i < created->len; i++) {
        const char *destination = g_ptr_array_index(created, i);
        char *name = g_path_get_basename(destination);
        char *temporary = g_build_filename(staging, name, NULL);
        /* Em caso de falha, remova somente os vínculos que acabamos de criar. */
        struct stat before, current;
        if (!success && lstat(temporary, &before) == 0 && lstat(destination, &current) == 0 &&
            before.st_dev == current.st_dev && before.st_ino == current.st_ino)
            g_unlink(destination);
        g_unlink(temporary);
        g_free(temporary);
        g_free(name);
    }
    g_ptr_array_free(created, TRUE);
}

bs_save_status bs_write_project_copy(json_object *project, const char *source,
                                     const char *destination, const char *directory,
                                     bc_error *error) {
    char *original = g_canonicalize_filename(source, NULL);
    char *candidate = g_canonicalize_filename(destination, NULL);
    int same_path = *source && !strcmp(original, candidate);
    g_free(original);
    g_free(candidate);
    struct stat st;
    if (same_path || lstat(destination, &st) == 0 || errno != ENOENT) {
        bc_fail(error, "Escolha um nome de arquivo novo para a cópia.");
        return BS_SAVE_DESTINATION;
    }
    char staging[4096], file[4096];
    if (bc_path(staging, sizeof staging, directory, ".studio-XXXXXX", error) < 0 ||
        !g_mkdtemp(staging)) {
        bc_fail(error, "Não foi possível preparar a pasta de destino.");
        return BS_SAVE_DESTINATION;
    }
    bs_save_status status = BS_SAVE_DESTINATION;
    char *source_root = g_path_get_dirname(source);
    char *source_dir = g_build_filename(source_root, "assets", NULL);
    char *target_dir = g_build_filename(directory, "assets", NULL);
    GPtrArray *created = g_ptr_array_new_with_free_func(g_free);
    int new_folder = 0;
    json_object *documents = bc_get(project, "documents");
    if (bc_path(file, sizeof file, staging, "project.bpcb", error) < 0) {
        file[0] = 0;
        goto done;
    }
    if (bc_write_json(file, project, error) < 0)
        goto done;
    if (json_object_array_length(documents)) {
        if (!*source || !regular_folder(source_dir)) {
            bc_fail(error, "Confira a pasta de documentos do projeto original.");
            status = BS_SAVE_DOCUMENTS;
            goto done;
        }
        new_folder = g_mkdir(target_dir, 0700) == 0;
        if (!new_folder && !regular_folder(target_dir)) {
            bc_fail(error, "A pasta de destino não aceita os documentos.");
            goto done;
        }
        for (size_t i = 0; i < json_object_array_length(documents); i++) {
            const char *relative = bc_str(json_object_array_get_idx(documents, i), "file");
            status = copy_document(relative, source_dir, target_dir, staging, created, error);
            if (status != BS_SAVE_OK)
                goto done;
        }
    }
    status = publish_new(file, destination, error) == 0 ? BS_SAVE_OK : BS_SAVE_DESTINATION;
done:
    finish_documents(created, staging, status == BS_SAVE_OK);
    if (new_folder && status != BS_SAVE_OK)
        g_rmdir(target_dir);
    if (*file)
        g_unlink(file);
    g_rmdir(staging);
    g_free(target_dir);
    g_free(source_dir);
    g_free(source_root);
    return status;
}
