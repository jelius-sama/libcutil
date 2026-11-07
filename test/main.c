#include <assert.h>
#include <cutil.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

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
// MAIN RUNNER ENTRYPOINT
// ============================================================================

int main() {
    printf("============================\n");
    printf("        LIBCUTIL          \n");
    printf("============================\n");

    // String Modules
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

    // Stack Modules
    RUN_TEST(test_stack_basic_and_vtable);
    RUN_TEST(test_stack_macro_interface);
    RUN_TEST(test_stack_growth_capacity);

    printf("============================\n");
    printf("Summary: %d/%d Tests Passed.\n", (tests_run - tests_failed),
           tests_run);

    return (tests_failed == 0) ? 0 : 1;
}
