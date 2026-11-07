#include <assert.h>
#include <cutil.h>
#include <stdio.h>
#include <string.h>

// Simple trackers for our test runner reporting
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

// 1. Test: string.new & string.destroy
bool test_new_and_destroy() {
    String str = string.new("Hello");

    // Validate struct parameters
    if (str.data == NULL || str.len != 5)
        return false;
    if (strcmp(str.data, "Hello") != 0)
        return false;

    // Clean up allocated resources
    string.destroy(&str);

    // Ensure pointers are zeroed or handled safely post-destroy
    if (str.data != NULL || str.len != 0)
        return false;

    return true;
}

// 2. Test: string.equals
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

// 3. Test: string.trim
bool test_trim() {
    String str = string.new("   Spaces   ");

    string.trim(&str);

    bool is_trimmed = (strcmp(str.data, "Spaces") == 0 && str.len == 6);

    string.destroy(&str);
    return is_trimmed;
}

// 4. Test: string.sprint (String formatting to allocation)
bool test_sprint() {
    // Supposing %S handles your custom String type or %s / %d for standard
    // types
    String formatted = string.sprint("Code %d: %s", 200, "OK");

    bool success =
        (strcmp(formatted.data, "Code 200: OK") == 0 && formatted.len == 12);

    string.destroy(&formatted);
    return success;
}

// 5. Test: string.fprint
bool test_fprint() {
    // Redirect print to a temporary testing file to verify stream output
    FILE *tmp = fopen("test_output.txt", "w+");
    if (!tmp)
        return false;

    string.fprint(tmp, "Testing fprint %d", 42);

    // Rewind file and read it back
    rewind(tmp);
    char buffer[50] = {0};
    fgets(buffer, sizeof(buffer), tmp);
    fclose(tmp);
    remove("test_output.txt"); // Clean up disk

    return (strcmp(buffer, "Testing fprint 42") == 0);
}

// 6. Test: string.print (Standard stdout wrapper verification)
bool test_print() {
    String greeting = string.new("Visual Check Only");

    printf("\n[Visual Audit Start]\n");
    // Directly invoking the method matching your original main.c test
    string.print("Custom formatting print: %S\nHere are some funny numbers for "
                 "you %d, %d, %d ...\nAnd some C char array \"%s\" ... \n",
                 greeting, 69, 420, 1337, "Hello, World");
    printf("[Visual Audit End]\n=> ");

    string.destroy(&greeting);
    return true; // Returns true as verification is output visually
}

int main() {
    printf("===================================\n");
    printf("   LIBCUTIL STRING MODULE TESTS    \n");
    printf("===================================\n");

    // Execute the test harness suites
    RUN_TEST(test_new_and_destroy);
    RUN_TEST(test_equals);
    RUN_TEST(test_trim);
    RUN_TEST(test_sprint);
    RUN_TEST(test_fprint);
    RUN_TEST(test_print);

    printf("===================================\n");
    printf("Summary: %d/%d Tests Passed.\n", (tests_run - tests_failed),
           tests_run);

    return (tests_failed == 0) ? 0 : 1;
}
