#pragma once

#include "util/output.h"

#define TEST_VERBOSE get_verbose_value()

#define ASSERT_HEADER(test_name) \
    BOOL test_passed = 1; \
    if (TEST_VERBOSE) { \
        print("  Test '%s' Starting", test_name); \
    }

#define ASSERT_FOOTER(test_name) \
    if (!test_passed) { \
        print("  Test '%s' FAILED", test_name); \
    } \
    else if (TEST_VERBOSE) { \
        print("  Test '%s' PASSED", test_name); \
    } \
    return test_passed

// GEN_CHECK prefix section begin
// The macros evaluate each argument once. "0 ? (a) : (b)" evaluates only b, in the type a op b compares in.

#define GEN_CHECK_EX(check_var, op, expected_var, var_name, func_line) { \
    __auto_type check_value_ = (check_var); \
    __auto_type expected_value_ = 0 ? (check_var) : (expected_var); \
    if (!((check_value_) op (expected_value_))) { \
        print( \
            ((sizeof(check_var) > 4) ? \
                "  ERROR(line %d): Expected %s " #op " 0x%llX, Got = 0x%llX" : \
                "  ERROR(line %d): Expected %s " #op " 0x%X, Got = 0x%X" \
            ), \
            func_line, var_name, (expected_value_), (check_value_) \
        ); \
        TEST_FAILED(); \
    } \
    else if (TEST_VERBOSE) { \
        print( \
            ((sizeof(check_var) > 4) ? \
                "  OK(line %d): %s = 0x%llX" : \
                "  OK(line %d): %s = 0x%X" \
            ), \
            func_line, var_name, (check_value_) \
        ); \
    } \
}
#define GEN_CHECK(check_var, op, expected_var, var_name) GEN_CHECK_EX(check_var, op, expected_var, var_name, __LINE__)

#define GEN_CHECK_RANGE_EX(check_var, expected_var, length, var_name, func_line) { \
    __auto_type check_value_ = (check_var); \
    __auto_type expected_value_ = (expected_var); \
    __auto_type length_value_ = (length); \
    if ((check_value_) < (expected_value_) || (check_value_) > (expected_value_) + (length_value_)) { \
        print( \
            ((sizeof(check_var) > 4) ? \
                "  ERROR(line %d): Expected range %s = 0x%llX-0x%llX, Got = 0x%llX" : \
                "  ERROR(line %d): Expected range %s = 0x%X-0x%X, Got = 0x%X" \
            ), \
            func_line, var_name, (expected_value_), (expected_value_) + (length_value_), (check_value_) \
        ); \
        TEST_FAILED(); \
    } \
    else if (TEST_VERBOSE) { \
        print( \
            ((sizeof(check_var) > 4) ? \
                "  OK(line %d): range %s = 0x%llX" : \
                "  OK(line %d): range %s = 0x%X" \
            ), \
            func_line, var_name, (check_value_) \
        ); \
    } \
}
#define GEN_CHECK_RANGE(check_var, expected_var, length, var_name) GEN_CHECK_RANGE_EX(check_var, expected_var, length, var_name, __LINE__)

#define GEN_CHECK_ARRAY_DIRECT_EX(check_var, op, expected_var, var_name, index, func_line) { \
    __auto_type check_value_ = (check_var); \
    __auto_type expected_value_ = 0 ? (check_var) : (expected_var); \
    if (!((check_value_) op (expected_value_))) { \
        print( \
            ((sizeof((check_var)) > 4) ? \
                "  ERROR(line %d): Expected array %s[%u] " #op " 0x%llX, Got = 0x%llX" : \
                "  ERROR(line %d): Expected array %s[%u] " #op " 0x%X, Got = 0x%X" \
            ), \
            func_line, var_name, (unsigned)index, (expected_value_), (check_value_) \
        ); \
        TEST_FAILED(); \
    } \
    else if (TEST_VERBOSE) { \
        print( \
            ((sizeof((check_var)) > 4) ? \
                "  OK(line %d): array %s[%u] = 0x%llX" : \
                "  OK(line %d): array %s[%u] = 0x%X" \
            ), \
            func_line, var_name, (unsigned)index, (check_value_) \
        ); \
    } \
}
#define GEN_CHECK_ARRAY_DIRECT(check_var, op, expected_var, var_name, index) \
    GEN_CHECK_ARRAY_DIRECT_EX(check_var, op, expected_var, var_name, index, __LINE__)

#define GEN_CHECK_ARRAY_INDEX_EX(check_var, op, expected_var, var_name, index, func_line) \
    GEN_CHECK_ARRAY_DIRECT_EX((check_var)[index], op, (expected_var)[index], var_name, index, func_line)

#define GEN_CHECK_ARRAY_INDEX(check_var, op, expected_var, var_name, index) \
    GEN_CHECK_ARRAY_INDEX_EX(check_var, op, expected_var, var_name, index, __LINE__)

#define GEN_CHECK_ARRAY_EX(check_var, op, expected_var, size, var_name, func_line) \
    for (unsigned i = 0; i < (size); i++) { \
        GEN_CHECK_ARRAY_INDEX_EX(check_var, op, expected_var, var_name, i, func_line) \
    }
#define GEN_CHECK_ARRAY(check_var, op, expected_var, size, var_name) GEN_CHECK_ARRAY_EX(check_var, op, expected_var, size, var_name, __LINE__)

#define GEN_CHECK_ARRAY_MEMBER_DIRECT_EX(check_var, op, expected_var, var_name, index, member_name, func_line) { \
    __auto_type check_value_ = (check_var); \
    __auto_type expected_value_ = 0 ? (check_var) : (expected_var); \
    if (!((check_value_) op (expected_value_))) { \
        print( \
            ((sizeof((check_var)) > 4) ? \
                "  ERROR(line %d): Expected array member %s[%u].%s " #op " 0x%llX, Got = 0x%llX" : \
                "  ERROR(line %d): Expected array member %s[%u].%s " #op " 0x%X, Got = 0x%X" \
            ), \
            func_line, var_name, (unsigned)index, member_name, (expected_value_), (check_value_) \
        ); \
        TEST_FAILED(); \
    } \
    else if (TEST_VERBOSE) { \
        print( \
            ((sizeof((check_var)) > 4) ? \
                "  OK(line %d): array member %s[%u].%s = 0x%llX" : \
                "  OK(line %d): array member %s[%u].%s = 0x%X" \
            ), \
            func_line, var_name, (unsigned)index, member_name, (check_value_) \
        ); \
    } \
}
#define GEN_CHECK_ARRAY_MEMBER_DIRECT(check_var, op, expected_var, var_name, index, member_name) \
    GEN_CHECK_ARRAY_MEMBER_DIRECT_EX(check_var, op, expected_var, var_name, index, member_name, __LINE__)

#define GEN_CHECK_ARRAY_MEMBER_INDEX_EX(var, m_check, op, m_expected, var_name, index, func_line) \
    GEN_CHECK_ARRAY_MEMBER_DIRECT_EX((var)[index].m_check, op, (var)[index].m_expected, var_name, index, #m_check, func_line)

#define GEN_CHECK_ARRAY_MEMBER_INDEX(var, m_check, op, m_expected, var_name, index) \
    GEN_CHECK_ARRAY_MEMBER_INDEX_EX(var, m_check, op, m_expected, var_name, index, __LINE__)

#define GEN_CHECK_ARRAY_MEMBER_EX(var, m_check, op, m_expected, size, var_name, func_line) \
    for (unsigned i = 0; i < (size); i++) { \
        GEN_CHECK_ARRAY_MEMBER_INDEX_EX(var, m_check, op, m_expected, var_name, i, func_line); \
    }
#define GEN_CHECK_ARRAY_MEMBER(var, m_check, op, m_expected, size, var_name) GEN_CHECK_ARRAY_MEMBER_EX(var, m_check, op, m_expected, size, var_name, __LINE__)

#define GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT_EX(check_var, op, expected_var, var_name, index_1, member_name, index_2, func_line) { \
    __auto_type check_value_ = (check_var); \
    __auto_type expected_value_ = 0 ? (check_var) : (expected_var); \
    if (!((check_value_) op (expected_value_))) { \
        print( \
            ((sizeof((check_var)) > 4) ? \
                "  ERROR(line %d): Expected member array %s[%u].%s[0x%08X] " #op " 0x%llX, Got = 0x%llX" : \
                "  ERROR(line %d): Expected member array %s[%u].%s[0x%08X] " #op " 0x%X, Got = 0x%X" \
            ), \
            func_line, var_name, (unsigned)index_1, member_name, (unsigned)index_2, (expected_value_), (check_value_) \
        ); \
        TEST_FAILED(); \
    } \
    else if (TEST_VERBOSE) { \
        print( \
            ((sizeof((check_var)) > 4) ? \
                "  OK(line %d): member array %s[%u].%s[0x%08X] = 0x%llX" : \
                "  OK(line %d): member array %s[%u].%s[0x%08X] = 0x%X" \
            ), \
            func_line, var_name, (unsigned)index_1, member_name, (unsigned)index_2, (check_value_) \
        ); \
    } \
}
#define GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(check_var, op, expected_var, var_name, index_1, member_name, index_2) \
    GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT_EX(check_var, op, expected_var, var_name, index_1, member_name, index_2, __LINE__)

#define GEN_CHECK_ARRAY_MEMBER_ARRAY_EX(var, m_check, op, m_expected, size_1, size_2, var_name, func_line) \
    for (unsigned i = 0; i < (size_1); i++) { \
        for (unsigned ii = 0; ii < (size_2); ii++) { \
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT_EX((var)[i].m_check[ii], op, (var)[i].m_expected[ii], var_name, i, #m_check, ii, func_line); \
        } \
    }
#define GEN_CHECK_ARRAY_MEMBER_ARRAY(var, m_check, op, m_expected, size_1, size_2, var_name) \
    GEN_CHECK_ARRAY_MEMBER_ARRAY_EX(var, m_check, op, m_expected, size_1, size_2, var_name, __LINE__)

#define GEN_CHECK_NESTED_MEMBER_DIRECT_EX(check_var, op, expected_var, var_name, index_1, index_2, member_name, func_line) { \
    __auto_type check_value_ = (check_var); \
    __auto_type expected_value_ = 0 ? (check_var) : (expected_var); \
    if (!((check_value_) op (expected_value_))) { \
        print( \
            ((sizeof((check_var)) > 4) ? \
                "  ERROR(line %d): Expected nested member %s[%u][0x%08X].%s " #op " 0x%llX, Got = 0x%llX" : \
                "  ERROR(line %d): Expected nested member %s[%u][0x%08X].%s " #op " 0x%X, Got = 0x%X" \
            ), \
            func_line, var_name, (unsigned)index_1, (unsigned)index_2, member_name, (expected_value_), (check_value_) \
        ); \
        TEST_FAILED(); \
    } \
    else if (TEST_VERBOSE) { \
        print( \
            ((sizeof((check_var)) > 4) ? \
                "  OK(line %d): nested member %s[%u][0x%08X].%s = 0x%llX" : \
                "  OK(line %d): nested member %s[%u][0x%08X].%s = 0x%X" \
            ), \
            func_line, var_name, (unsigned)index_1, (unsigned)index_2, member_name, (check_value_) \
        ); \
    } \
}
#define GEN_CHECK_NESTED_MEMBER_DIRECT(check_var, op, expected_var, var_name, index_1, index_2, member_name) \
    GEN_CHECK_NESTED_MEMBER_DIRECT_EX(check_var, op, expected_var, var_name, index_1, index_2, member_name, __LINE__)

#define GEN_CHECK_NESTED_MEMBER_EX(var, m_check, op, m_expected, size_1, size_2, var_name, func_line) \
    for (unsigned i = 0; i < (size_1); i++) { \
        for (unsigned ii = 0; ii < (size_2); ii++) { \
            GEN_CHECK_NESTED_MEMBER_DIRECT_EX((var)[i][ii].m_check, op, (var)[i][ii].m_expected, var_name, i, ii, #m_check, func_line); \
        } \
    }
#define GEN_CHECK_NESTED_MEMBER(var, m_check, op, m_expected, size_1, size_2, var_name) \
    GEN_CHECK_NESTED_MEMBER_EX(var, m_check, op, m_expected, size_1, size_2, var_name, __LINE__)

// GEN_CHECK prefix section end
// GEN_WARN prefix section begin

#define GEN_WARN_EX(check_var1, op, check_var2, var_name, func_line) { \
    __auto_type value1_ = (check_var1); \
    __auto_type value2_ = 0 ? (check_var1) : (check_var2); \
    if ((value1_) op (value2_)) { \
        print( \
            ((sizeof(check_var1) > 4) ? \
                "  WARN(line %d): %s 0x%llX " #op " 0x%llX" : \
                "  WARN(line %d): %s 0x%X " #op " 0x%X" \
            ), \
            func_line, var_name, (value1_), (value2_) \
        ); \
    } \
}
#define GEN_WARN(check_var1, op, check_var2, var_name) GEN_WARN_EX(check_var1, op, check_var2, var_name, __LINE__)

#define GEN_WARN_ARRAY_DIRECT_EX(check_var1, op, check_var2, var_name, index, func_line) { \
    __auto_type value1_ = (check_var1); \
    __auto_type value2_ = 0 ? (check_var1) : (check_var2); \
    if ((value1_) op (value2_)) { \
        print( \
            ((sizeof((check_var1)) > 4) ? \
                "  WARN(line %d): array %s[%u] 0x%llX " #op " 0x%llX" : \
                "  WARN(line %d): array %s[%u] 0x%X " #op " 0x%X" \
            ), \
            func_line, var_name, (unsigned)index, (value1_), (value2_) \
        ); \
    } \
}
#define GEN_WARN_ARRAY_DIRECT(check_var1, op, check_var2, var_name, index) \
    GEN_WARN_ARRAY_DIRECT_EX(check_var1, op, check_var2, var_name, index, __LINE__)

#define GEN_WARN_ARRAY_INDEX_EX(check_var1, op, check_var2, var_name, index, func_line) \
    GEN_WARN_ARRAY_DIRECT_EX((check_var1)[index], op, (check_var2)[index], var_name, index, func_line)

#define GEN_WARN_ARRAY_INDEX(check_var1, op, check_var2, var_name, index) \
    GEN_WARN_ARRAY_INDEX_EX(check_var1, op, check_var2, var_name, index, __LINE__)

#define GEN_WARN_ARRAY_EX(check_var1, op, check_var2, size, var_name, func_line) \
    for (unsigned i = 0; i < (size); i++) { \
        GEN_WARN_ARRAY_INDEX_EX(check_var1, op, check_var2, var_name, i, func_line) \
    }
#define GEN_WARN_ARRAY(check_var1, op, check_var2, size, var_name) GEN_WARN_ARRAY_EX(check_var1, op, check_var2, size, var_name, __LINE__)

#define GEN_WARN_ARRAY_MEMBER_DIRECT_EX(check_var1, op, check_var2, var_name, index, member_name, func_line) { \
    __auto_type value1_ = (check_var1); \
    __auto_type value2_ = 0 ? (check_var1) : (check_var2); \
    if ((value1_) op (value2_)) { \
        print( \
            ((sizeof((check_var1)) > 4) ? \
                "  WARN(line %d): array member %s[%u].%s 0x%llX " #op " 0x%llX" : \
                "  WARN(line %d): array member %s[%u].%s 0x%X " #op " 0x%X" \
            ), \
            func_line, var_name, (unsigned)index, member_name, (value1_), (value2_) \
        ); \
    } \
}
#define GEN_WARN_ARRAY_MEMBER_DIRECT(check_var1, op, check_var2, var_name, index, member_name) \
    GEN_WARN_ARRAY_MEMBER_DIRECT_EX(check_var1, op, check_var2, var_name, index, member_name, __LINE__)

#define GEN_WARN_ARRAY_MEMBER_INDEX_EX(var, m_check1, op, m_check2, var_name, index, func_line) \
    GEN_WARN_ARRAY_MEMBER_DIRECT_EX((var)[index].m_check1, op, (var)[index].m_check2, var_name, index, #m_check1, func_line)

#define GEN_WARN_ARRAY_MEMBER_INDEX(var, m_check1, op, m_check2, var_name, index) \
    GEN_WARN_ARRAY_MEMBER_INDEX_EX(var, m_check1, op, m_check2, var_name, index, __LINE__)

#define GEN_WARN_ARRAY_MEMBER_EX(var, m_check1, op, m_check2, size, var_name, func_line) \
    for (unsigned i = 0; i < (size); i++) { \
        GEN_WARN_ARRAY_MEMBER_INDEX_EX(var, m_check1, op, m_check2, var_name, i, func_line); \
    }
#define GEN_WARN_ARRAY_MEMBER(var, m_check1, op, m_check2, size, var_name) GEN_WARN_ARRAY_MEMBER_EX(var, m_check1, op, m_check2, size, var_name, __LINE__)

#define GEN_WARN_ARRAY_MEMBER_ARRAY_DIRECT_EX(check_var1, op, check_var2, var_name, index_1, member_name, index_2, func_line) { \
    __auto_type value1_ = (check_var1); \
    __auto_type value2_ = 0 ? (check_var1) : (check_var2); \
    if ((value1_) op (value2_)) { \
        print( \
            ((sizeof((check_var1)) > 4) ? \
                "  WARN(line %d): member array %s[%u].%s[0x%08X] 0x%llX " #op " 0x%llX" : \
                "  WARN(line %d): member array %s[%u].%s[0x%08X] 0x%X " #op " 0x%X" \
            ), \
            func_line, var_name, (unsigned)index_1, member_name, (unsigned)index_2, (value1_), (value2_) \
        ); \
    } \
}
#define GEN_WARN_ARRAY_MEMBER_ARRAY_DIRECT(check_var1, op, check_var2, var_name, index_1, member_name, index_2) \
    GEN_WARN_ARRAY_MEMBER_ARRAY_DIRECT_EX(check_var1, op, check_var2, var_name, index_1, member_name, index_2, __LINE__)

#define GEN_WARN_ARRAY_MEMBER_ARRAY_EX(var, m_check1, op, m_check2, size_1, size_2, var_name, func_line) \
    for (unsigned i = 0; i < (size_1); i++) { \
        for (unsigned ii = 0; ii < (size_2); ii++) { \
            GEN_WARN_ARRAY_MEMBER_ARRAY_DIRECT_EX((var)[i].m_check1[ii], op, (var)[i].m_check2[ii], var_name, i, #m_check1, ii, func_line); \
        } \
    }
#define GEN_WARN_ARRAY_MEMBER_ARRAY(var, m_check1, op, m_check2, size_1, size_2, var_name) \
    GEN_WARN_ARRAY_MEMBER_ARRAY_EX(var, m_check1, op, m_check2, size_1, size_2, var_name, __LINE__)

#define GEN_WARN_NESTED_MEMBER_DIRECT_EX(check_var1, op, check_var2, var_name, index_1, index_2, member_name, func_line) { \
    __auto_type value1_ = (check_var1); \
    __auto_type value2_ = 0 ? (check_var1) : (check_var2); \
    if ((value1_) op (value2_)) { \
        print( \
            ((sizeof((check_var1)) > 4) ? \
                "  WARN(line %d): nested member %s[%u][0x%08X].%s 0x%llX " #op " 0x%llX" : \
                "  WARN(line %d): nested member %s[%u][0x%08X].%s 0x%X " #op " 0x%X" \
            ), \
            func_line, var_name, (unsigned)index_1, (unsigned)index_2, member_name, (value1_), (value2_) \
        ); \
    } \
}
#define GEN_WARN_NESTED_MEMBER_DIRECT(check_var1, op, check_var2, var_name, index_1, index_2, member_name) \
    GEN_WARN_NESTED_MEMBER_DIRECT_EX(check_var1, op, check_var2, var_name, index_1, index_2, member_name, __LINE__)

#define GEN_WARN_NESTED_MEMBER_EX(var, m_check1, op, m_check2, size_1, size_2, var_name, func_line) \
    for (unsigned i = 0; i < (size_1); i++) { \
        for (unsigned ii = 0; ii < (size_2); ii++) { \
            GEN_WARN_NESTED_MEMBER_DIRECT_EX((var)[i][ii].m_check1, op, (var)[i][ii].m_check2, var_name, i, ii, #m_check1, func_line); \
        } \
    }
#define GEN_WARN_NESTED_MEMBER(var, m_check1, op, m_check2, size_1, size_2, var_name) \
    GEN_WARN_NESTED_MEMBER_EX(var, m_check1, op, m_check2, size_1, size_2, var_name, __LINE__)

// GEN_WARN prefix section end
