#pragma once
#include "studio.h"

/* Recebe a representação final já conferida por bs_save_project. */
bs_save_status bs_write_project_copy(json_object *project, const char *source,
                                     const char *destination, const char *directory,
                                     bc_error *error);
