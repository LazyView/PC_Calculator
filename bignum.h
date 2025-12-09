/**
 * @file bignum.h
 * @brief Core arbitrary precision number type and basic utilities
 *
 * This module defines the BigNum structure for representing arbitrary
 * precision integers and provides fundamental operations like creation,
 * destruction, copying, and comparison.
 */

#ifndef BIGNUM_H
#define BIGNUM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Base for internal representation (10^9)
 *
 * Each digit in the internal array stores a value from 0 to 999,999,999.
 * This base-10^9 representation allows for efficient CPU-native arithmetic
 * while keeping string I/O conversion trivial (split/join by 9 decimal digits).
 */
#define BASE 1000000000U

/**
 * @brief Structure representing an arbitrary precision integer
 *
 * The number is stored as an array of uint32_t in base-10^9 representation.
 * Each array element (digit) holds a value from 0 to 999,999,999.
 * Digits are stored in little-endian order (least significant digit first).
 *
 * Example: 123456789012345 is stored as:
 *   digits[0] = 789012345 (least significant 9 digits)
 *   digits[1] = 123456    (remaining digits)
 *   length = 2
 */
typedef struct {
    bool isNegative;      /**< Sign flag: true for negative, false for non-negative */
    uint32_t* digits;     /**< Array of base-10^9 digits (little-endian) */
    size_t length;        /**< Number of digits currently used */
    size_t capacity;      /**< Allocated array size (for future optimization) */
} BigNum;

/**
 * @brief Creates a new BigNum from a decimal string
 *
 * @param str Decimal string (may include leading minus sign)
 * @return Pointer to newly allocated BigNum, or NULL on error
 */
BigNum* createBigNum(const char* str);

/**
 * @brief Creates a new BigNum initialized to zero
 *
 * @return Pointer to newly allocated BigNum representing 0
 */
BigNum* createBigNumZero(void);

/**
 * @brief Creates a deep copy of a BigNum
 *
 * @param num BigNum to copy
 * @return Pointer to newly allocated copy, or NULL on error
 */
BigNum* copyBigNum(const BigNum* num);

/**
 * @brief Frees memory associated with a BigNum
 *
 * @param num BigNum to destroy (may be NULL)
 */
void destroyBigNum(BigNum* num);

/**
 * @brief Checks if a BigNum is zero
 *
 * @param num BigNum to check
 * @return true if num represents zero, false otherwise
 */
bool isZero(const BigNum* num);

/**
 * @brief Checks if two BigNums are equal
 *
 * @param a First BigNum
 * @param b Second BigNum
 * @return true if a equals b, false otherwise
 */
bool isEqual(const BigNum* a, const BigNum* b);

/**
 * @brief Checks if first BigNum is less than second
 *
 * @param a First BigNum
 * @param b Second BigNum
 * @return true if a < b, false otherwise
 */
bool isLess(const BigNum* a, const BigNum* b);

/**
 * @brief Compares absolute values of two BigNums
 *
 * @param a First BigNum
 * @param b Second BigNum
 * @return true if |a| < |b|, false otherwise
 */
bool isLessAbs(const BigNum* a, const BigNum* b);

/**
 * @brief Checks if a BigNum is negative
 *
 * @param num BigNum to check
 * @return true if num is negative, false otherwise
 */
bool isNegative(const BigNum* num);

/**
 * @brief Converts BigNum to decimal string (for formatters)
 *
 * @param num BigNum to convert
 * @return Allocated decimal string (with sign if negative), or NULL on error
 */
char* bigNumToDecimalString(const BigNum* num);

#endif /* BIGNUM_H */
