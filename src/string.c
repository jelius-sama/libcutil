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

// Trim leading whitespace (modifies in-place)
static inline void cutil_string_trim_prefix(String *str) {
    if (!str || !str->data || str->len == 0)
        return;

    size_t start = 0;
    while (start < str->len && isspace((unsigned char)str->data[start])) {
        start++;
    }

    if (start > 0) {
        str->len -= start;
        // Shift remaining data to the front
        memmove(str->data, str->data + start, str->len);
    }
}

// Trim trailing whitespace (modifies in-place)
static inline void cutil_string_trim_suffix(String *str) {
    if (!str || !str->data || str->len == 0)
        return;

    size_t end = str->len;
    while (end > 0 && isspace((unsigned char)str->data[end - 1])) {
        end--;
    }

    // Just shrink the length, no moving needed
    str->len = end;
}

// Trim both leading and trailing whitespace
static inline void cutil_string_trim(String *str) {
    cutil_string_trim_prefix(str);
    cutil_string_trim_suffix(str);
}

static inline bool cutil_string_has_prefix(const String *str, void *arg2,
                                           StringFlags flags) {
    bool is_cstr = (flags & CUTIL_STRF_CSTR) != 0;

    const char *search_data = NULL;
    size_t search_len = 0;

    if (is_cstr) {
        search_data = (const char *)arg2;
        search_len = search_data ? strlen(search_data) : 0;
    } else if (arg2) {
        String *search_str = (String *)arg2;
        search_data = search_str->data;
        search_len = search_str->len;
    }

    bool match =
        (str && str->len >= search_len) &&
        (search_len == 0 || memcmp(str->data, search_data, search_len) == 0);

    if (flags & CUTIL_STRF_CONSUME) {
        if (is_cstr) {
            free(arg2);
        } else {
            cutil_string_destroy((String *)arg2);
        }
    }

    return match;
}

static inline bool cutil_string_has_suffix(const String *str, void *arg2,
                                           StringFlags flags) {
    bool is_cstr = (flags & CUTIL_STRF_CSTR) != 0;

    const char *search_data = NULL;
    size_t search_len = 0;

    if (is_cstr) {
        search_data = (const char *)arg2;
        search_len = search_data ? strlen(search_data) : 0;
    } else if (arg2) {
        String *s = (String *)arg2;
        search_data = s->data;
        search_len = s->len;
    }

    bool match = (str && str->len >= search_len) &&
                 (search_len == 0 || memcmp(str->data + str->len - search_len,
                                            search_data, search_len) == 0);

    if (flags & CUTIL_STRF_CONSUME) {
        if (is_cstr) {
            free(arg2);
        } else {
            cutil_string_destroy((String *)arg2);
        }
    }

    return match;
}

static inline bool cutil_string_cut_prefix(String *str, void *arg2,
                                           StringFlags flags) {
    bool is_cstr = (flags & CUTIL_STRF_CSTR) != 0;
    bool write_out = (flags & CUTIL_STRF_PRESERVE_SOURCE) != 0;

    if (write_out && is_cstr)
        return false;

    const char *search_data = NULL;
    size_t search_len = 0;

    if (is_cstr) {
        search_data = (const char *)arg2;
        search_len = search_data ? strlen(search_data) : 0;
    } else if (arg2) {
        String *s = (String *)arg2;
        search_data = s->data;
        search_len = s->len;
    }

    bool match = (str && str->len >= search_len && search_len > 0) &&
                 (memcmp(str->data, search_data, search_len) == 0);

    if (match) {
        size_t remainder_len = str->len - search_len;

        if (write_out) {
            String *out_str = (String *)arg2;

            // If requested, free the old buffer before we overwrite it
            if (flags & CUTIL_STRF_CONSUME) {
                cutil_string_destroy(out_str);
            }

            char *new_data = remainder_len > 0 ? malloc(remainder_len) : NULL;
            if (new_data)
                memcpy(new_data, str->data + search_len, remainder_len);

            out_str->data = new_data;
            out_str->len = remainder_len;

            // Claimed the pointer; remove the free flag so we don't destroy it
            // below
            flags &= ~CUTIL_STRF_CONSUME;
        } else {
            str->len = remainder_len;
            if (remainder_len > 0)
                memmove(str->data, str->data + search_len, remainder_len);
        }
    }

    // Inline cleanup
    if (flags & CUTIL_STRF_CONSUME) {
        if (is_cstr) {
            free(arg2);
        } else {
            cutil_string_destroy((String *)arg2);
        }
    }

    return match;
}

static inline bool cutil_string_cut_suffix(String *str, void *arg2,
                                           StringFlags flags) {
    bool is_cstr = (flags & CUTIL_STRF_CSTR) != 0;
    bool write_out = (flags & CUTIL_STRF_PRESERVE_SOURCE) != 0;

    if (write_out && is_cstr)
        return false;

    const char *search_data = NULL;
    size_t search_len = 0;

    if (is_cstr) {
        search_data = (const char *)arg2;
        search_len = search_data ? strlen(search_data) : 0;
    } else if (arg2) {
        String *s = (String *)arg2;
        search_data = s->data;
        search_len = s->len;
    }

    bool match = (str && str->len >= search_len && search_len > 0) &&
                 (memcmp(str->data + str->len - search_len, search_data,
                         search_len) == 0);

    if (match) {
        size_t remainder_len = str->len - search_len;

        if (write_out) {
            String *out_str = (String *)arg2;

            if (flags & CUTIL_STRF_CONSUME) {
                cutil_string_destroy(out_str);
            }

            char *new_data = remainder_len > 0 ? malloc(remainder_len) : NULL;
            if (new_data)
                memcpy(new_data, str->data, remainder_len);

            out_str->data = new_data;
            out_str->len = remainder_len;

            flags &= ~CUTIL_STRF_CONSUME;
        } else {
            str->len = remainder_len;
        }
    }

    // Inline cleanup
    if (flags & CUTIL_STRF_CONSUME) {
        if (is_cstr) {
            free(arg2);
        } else {
            cutil_string_destroy((String *)arg2);
        }
    }

    return match;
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
    cutil_string_destroy(&s); // Clean up the temporary buffer immediately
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
    cutil_string_destroy(&s);
}

static inline Result cutil_string_find(const String *str, void *target,
                                       StringFlags flags) {
    bool is_cstr = (flags & CUTIL_STRF_CSTR) != 0;
    const char *t_data = NULL;
    size_t t_len = 0;

    if (is_cstr) {
        t_data = (const char *)target;
        t_len = t_data ? strlen(t_data) : 0;
    } else if (target) {
        String *s = (String *)target;
        t_data = s->data;
        t_len = s->len;
    }

    Result res;
    if (!str || !str->data || !t_data) {
        res = result.err("Invalid or NULL string input");
    } else if (t_len == 0) {
        res = result.ok_num(0);
    } else if (t_len > str->len) {
        res = result.err("Target substring not found");
    } else {
        bool found = false;
        size_t found_idx = 0;
        size_t limit = str->len - t_len;

        for (size_t i = 0; i <= limit; i++) {
            if (memcmp(str->data + i, t_data, t_len) == 0) {
                found = true;
                found_idx = i;
                break;
            }
        }
        res = found ? result.ok_num((intptr_t)found_idx)
                    : result.err("Target substring not found");
    }

    // Inline cleanup
    if ((flags & CUTIL_STRF_CONSUME) && target) {
        if (is_cstr) {
            free(target);
        } else {
            string.destroy((String *)target);
        }
    }

    return res;
}

static inline Result cutil_string_slice(const String *str, size_t start_idx,
                                        size_t end_idx) {
    if (!str || (!str->data && str->len > 0)) {
        return result.err("Source string is NULL");
    }
    if (start_idx > end_idx || end_idx > str->len) {
        return result.err("Slice indices out of bounds");
    }

    size_t slice_len = end_idx - start_idx;
    String *out = (String *)malloc(sizeof(String));
    if (!out) {
        return result.err("Memory allocation failed for String struct");
    }

    out->data = (char *)malloc(slice_len + 1);
    if (!out->data) {
        free(out);
        return result.err("Memory allocation failed for slice buffer");
    }

    if (slice_len > 0) {
        memcpy(out->data, str->data + start_idx, slice_len);
    }
    out->data[slice_len] =
        '\0'; // Hidden null-terminator for C-API compatibility
    out->len = slice_len;

    return result.ok_ptr(out);
}

static inline Result cutil_string_split(const String *str, void *delimiter,
                                        StringFlags flags) {
    bool is_cstr = (flags & CUTIL_STRF_CSTR) != 0;
    const char *d_data = NULL;
    size_t d_len = 0;

    if (is_cstr) {
        d_data = (const char *)delimiter;
        d_len = d_data ? strlen(d_data) : 0;
    } else if (delimiter) {
        String *s = (String *)delimiter;
        d_data = s->data;
        d_len = s->len;
    }

    if (!str || !str->data || !d_data || d_len == 0) {
        if ((flags & CUTIL_STRF_CONSUME) && delimiter) {
            if (is_cstr)
                free(delimiter);
            else
                string.destroy((String *)delimiter);
        }
        return result.err("Invalid input or empty delimiter for split");
    }

    String *parts = NULL; // Dynamic Stack of String structs
    size_t start = 0;
    size_t i = 0;

    while (i + d_len <= str->len) {
        if (memcmp(str->data + i, d_data, d_len) == 0) {
            size_t part_len = i - start;
            String part;
            part.len = part_len;
            part.data = (char *)malloc(part_len + 1);

            if (!part.data) {
                for (size_t j = 0; j < stack.len(parts); j++)
                    string.destroy(&parts[j]);
                stack.free(parts);
                if (flags & CUTIL_STRF_CONSUME) {
                    if (is_cstr)
                        free(delimiter);
                    else
                        string.destroy((String *)delimiter);
                }
                return result.err("Out of memory during split");
            }

            if (part_len > 0)
                memcpy(part.data, str->data + start, part_len);
            part.data[part_len] = '\0';

            cutil_stack_push(parts, part);
            i += d_len;
            start = i;
        } else {
            i++;
        }
    }

    // Push the trailing segment after the last delimiter
    size_t rem_len = str->len - start;
    String last_part;
    last_part.len = rem_len;
    last_part.data = (char *)malloc(rem_len + 1);
    if (!last_part.data) {
        for (size_t j = 0; j < stack.len(parts); j++)
            string.destroy(&parts[j]);
        stack.free(parts);
        if (flags & CUTIL_STRF_CONSUME) {
            if (is_cstr)
                free(delimiter);
            else
                string.destroy((String *)delimiter);
        }
        return result.err("Out of memory during split");
    }
    if (rem_len > 0)
        memcpy(last_part.data, str->data + start, rem_len);
    last_part.data[rem_len] = '\0';
    cutil_stack_push(parts, last_part);

    // Inline cleanup
    if (flags & CUTIL_STRF_CONSUME) {
        if (is_cstr)
            free(delimiter);
        else
            string.destroy((String *)delimiter);
    }

    return result.ok_ptr(parts);
}

static inline Result cutil_string_join(String *string_stack, void *delimiter,
                                       StringFlags flags) {
    bool is_cstr = (flags & CUTIL_STRF_CSTR) != 0;
    const char *d_data = NULL;
    size_t d_len = 0;

    if (is_cstr) {
        d_data = (const char *)delimiter;
        d_len = d_data ? strlen(d_data) : 0;
    } else if (delimiter) {
        String *s = (String *)delimiter;
        d_data = s->data;
        d_len = s->len;
    }

    if (!d_data && d_len > 0) {
        if ((flags & CUTIL_STRF_CONSUME) && delimiter) {
            if (is_cstr)
                free(delimiter);
            else
                string.destroy((String *)delimiter);
        }
        return result.err("Invalid delimiter for join");
    }

    size_t count = stack.len(string_stack);
    size_t total_len = 0;

    for (size_t i = 0; i < count; i++) {
        total_len += string_stack[i].len;
        if (i + 1 < count) {
            total_len += d_len;
        }
    }

    String *out = (String *)malloc(sizeof(String));
    if (!out) {
        if ((flags & CUTIL_STRF_CONSUME) && delimiter) {
            if (is_cstr)
                free(delimiter);
            else
                string.destroy((String *)delimiter);
        }
        return result.err("Memory allocation failed for String struct");
    }

    out->data = (char *)malloc(total_len + 1);
    if (!out->data) {
        free(out);
        if ((flags & CUTIL_STRF_CONSUME) && delimiter) {
            if (is_cstr)
                free(delimiter);
            else
                string.destroy((String *)delimiter);
        }
        return result.err("Memory allocation failed for join buffer");
    }

    size_t pos = 0;
    for (size_t i = 0; i < count; i++) {
        if (string_stack[i].len > 0) {
            memcpy(out->data + pos, string_stack[i].data, string_stack[i].len);
            pos += string_stack[i].len;
        }
        if (i + 1 < count && d_len > 0) {
            memcpy(out->data + pos, d_data, d_len);
            pos += d_len;
        }
    }
    out->data[total_len] = '\0';
    out->len = total_len;

    // Inline cleanup
    if ((flags & CUTIL_STRF_CONSUME) && delimiter) {
        if (is_cstr)
            free(delimiter);
        else
            string.destroy((String *)delimiter);
    }

    return result.ok_ptr(out);
}

static inline Result cutil_string_replace(const String *str, void *old_sub,
                                          void *new_sub, StringFlags flags) {
    bool is_cstr = (flags & CUTIL_STRF_CSTR) != 0;

    const char *o_data = NULL;
    size_t o_len = 0;
    const char *n_data = NULL;
    size_t n_len = 0;

    if (is_cstr) {
        o_data = (const char *)old_sub;
        o_len = o_data ? strlen(o_data) : 0;
        n_data = (const char *)new_sub;
        n_len = n_data ? strlen(n_data) : 0;
    } else {
        if (old_sub) {
            o_data = ((String *)old_sub)->data;
            o_len = ((String *)old_sub)->len;
        }
        if (new_sub) {
            n_data = ((String *)new_sub)->data;
            n_len = ((String *)new_sub)->len;
        }
    }

    if (!str || !str->data || !o_data || o_len == 0 || !n_data) {
        if (flags & CUTIL_STRF_CONSUME) {
            if (is_cstr) {
                if (old_sub)
                    free(old_sub);
                if (new_sub)
                    free(new_sub);
            } else {
                if (old_sub)
                    string.destroy((String *)old_sub);
                if (new_sub)
                    string.destroy((String *)new_sub);
            }
        }
        return result.err("Invalid arguments or empty target for replace");
    }

    size_t count = 0;
    size_t i = 0;
    while (i + o_len <= str->len) {
        if (memcmp(str->data + i, o_data, o_len) == 0) {
            count++;
            i += o_len;
        } else {
            i++;
        }
    }

    size_t new_total_len = str->len + count * (n_len - o_len);
    String *out = (String *)malloc(sizeof(String));
    if (!out) {
        if (flags & CUTIL_STRF_CONSUME) {
            if (is_cstr) {
                if (old_sub)
                    free(old_sub);
                if (new_sub)
                    free(new_sub);
            } else {
                if (old_sub)
                    string.destroy((String *)old_sub);
                if (new_sub)
                    string.destroy((String *)new_sub);
            }
        }
        return result.err("Memory allocation failed for String struct");
    }

    out->data = (char *)malloc(new_total_len + 1);
    if (!out->data) {
        free(out);
        if (flags & CUTIL_STRF_CONSUME) {
            if (is_cstr) {
                if (old_sub)
                    free(old_sub);
                if (new_sub)
                    free(new_sub);
            } else {
                if (old_sub)
                    string.destroy((String *)old_sub);
                if (new_sub)
                    string.destroy((String *)new_sub);
            }
        }
        return result.err("Memory allocation failed for replace buffer");
    }

    size_t src_pos = 0;
    size_t dst_pos = 0;
    while (src_pos < str->len) {
        if (src_pos + o_len <= str->len &&
            memcmp(str->data + src_pos, o_data, o_len) == 0) {
            if (n_len > 0) {
                memcpy(out->data + dst_pos, n_data, n_len);
                dst_pos += n_len;
            }
            src_pos += o_len;
        } else {
            out->data[dst_pos++] = str->data[src_pos++];
        }
    }
    out->data[new_total_len] = '\0';
    out->len = new_total_len;

    if (flags & CUTIL_STRF_CONSUME) {
        if (is_cstr) {
            if (old_sub)
                free(old_sub);
            if (new_sub)
                free(new_sub);
        } else {
            if (old_sub)
                string.destroy((String *)old_sub);
            if (new_sub)
                string.destroy((String *)new_sub);
        }
    }

    return result.ok_ptr(out);
}

const cutil_string_namespace string = {
    .new = cutil_string_new,
    .destroy = cutil_string_destroy,
    .equals = cutil_string_equals,
    .trim_suffix = cutil_string_trim_suffix,
    .trim_prefix = cutil_string_trim_prefix,
    .trim = cutil_string_trim,
    .has_prefix = cutil_string_has_prefix,
    .has_suffix = cutil_string_has_suffix,
    .cut_prefix = cutil_string_cut_prefix,
    .cut_suffix = cutil_string_cut_suffix,
    .vsprint = string_vsprint,
    .sprint = cutil_string_sprint,
    .fprint = cutil_string_fprint,
    .print = cutil_string_print,
    .split = cutil_string_split,
    .join = cutil_string_join,
    .replace = cutil_string_replace,
    .find = cutil_string_find,
    .slice = cutil_string_slice,
};
