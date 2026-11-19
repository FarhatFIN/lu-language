#ifndef LU_FRONTEND_H
#define LU_FRONTEND_H

#include <stddef.h>

/* Validate Lu source and lower it to the compiler's internal representation.
   Returns a malloc'd buffer on success, or NULL with a diagnostic in err.
   Every source file, including library files, must begin with the Lu marker. */
char *lu_lower(const char *path, const char *src, char *err, size_t errcap);

#endif /* LU_FRONTEND_H */
