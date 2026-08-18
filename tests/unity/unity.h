/* ===== UNITY - Simple Unit Testing Framework for C ===== 
   Versão simplificada para GPWS - contém macros e funções
   essenciais para testes unitários.
*/

#ifndef UNITY_H
#define UNITY_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

/* Config */
#define UNITY_VERBOSE 1

/* ===== TEST RUNNERS ===== */
extern int test_count;
extern int test_passed;
extern int test_failed;

typedef void (*test_func_t)(void);

struct test_case {
    const char *name;
    test_func_t func;
};

/* ===== ASSERTIONS ===== */
#define TEST_ASSERT(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "  ✗ FAIL: %s:%d - %s\n", __FILE__, __LINE__, #condition); \
            test_failed++; \
        } else { \
            test_passed++; \
        } \
        test_count++; \
    } while(0)

#define TEST_ASSERT_EQUAL_INT(expected, actual) \
    do { \
        if ((expected) != (actual)) { \
            fprintf(stderr, "  ✗ FAIL: %s:%d - Expected %d, got %d\n", \
                    __FILE__, __LINE__, (int)(expected), (int)(actual)); \
            test_failed++; \
        } else { \
            test_passed++; \
        } \
        test_count++; \
    } while(0)

#define TEST_ASSERT_EQUAL_FLOAT(expected, actual) \
    do { \
        float diff = ((expected) - (actual)); \
        if (diff < 0) diff = -diff; \
        if (diff > 0.01f) { \
            fprintf(stderr, "  ✗ FAIL: %s:%d - Expected %.2f, got %.2f\n", \
                    __FILE__, __LINE__, (float)(expected), (float)(actual)); \
            test_failed++; \
        } else { \
            test_passed++; \
        } \
        test_count++; \
    } while(0)

#define TEST_ASSERT_TRUE(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "  ✗ FAIL: %s:%d - Expected TRUE\n", __FILE__, __LINE__); \
            test_failed++; \
        } else { \
            test_passed++; \
        } \
        test_count++; \
    } while(0)

#define TEST_ASSERT_FALSE(condition) \
    do { \
        if ((condition)) { \
            fprintf(stderr, "  ✗ FAIL: %s:%d - Expected FALSE\n", __FILE__, __LINE__); \
            test_failed++; \
        } else { \
            test_passed++; \
        } \
        test_count++; \
    } while(0)

#define TEST_ASSERT_EQUAL_STRING(expected, actual) \
    do { \
        if (strcmp((expected), (actual)) != 0) { \
            fprintf(stderr, "  ✗ FAIL: %s:%d - Expected '%s', got '%s'\n", \
                    __FILE__, __LINE__, (expected), (actual)); \
            test_failed++; \
        } else { \
            test_passed++; \
        } \
        test_count++; \
    } while(0)

/* ===== TEST SETUP UTILITIES ===== */
void unity_run_tests(struct test_case *tests, int test_count_arg);
void unity_print_summary(void);

#endif /* UNITY_H */
