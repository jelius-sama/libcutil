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
    bool is_trimmed = (strcmp(str.data, "Spaces") == 0 && str.len == 6);
    string.destroy(&str);
    return is_trimmed;
}

bool test_sprint() {
    String formatted = string.sprint("Code %d: %s", 200, "OK");
    bool success =
        (strcmp(formatted.data, "Code 200: OK") == 0 && formatted.len == 12);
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

// ============================================================================
// STACK MODULE TESTS
// ============================================================================

// 7. Test Basic Push, Peek, Pop operations and VTable Querying Paths
bool test_stack_basic_and_vtable() {
    int *numbers = NULL;

    // Check empty state using VTable method
    if (!stack.is_empty(numbers))
        return false;
    if (stack.len(numbers) != 0)
        return false;

    // Push elements
    cutil_stack_push(numbers, 69);
    cutil_stack_push(numbers, 420);

    // Verify metadata through VTable selectors
    if (stack.is_empty(numbers))
        return false;
    if (stack.len(numbers) != 2)
        return false;
    if (stack.capacity(numbers) != STACK_INIT_CAPACITY)
        return false;

    // Verify lifo structures
    if (cutil_stack_peek(numbers) != 420)
        return false;
    if (cutil_stack_pop(numbers) != 420)
        return false;
    if (cutil_stack_pop(numbers) != 69)
        return false;

    // Verify cleanup through VTable interface
    stack.free(numbers);
    return true;
}

// 8. Test the alternative Macro Wrapper API entry pathways
bool test_stack_macro_interface() {
    float *floats = NULL;

    // Check empty state using direct macro wrappers
    if (!cutil_stack_is_empty(floats))
        return false;
    if (cutil_stack_len(floats) != 0)
        return false;

    cutil_stack_push(floats, 3.14f);
    cutil_stack_push(floats, 2.71f);

    // Verify metadata shortcuts work identically
    if (cutil_stack_is_empty(floats))
        return false;
    if (cutil_stack_len(floats) != 2)
        return false;
    if (cutil_stack_capacity(floats) != STACK_INIT_CAPACITY)
        return false;

    // Verify value extraction paths
    if (cutil_stack_pop(floats) != 2.71f)
        return false;

    // Clean via direct Macro pathway
    cutil_stack_free(floats);
    return true;
}

// 9. Test dynamic internal allocation resizing boundaries
bool test_stack_growth_capacity() {
    int *stream = NULL;

    // STACK_INIT_CAPACITY is 4; we push 6 items to trigger an automatic scale
    // multiplication up to 8
    for (int i = 0; i < 6; i++) {
        cutil_stack_push(stream, i * 10);
    }

    size_t grown_cap = stack.capacity(stream);
    size_t current_len = stack.len(stream);

    // Ensure state tracks expansion metrics perfectly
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
    printf("          LIBCUTIL          \n");
    printf("============================\n");

    // String Modules
    RUN_TEST(test_new_and_destroy);
    RUN_TEST(test_equals);
    RUN_TEST(test_trim);
    RUN_TEST(test_sprint);
    RUN_TEST(test_fprint);
    RUN_TEST(test_print);

    // Stack Modules
    RUN_TEST(test_stack_basic_and_vtable);
    RUN_TEST(test_stack_macro_interface);
    RUN_TEST(test_stack_growth_capacity);

    printf("============================\n");
    printf("Summary: %d/%d Tests Passed.\n", (tests_run - tests_failed),
           tests_run);

    return (tests_failed == 0) ? 0 : 1;
}
