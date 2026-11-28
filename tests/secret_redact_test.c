#include <assert.h>
#include <stdio.h>
#include <string.h>

#define GOBLIN_SECRET_REDACT_IMPLEMENTATION
#include "../include/goblin/secret_redact.h"

static void test_not_set(void)
{
    char buf[64];

    goblin_redact_secret(NULL, buf, sizeof(buf));
    assert(strcmp(buf, "(not set)") == 0);

    goblin_redact_secret("", buf, sizeof(buf));
    assert(strcmp(buf, "(not set)") == 0);
}

static void test_short_secret_is_fully_redacted(void)
{
    char buf[64];

    goblin_redact_secret("ab", buf, sizeof(buf));
    assert(strcmp(buf, "(2 chars, redacted)") == 0);

    /* exactly 8 chars is still the "too short to show any of it" case */
    goblin_redact_secret("12345678", buf, sizeof(buf));
    assert(strcmp(buf, "(8 chars, redacted)") == 0);
}

static void test_long_secret_shows_first_and_last_four(void)
{
    char buf[64];

    /* 9 chars is the first length that crosses into "long enough to show
     * a few characters from each end" */
    goblin_redact_secret("123456789", buf, sizeof(buf));
    assert(strcmp(buf, "1234...6789 (9 chars)") == 0);

    goblin_redact_secret("sk-ABCDEFGHIJKL1234", buf, sizeof(buf));
    assert(strcmp(buf, "sk-A...1234 (19 chars)") == 0);
}

static void test_truncates_to_fit_out_buf(void)
{
    /* Too small to hold the full result - must still come back
     * NUL-terminated and never overrun the buffer. */
    char buf[6];
    goblin_redact_secret("123456789", buf, sizeof(buf));
    assert(strlen(buf) < sizeof(buf));
}

static void test_null_or_zero_out_buf_is_noop(void)
{
    char buf[8] = "canary";

    goblin_redact_secret("secret", NULL, sizeof(buf));
    goblin_redact_secret("secret", buf, 0);
    assert(strcmp(buf, "canary") == 0);
}

int main(void)
{
    test_not_set();
    test_short_secret_is_fully_redacted();
    test_long_secret_shows_first_and_last_four();
    test_truncates_to_fit_out_buf();
    test_null_or_zero_out_buf_is_noop();

    puts("secret_redact tests passed");
    return 0;
}
