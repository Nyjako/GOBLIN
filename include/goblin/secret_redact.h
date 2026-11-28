/*
    GOBLIN by Kacper Tucholski
    https://github.com/Nyjako/GOBLIN

    secret_redact.h — turn a secret (API key, token, password) into a
    short, safe-to-log stand-in: never the secret itself, just enough
    (its length, and a few leading/trailing characters for longer ones)
    to tell at a glance which key is in play.
*/

#ifndef GOBLIN_SECRET_REDACT_H
#define GOBLIN_SECRET_REDACT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
    Writes a NUL-terminated, human-readable stand-in for `secret` into
    `out_buf` (truncated to fit):

      - NULL or empty secret   -> "(not set)"
      - 8 characters or fewer  -> "(N chars, redacted)"
      - longer                 -> "abcd...wxyz (N chars)" (first/last 4)

    NULL out_buf or zero out_buf_size is a no-op.
*/
void goblin_redact_secret(const char *secret, char *out_buf, size_t out_buf_size);

#ifdef __cplusplus
}
namespace goblin {
    static inline void redact_secret(const char *secret, char *out_buf, size_t out_buf_size) { goblin_redact_secret(secret, out_buf, out_buf_size); }
}
#endif

#ifdef GOBLIN_SECRET_REDACT_IMPLEMENTATION

#include <stdio.h>
#include <string.h>

void goblin_redact_secret(const char *secret, char *out_buf, size_t out_buf_size)
{
    if (!out_buf || out_buf_size == 0) return;

    if (!secret || !secret[0]) {
        snprintf(out_buf, out_buf_size, "(not set)");
        return;
    }

    size_t len = strlen(secret);
    if (len <= 8) {
        snprintf(out_buf, out_buf_size, "(%zu chars, redacted)", len);
        return;
    }

    snprintf(out_buf, out_buf_size, "%.4s...%s (%zu chars)", secret, secret + len - 4, len);
}

#endif /* GOBLIN_SECRET_REDACT_IMPLEMENTATION */

#endif /* GOBLIN_SECRET_REDACT_H */
