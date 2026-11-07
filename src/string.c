#include <ctype.h>
#include <cutil.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline String cutil_string_new(const char *data) {
    String str = {NULL, 0};
    if (!data)
        return str;

    str.len = strlen(data);
    str.data = malloc(str.len);

    if (str.data) {
        strncpy(str.data, data, str.len);
    }
    return str;
}

static inline void cutil_string_destroy(String *str) {
    if (str && str->data) {
        free(str->data);
        str->data = NULL;
        str->len = 0;
    }
}

static inline bool cutil_string_equals(const String *s1, const String *s2) {
    if (!s1 || !s2)
        return false;
    if (s1->len != s2->len)
        return false;
    if (s1->data == s2->data)
        return true;
    return memcmp(s1->data, s2->data, s1->len) == 0;
}

// Trim leading and trailing whitespace
static inline void cutil_string_trim(String *str) {
    if (!str || !str->data || str->len == 0)
        return;

    size_t start = 0;
    size_t end = str->len;

    // Find first non-whitespace character
    while (start < str->len && isspace((unsigned char)str->data[start])) {
        start++;
    }

    // Find last non-whitespace character
    while (end > start && isspace((unsigned char)str->data[end - 1])) {
        end--;
    }

    size_t new_len = end - start;

    // Shift data to the front if we had leading whitespace
    if (start > 0) {
        memmove(str->data, str->data + start, new_len);
    }

    // Set new null terminator and length
    str->data[new_len] = '\0';
    str->len = new_len;
}

// Internal helper to append raw data to a String dynamically
static inline void string_append(String *str, const char *data, size_t len) {
    if (len == 0)
        return;
    char *new_data = realloc(str->data, str->len + len);
    if (new_data) {
        memcpy(new_data + str->len, data, len);
        str->data = new_data;
        str->len += len;
    }
}

// Core formatting engine mapping standard variadics + %S
static inline String string_vsprint(const char *fmt, va_list args) {
    String result = {NULL, 0};

    while (*fmt) {
        if (*fmt != '%') {
            const char *start = fmt;
            while (*fmt && *fmt != '%')
                fmt++;
            string_append(&result, start, fmt - start);
            continue;
        }

        const char *start = fmt++; // skip '%'
        if (*fmt == '%') {
            string_append(&result, "%", 1);
            fmt++;
            continue;
        }

        // Advance past optional flags, width, precision, modifiers
        while (*fmt && strchr("cdieEfgGosuxXpSn%", *fmt) == NULL) {
            fmt++;
        }

        if (!*fmt) { // Invalid format end
            string_append(&result, start, fmt - start);
            break;
        }

        char specifier = *fmt++;

        // Extract the format token (e.g., "%05d")
        char token[64];
        size_t token_len = fmt - start;
        if (token_len >= sizeof(token))
            token_len = sizeof(token) - 1;
        memcpy(token, start, token_len);
        token[token_len] = '\0';

        if (specifier == 'S') {
            // Intercept custom %S (expects String passed by value)
            String s = va_arg(args, String);
            string_append(&result, s.data, s.len);
        } else if (specifier == 's') {
            // Standard C string
            char *s = va_arg(args, char *);
            int needed = snprintf(NULL, 0, token, s);
            if (needed > 0) {
                char *buf = malloc(needed + 1);
                snprintf(buf, needed + 1, token, s);
                string_append(&result, buf, needed);
                free(buf);
            }
        } else {
            // Numbers and pointers
            char buf[256];
            int written = 0;

            if (strchr("diouxXkc", specifier)) {
                if (strstr(token, "ll")) {
                    written = snprintf(buf, sizeof(buf), token,
                                       va_arg(args, long long));
                } else if (strstr(token, "l")) {
                    written =
                        snprintf(buf, sizeof(buf), token, va_arg(args, long));
                } else {
                    written =
                        snprintf(buf, sizeof(buf), token, va_arg(args, int));
                }
            } else if (strchr("fFeEgGaA", specifier)) {
                written =
                    snprintf(buf, sizeof(buf), token, va_arg(args, double));
            } else if (specifier == 'p') {
                written =
                    snprintf(buf, sizeof(buf), token, va_arg(args, void *));
            }

            if (written > 0) {
                string_append(&result, buf, written);
            }
        }
    }
    return result;
}

// sprint: returns a newly formatted dynamic String
static inline String cutil_string_sprint(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    String s = string_vsprint(fmt, args);
    va_end(args);
    return s;
}

// fprint: writes to a specified file stream without allocating permanent heap
// memory
static inline void cutil_string_fprint(FILE *stream, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    String s = string_vsprint(fmt, args);
    va_end(args);

    // Write directly using byte lengths, no null-terminator needed
    if (s.len > 0) {
        fwrite(s.data, 1, s.len, stream);
    }
    string.destroy(&s); // Clean up the temporary buffer immediately
}

// print: writes directly to stdout
static inline void cutil_string_print(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    String s = string_vsprint(fmt, args);
    va_end(args);

    if (s.len > 0) {
        fwrite(s.data, 1, s.len, stdout);
    }
    string.destroy(&s);
}

const cutil_string_namespace string = {
    .new = cutil_string_new,
    .destroy = cutil_string_destroy,
    .equals = cutil_string_equals,
    .trim = cutil_string_trim,
    .sprint = cutil_string_sprint,
    .fprint = cutil_string_fprint,
    .print = cutil_string_print,
};
