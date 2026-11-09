#include <cutil.h>

// Create a success result holding a pointer (String*, struct*, etc.)
static inline Result cutil_result_ok_ptr(void *ptr) {
    Result r;
    r.is_ok = true;
    r.value.ptr = ptr;
    r.error = (String){NULL, 0};
    return r;
}

// Create a success result holding a number (int, size_t, etc.)
static inline Result cutil_result_ok_num(intptr_t num) {
    Result r;
    r.is_ok = true;
    r.value.num = num;
    r.error = (String){NULL, 0};
    return r;
}

static inline Result cutil_result_ok_str(String str) {
    Result r;
    r.is_ok = true;
    r.value.str = str;
    r.error = (String){NULL, 0};
    return r;
}

// Create an error result using a standard C-string
static inline Result cutil_result_err(const char *msg) {
    Result r;
    r.is_ok = false;
    r.value.ptr = NULL;
    r.error = string.new(msg);
    return r;
}

// Frees the error string if present.
static inline void cutil_result_destroy(Result *res) {
    if (res && !res->is_ok) {
        string.destroy(&res->error);
    }
}

static inline bool cutil_result_is_ok(const Result *res) {
    return res && res->is_ok;
}

static inline bool cutil_result_is_err(const Result *res) {
    return res && !res->is_ok;
}

// Internal panic helper
static inline void _cutil_result_panic(const Result *res, const char *prefix) {
    if (res->error.len > 0) {
        string.fprint(stderr, "FATAL [%s]: %S\n", prefix, res->error);
    } else {
        fprintf(stderr, "FATAL [%s]: Unknown error\n", prefix);
    }
    abort(); // Instantly crash
}

static inline void *cutil_result_unwrap_ptr(const Result *res) {
    if (!res->is_ok)
        _cutil_result_panic(res, "unwrap_ptr");
    return res->value.ptr;
}

static inline intptr_t cutil_result_unwrap_num(const Result *res) {
    if (!res->is_ok)
        _cutil_result_panic(res, "unwrap_num");
    return res->value.num;
}

static inline String cutil_result_unwrap_str(const Result *res) {
    if (!res->is_ok)
        _cutil_result_panic(res, "unwrap_str");
    return res->value.str;
}

static inline void *cutil_result_expect_ptr(const Result *res,
                                            const char *msg) {
    if (!res->is_ok)
        _cutil_result_panic(res, msg);
    return res->value.ptr;
}

static inline intptr_t cutil_result_expect_num(const Result *res,
                                               const char *msg) {
    if (!res->is_ok)
        _cutil_result_panic(res, msg);
    return res->value.num;
}

static inline String cutil_result_expect_str(const Result *res,
                                             const char *msg) {
    if (!res->is_ok)
        _cutil_result_panic(res, msg);
    return res->value.str;
}

const cutil_result_namespace result = {
    .ok_ptr = cutil_result_ok_ptr,
    .ok_num = cutil_result_ok_num,
    .ok_str = cutil_result_ok_str,
    .err = cutil_result_err,
    .destroy = cutil_result_destroy,
    .is_ok = cutil_result_is_ok,
    .is_err = cutil_result_is_err,
    .unwrap_ptr = cutil_result_unwrap_ptr,
    .unwrap_num = cutil_result_unwrap_num,
    .unwrap_str = cutil_result_unwrap_str,
    .expect_ptr = cutil_result_expect_ptr,
    .expect_num = cutil_result_expect_num,
    .expect_str = cutil_result_expect_str,
};
