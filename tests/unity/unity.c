/* Unity Framework Implementation */

#include "unity.h"

int test_count = 0;
int test_passed = 0;
int test_failed = 0;

void unity_run_tests(struct test_case *tests, int num_tests) {
    test_count = 0;
    test_passed = 0;
    test_failed = 0;
    
    for (int i = 0; i < num_tests; i++) {
        printf("  ▶ %s\n", tests[i].name);
        tests[i].func();
    }
}

void unity_print_summary(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║                     TEST SUMMARY                              ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    printf("Total Tests:    %d\n", test_count);
    printf("Tests Passed:   %d ✓\n", test_passed);
    printf("Tests Failed:   %d ✗\n", test_failed);
    
    if (test_failed == 0) {
        printf("\n🎉 ALL TESTS PASSED! 100%% SUCCESS\n");
    } else {
        float percentage = ((float)test_passed * 100.0f) / (float)test_count;
        printf("\n⚠️  %d failures detected (%.1f%% pass rate)\n", test_failed, percentage);
    }
    printf("\n");
}
