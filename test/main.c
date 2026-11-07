#include <assert.h>
#include <cutil.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int tests_run = 0;
static int tests_failed = 0;

#define RUN_TEST(test_func)                                                    \
    do {                                                                       \
        printf("Running %s... ", #test_func);                                  \
        tests_run++;                                                           \
        if (test_func()) {                                                     \
            printf("\033[32mPASSED\033[0m\n");                                 \
        } else {                                                               \
            printf("\033[31mFAILED\033[0m\n");                                 \
            tests_failed++;                                                    \
        }                                                                      \
    } while (0)

// ============================================================================
// STRING MODULE TESTS
// ============================================================================

bool test_new_and_destroy() {
    String str = string.new("Hello");
    if (str.data == NULL || str.len != 5)
        return false;
    if (strcmp(str.data, "Hello") != 0)
        return false;
    string.destroy(&str);
    if (str.data != NULL || str.len != 0)
        return false;
    return true;
}

bool test_equals() {
    String s1 = string.new("Apple");
    String s2 = string.new("Apple");
    String s3 = string.new("Banana");
    bool match = string.equals(&s1, &s2);
    bool mismatch = string.equals(&s1, &s3);
    string.destroy(&s1);
    string.destroy(&s2);
    string.destroy(&s3);
    return (match == true && mismatch == false);
}

bool test_trim() {
    String str = string.new("   Spaces   ");
    string.trim(&str);
    bool is_trimmed = (strncmp(str.data, "Spaces", 6) == 0 && str.len == 6);
    string.destroy(&str);
    return is_trimmed;
}

bool test_sprint() {
    String formatted = string.sprint("Code %d: %s", 200, "OK");
    bool success = (strncmp(formatted.data, "Code 200: OK", 12) == 0 &&
                    formatted.len == 12);
    string.destroy(&formatted);
    return success;
}

bool test_fprint() {
    FILE *tmp = fopen("test_output.txt", "w+");
    if (!tmp)
        return false;
    string.fprint(tmp, "Testing fprint %d", 42);
    rewind(tmp);
    char buffer[50] = {0};
    fgets(buffer, sizeof(buffer), tmp);
    fclose(tmp);
    remove("test_output.txt");
    return (strcmp(buffer, "Testing fprint 42") == 0);
}

bool test_print() {
    String greeting = string.new("Visual Check Only");
    printf("\n[Visual Audit Start]\n");
    string.print("Custom formatting print: %S\nHere are some funny numbers for "
                 "you %d, %d, %d ...\nAnd some C char array \"%s\" ... \n",
                 greeting, 69, 420, 1337, "Hello, World");
    printf("[Visual Audit End]\n=> ");
    string.destroy(&greeting);
    return true;
}

bool test_has_prefix() {
    String str = string.new("Bearer token123");
    String prefix1 = string.new("Bearer ");
    String prefix2 = string.new("Basic ");

    // Standard check
    bool match1 = string.has_prefix(&str, &prefix1, CUTIL_STRF_NONE);
    bool match2 = string.has_prefix(&str, &prefix2, CUTIL_STRF_NONE);

    // C-String flag check
    bool match3 = string.has_prefix(&str, "Bearer ", CUTIL_STRF_CSTR);

    string.destroy(&str);
    string.destroy(&prefix1);
    string.destroy(&prefix2);

    return match1 && !match2 && match3;
}

bool test_has_suffix() {
    String str = string.new("report_final.pdf");
    String suffix1 = string.new(".pdf");
    String suffix2 = string.new(".txt");

    bool match1 = string.has_suffix(&str, &suffix1, CUTIL_STRF_NONE);
    bool match2 = string.has_suffix(&str, &suffix2, CUTIL_STRF_NONE);
    bool match3 = string.has_suffix(&str, ".pdf", CUTIL_STRF_CSTR);

    string.destroy(&str);
    string.destroy(&suffix1);
    string.destroy(&suffix2);

    return match1 && !match2 && match3;
}

bool test_cut_prefix() {
    String str = string.new("Bearer token123");

    // 1. In-place CSTR cut
    bool cut1 = string.cut_prefix(&str, "Bearer ", CUTIL_STRF_CSTR);
    bool check1 =
        cut1 && (strncmp(str.data, "token123", 8) == 0) && str.len == 8;

    // 2. Write-out cut + Free (arg2 acts as both search term and output
    // destination)
    String search_and_out = string.new("tok");
    bool cut2 = string.cut_prefix(
        &str, &search_and_out, CUTIL_STRF_PRESERVE_SOURCE | CUTIL_STRF_CONSUME);

    // Original str should be untouched, search_and_out should be overwritten
    // with remainder "en123"
    bool check2 = cut2 && (strncmp(str.data, "token123", 8) == 0) &&
                  (strncmp(search_and_out.data, "en123", 5) == 0);

    string.destroy(&str);
    string.destroy(&search_and_out);

    return check1 && check2;
}

bool test_cut_suffix() {
    String str = string.new("image_001.png");

    // 1. In-place CSTR cut
    bool cut1 = string.cut_suffix(&str, ".png", CUTIL_STRF_CSTR);
    bool check1 =
        cut1 && (strncmp(str.data, "image_001", 9) == 0) && str.len == 9;

    // 2. Write-out cut + Free
    String search_and_out = string.new("_001");
    bool cut2 = string.cut_suffix(
        &str, &search_and_out, CUTIL_STRF_PRESERVE_SOURCE | CUTIL_STRF_CONSUME);

    // Original str remains "image_001", search_and_out receives the front
    // remainder "image"
    bool check2 = cut2 && (strncmp(str.data, "image_001", 9) == 0) &&
                  (strncmp(search_and_out.data, "image", 5) == 0);

    string.destroy(&str);
    string.destroy(&search_and_out);

    return check1 && check2;
}

// ============================================================================
// STACK MODULE TESTS
// ============================================================================

bool test_stack_basic_and_vtable() {
    int *numbers = NULL;

    if (!stack.is_empty(numbers))
        return false;
    if (stack.len(numbers) != 0)
        return false;

    cutil_stack_push(numbers, 69);
    cutil_stack_push(numbers, 420);

    if (stack.is_empty(numbers))
        return false;
    if (stack.len(numbers) != 2)
        return false;
    if (stack.capacity(numbers) != STACK_INIT_CAPACITY)
        return false;

    if (cutil_stack_peek(numbers) != 420)
        return false;
    if (cutil_stack_pop(numbers) != 420)
        return false;
    if (cutil_stack_pop(numbers) != 69)
        return false;

    stack.free(numbers);
    return true;
}

bool test_stack_macro_interface() {
    float *floats = NULL;

    if (!cutil_stack_is_empty(floats))
        return false;
    if (cutil_stack_len(floats) != 0)
        return false;

    cutil_stack_push(floats, 3.14f);
    cutil_stack_push(floats, 2.71f);

    if (cutil_stack_is_empty(floats))
        return false;
    if (cutil_stack_len(floats) != 2)
        return false;
    if (cutil_stack_capacity(floats) != STACK_INIT_CAPACITY)
        return false;

    if (cutil_stack_pop(floats) != 2.71f)
        return false;

    cutil_stack_free(floats);
    return true;
}

bool test_stack_growth_capacity() {
    int *stream = NULL;

    for (int i = 0; i < 6; i++) {
        cutil_stack_push(stream, i * 10);
    }

    size_t grown_cap = stack.capacity(stream);
    size_t current_len = stack.len(stream);

    if (current_len != 6) {
        stack.free(stream);
        return false;
    }
    if (grown_cap != (STACK_INIT_CAPACITY * 2)) {
        stack.free(stream);
        return false;
    }

    stack.free(stream);
    return true;
}

// ============================================================================
// RESULT MODULE TESTS
// ============================================================================

bool test_result_ok_num() {
    Result res = result.ok_num(420);

    bool check1 = result.is_ok(&res);
    bool check2 = !result.is_err(&res);
    bool check3 = (result.unwrap_num(&res) == 420);
    bool check4 = (result.expect_num(&res, "Should not panic") == 420);

    result.destroy(&res); // Safe to call on OK (does nothing)
    return check1 && check2 && check3 && check4;
}

bool test_result_ok_ptr() {
    int dummy_val = 69;
    Result res = result.ok_ptr(&dummy_val);

    bool check1 = result.is_ok(&res);
    bool check2 = (result.unwrap_ptr(&res) == &dummy_val);
    bool check3 = (*(int *)result.expect_ptr(&res, "Should not panic") == 69);

    result.destroy(&res);
    return check1 && check2 && check3;
}

bool test_result_err() {
    Result res = result.err("File not found");

    bool check1 = !result.is_ok(&res);
    bool check2 = result.is_err(&res);

    // Verify the error string was properly allocated
    bool check3 = (res.error.data != NULL) && (res.error.len == 14) &&
                  (strncmp(res.error.data, "File not found", 14) == 0);

    result.destroy(&res); // MUST be called to free the error string

    // Verify destruction worked
    bool check4 = (res.error.data == NULL && res.error.len == 0);

    return check1 && check2 && check3 && check4;
}

static Result _helper_returns_ok() { return result.ok_num(10); }

static Result _helper_returns_err() { return result.err("Simulated failure"); }

static Result _helper_try_macro_success_path() {
    intptr_t val;
    // Should extract 10 and continue execution
    CUTIL_RESULT_TRY_NUM(val, _helper_returns_ok());
    return result.ok_num(val * 2);
}

static Result _helper_try_macro_fail_path() {
    intptr_t val;
    // Should immediately return the Error Result to the caller
    CUTIL_RESULT_TRY_NUM(val, _helper_returns_err());
    return result.ok_num(999); // This line should NEVER execute
}

bool test_result_try_macros() {
    // 1. Test success path
    Result res_ok = _helper_try_macro_success_path();
    bool check1 = result.is_ok(&res_ok) && (result.unwrap_num(&res_ok) == 20);
    result.destroy(&res_ok);

    // 2. Test early-return failure path
    Result res_err = _helper_try_macro_fail_path();
    bool check2 = result.is_err(&res_err) &&
                  (strncmp(res_err.error.data, "Simulated failure", 17) == 0);
    result.destroy(&res_err);

    return check1 && check2;
}

bool test_result_unwrap_panic() {
    // Flush stdout/stderr before forking so we don't get duplicate prints
    fflush(stdout);
    fflush(stderr);

    pid_t pid = fork();

    if (pid < 0) {
        // Fork failed
        return false;
    } else if (pid == 0) {
        /* CHILD PROCESS */
        // Redirect stderr to /dev/null if you don't want the panic message
        // cluttering your test output. Remove this if you want to see the
        // error!
        freopen("/dev/null", "w", stderr);

        Result res = result.err("Expected Panic");

        // This should trigger abort() and terminate the child
        result.unwrap_num(&res);

        // If we reach here, the unwrap failed to abort!
        exit(0);
    } else {
        /* PARENT PROCESS */
        int status;
        waitpid(pid, &status, 0);

        // Verify the child did NOT exit normally
        if (WIFEXITED(status)) {
            return false;
        }

        // Verify the child was terminated by a signal
        if (WIFSIGNALED(status)) {
            // Verify the signal was SIGABRT (caused by abort())
            return WTERMSIG(status) == SIGABRT;
        }
    }

    return false;
}

// ============================================================================
// MAIN RUNNER ENTRYPOINT
// ============================================================================

int main() {
    printf("============================\n");
    printf("        LIBCUTIL          \n");
    printf("============================\n");

    // String Module
    RUN_TEST(test_new_and_destroy);
    RUN_TEST(test_equals);
    RUN_TEST(test_trim);
    RUN_TEST(test_sprint);
    RUN_TEST(test_fprint);
    RUN_TEST(test_print);
    RUN_TEST(test_has_prefix);
    RUN_TEST(test_has_suffix);
    RUN_TEST(test_cut_prefix);
    RUN_TEST(test_cut_suffix);

    // Stack Module
    RUN_TEST(test_stack_basic_and_vtable);
    RUN_TEST(test_stack_macro_interface);
    RUN_TEST(test_stack_growth_capacity);

    // Error Module
    RUN_TEST(test_result_ok_num);
    RUN_TEST(test_result_ok_ptr);
    RUN_TEST(test_result_err);
    RUN_TEST(test_result_try_macros);
    RUN_TEST(test_result_unwrap_panic);

    printf("============================\n");
    printf("Summary: %d/%d Tests Passed.\n", (tests_run - tests_failed),
           tests_run);

    return (tests_failed == 0) ? 0 : 1;
}
