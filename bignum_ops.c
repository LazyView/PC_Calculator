/**
 * @file bignum_ops.c
 * @brief Implementation of basic arithmetic operations (base-10^9)
 *
 * This file implements schoolbook algorithms for addition, subtraction,
 * multiplication, and division on uint32_t arrays in base-10^9.
 * These CPU-native operations are dramatically faster than string arithmetic.
 */

#include "bignum_ops.h"
#include "bignum.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/**
 * @brief Helper to trim leading zeros from BigNum
 */
static void trimLeadingZeros(BigNum* num) {
    if (num == NULL || num->length == 0) {
        return;
    }

    while (num->length > 1 && num->digits[num->length - 1] == 0) {
        num->length--;
    }

    if (num->length == 1 && num->digits[0] == 0) {
        num->isNegative = false;
    }
}

/**
 * @brief Helper: Add two positive BigNums (absolute values)
 *
 * Schoolbook addition with carry propagation in base-10^9.
 * Result is always positive.
 *
 * @param a First positive BigNum
 * @param b Second positive BigNum
 * @return New BigNum containing a + b, or NULL on error
 */
static BigNum* addPositive(const BigNum* a, const BigNum* b) {
    BigNum* result;
    size_t maxLen;
    uint64_t carry;
    size_t i;

    maxLen = (a->length > b->length) ? a->length : b->length;

    result = (BigNum*)malloc(sizeof(BigNum));
    if (result == NULL) return NULL;

    result->digits = (uint32_t*)calloc(maxLen + 1, sizeof(uint32_t));
    if (result->digits == NULL) {
        free(result);
        return NULL;
    }

    result->capacity = maxLen + 1;
    result->length = maxLen + 1;
    result->isNegative = false;

    carry = 0;
    for (i = 0; i < maxLen || carry; i++) {
        uint64_t sum = carry;

        if (i < a->length) {
            sum += a->digits[i];
        }
        if (i < b->length) {
            sum += b->digits[i];
        }

        result->digits[i] = (uint32_t)(sum % BASE);
        carry = sum / BASE;
    }

    result->length = i;
    trimLeadingZeros(result);

    return result;
}

/**
 * @brief Helper: Subtract b from a (assumes a >= b, both positive)
 *
 * Schoolbook subtraction with borrow in base-10^9.
 * Result is always positive.
 *
 * @param a First positive BigNum (must be >= b)
 * @param b Second positive BigNum
 * @return New BigNum containing a - b, or NULL on error
 */
static BigNum* subtractPositive(const BigNum* a, const BigNum* b) {
    BigNum* result;
    int64_t borrow;
    size_t i;

    result = (BigNum*)malloc(sizeof(BigNum));
    if (result == NULL) return NULL;

    result->digits = (uint32_t*)calloc(a->length, sizeof(uint32_t));
    if (result->digits == NULL) {
        free(result);
        return NULL;
    }

    result->capacity = a->length;
    result->length = a->length;
    result->isNegative = false;

    borrow = 0;
    for (i = 0; i < a->length; i++) {
        int64_t diff = (int64_t)a->digits[i] - borrow;

        if (i < b->length) {
            diff -= (int64_t)b->digits[i];
        }

        if (diff < 0) {
            diff += BASE;
            borrow = 1;
        } else {
            borrow = 0;
        }

        result->digits[i] = (uint32_t)diff;
    }

    trimLeadingZeros(result);

    return result;
}

/**
 * @brief Adds two BigNums
 */
BigNum* add(const BigNum* a, const BigNum* b) {
    BigNum* result;

    if (a == NULL || b == NULL) {
        return NULL;
    }

    /* Same signs: add absolute values, keep sign */
    if (a->isNegative == b->isNegative) {
        result = addPositive(a, b);
        if (result == NULL) return NULL;

        result->isNegative = a->isNegative;

        /* Zero is never negative */
        if (isZero(result)) {
            result->isNegative = false;
        }

        return result;
    }

    /* Different signs: subtract smaller from larger */
    if (isLessAbs(a, b)) {
        /* |a| < |b|, so result has sign of b */
        result = subtractPositive(b, a);
        if (result == NULL) return NULL;

        result->isNegative = b->isNegative;
    } else {
        /* |a| >= |b|, so result has sign of a */
        result = subtractPositive(a, b);
        if (result == NULL) return NULL;

        result->isNegative = a->isNegative;
    }

    /* Zero is never negative */
    if (isZero(result)) {
        result->isNegative = false;
    }

    return result;
}

/**
 * @brief Subtracts second BigNum from first
 */
BigNum* subtract(const BigNum* a, const BigNum* b) {
    BigNum* negB;
    BigNum* result;

    if (a == NULL || b == NULL) {
        return NULL;
    }

    /* a - b = a + (-b) */
    negB = negate(b);
    if (negB == NULL) return NULL;

    result = add(a, negB);
    destroyBigNum(negB);

    return result;
}

/**
 * @brief Helper: Multiply two positive BigNums (absolute values)
 *
 * Schoolbook multiplication in base-10^9.
 * Uses uint64_t for intermediate products to avoid overflow.
 *
 * @param a First positive BigNum
 * @param b Second positive BigNum
 * @return New BigNum containing a * b, or NULL on error
 */
static BigNum* multiplyPositive(const BigNum* a, const BigNum* b) {
    BigNum* result;
    size_t resultLen;
    size_t i, j;

    resultLen = a->length + b->length;

    result = (BigNum*)malloc(sizeof(BigNum));
    if (result == NULL) return NULL;

    result->digits = (uint32_t*)calloc(resultLen, sizeof(uint32_t));
    if (result->digits == NULL) {
        free(result);
        return NULL;
    }

    result->capacity = resultLen;
    result->length = resultLen;
    result->isNegative = false;

    /* Schoolbook multiplication */
    for (i = 0; i < a->length; i++) {
        uint64_t carry = 0;

        for (j = 0; j < b->length || carry; j++) {
            uint64_t product = (uint64_t)a->digits[i] * (j < b->length ? b->digits[j] : 0);
            uint64_t sum = (uint64_t)result->digits[i + j] + product + carry;

            result->digits[i + j] = (uint32_t)(sum % BASE);
            carry = sum / BASE;
        }

        if (carry && (i + j < resultLen)) {
            result->digits[i + j] = (uint32_t)carry;
        }
    }

    trimLeadingZeros(result);

    return result;
}

/**
 * @brief Multiplies two BigNums
 */
BigNum* multiply(const BigNum* a, const BigNum* b) {
    BigNum* result;

    if (a == NULL || b == NULL) {
        return NULL;
    }

    /* Handle zero */
    if (isZero(a) || isZero(b)) {
        return createBigNumZero();
    }

    /* Multiply absolute values */
    result = multiplyPositive(a, b);
    if (result == NULL) return NULL;

    /* Result is negative if signs differ */
    result->isNegative = (a->isNegative != b->isNegative);

    /* Zero is never negative */
    if (isZero(result)) {
        result->isNegative = false;
    }

    return result;
}

/**
 * @brief Helper: Multiply BigNum by a single digit
 */
static BigNum* multiplyByDigit(const BigNum* a, uint32_t digit) {
    BigNum* result;
    uint64_t carry;
    size_t i;

    if (digit == 0) {
        return createBigNumZero();
    }

    result = (BigNum*)malloc(sizeof(BigNum));
    if (result == NULL) return NULL;

    result->digits = (uint32_t*)calloc(a->length + 1, sizeof(uint32_t));
    if (result->digits == NULL) {
        free(result);
        return NULL;
    }

    result->capacity = a->length + 1;
    result->length = a->length + 1;
    result->isNegative = false;

    carry = 0;
    for (i = 0; i < a->length; i++) {
        uint64_t product = (uint64_t)a->digits[i] * digit + carry;
        result->digits[i] = (uint32_t)(product % BASE);
        carry = product / BASE;
    }
    if (carry) {
        result->digits[a->length] = (uint32_t)carry;
    }

    trimLeadingZeros(result);
    return result;
}

/**
 * @brief Helper: Divide a by b (both positive, a >= b)
 *
 * Long division algorithm in base-10^9 with quotient digit estimation.
 * Returns quotient only.
 *
 * @param a Dividend (positive)
 * @param b Divisor (positive, non-zero)
 * @param remainder Optional pointer to store remainder
 * @return New BigNum containing quotient, or NULL on error
 */
static BigNum* dividePositive(const BigNum* a, const BigNum* b, BigNum** remainder) {
    BigNum* quotient;
    BigNum* current;
    BigNum* temp;
    BigNum* product;
    size_t i;
    uint32_t q;
    uint64_t dividend;
    uint32_t divisor;

    /* Handle division by larger number */
    if (isLessAbs(a, b)) {
        quotient = createBigNumZero();
        if (remainder != NULL) {
            *remainder = copyBigNum(a);
        }
        return quotient;
    }

    /* Allocate quotient */
    quotient = (BigNum*)malloc(sizeof(BigNum));
    if (quotient == NULL) return NULL;

    quotient->digits = (uint32_t*)calloc(a->length, sizeof(uint32_t));
    if (quotient->digits == NULL) {
        free(quotient);
        return NULL;
    }
    quotient->capacity = a->length;
    quotient->length = a->length;
    quotient->isNegative = false;

    /* Start with empty current */
    current = createBigNumZero();
    if (current == NULL) {
        destroyBigNum(quotient);
        return NULL;
    }

    /* Process each digit from most significant to least */
    for (i = a->length; i > 0; i--) {
        /* Shift current left by 1 digit (multiply by BASE) and add next digit */
        temp = (BigNum*)malloc(sizeof(BigNum));
        if (temp == NULL) {
            destroyBigNum(current);
            destroyBigNum(quotient);
            return NULL;
        }

        temp->digits = (uint32_t*)malloc((current->length + 1) * sizeof(uint32_t));
        if (temp->digits == NULL) {
            free(temp);
            destroyBigNum(current);
            destroyBigNum(quotient);
            return NULL;
        }

        /* Shift left: new digit at position 0 */
        temp->digits[0] = a->digits[i - 1];
        memcpy(temp->digits + 1, current->digits, current->length * sizeof(uint32_t));
        temp->length = current->length + 1;
        temp->capacity = current->length + 1;
        temp->isNegative = false;
        trimLeadingZeros(temp);

        destroyBigNum(current);
        current = temp;

        /* Estimate quotient digit using most significant digits */
        if (isLessAbs(current, b)) {
            q = 0;
        } else {
            /* Estimate q by dividing most significant digits */
            if (current->length == b->length) {
                /* Same length: estimate using top digit */
                q = current->digits[current->length - 1] / b->digits[b->length - 1];
            } else if (current->length == b->length + 1) {
                /* One digit longer: use top two digits of current */
                dividend = ((uint64_t)current->digits[current->length - 1] * BASE)
                         + current->digits[current->length - 2];
                divisor = b->digits[b->length - 1];
                q = (uint32_t)(dividend / divisor);
                if (q >= BASE) q = BASE - 1;
            } else {
                /* Much longer: use maximum possible digit */
                q = BASE - 1;
            }

            /* Compute q * b */
            product = multiplyByDigit(b, q);
            if (product == NULL) {
                destroyBigNum(current);
                destroyBigNum(quotient);
                return NULL;
            }

            /* Adjust q if estimate is too high */
            while (!isLessAbs(product, current) && !isEqual(product, current)) {
                q--;
                destroyBigNum(product);
                product = multiplyByDigit(b, q);
                if (product == NULL) {
                    destroyBigNum(current);
                    destroyBigNum(quotient);
                    return NULL;
                }
            }

            /* Subtract q * b from current */
            temp = subtractPositive(current, product);
            destroyBigNum(product);
            if (temp == NULL) {
                destroyBigNum(current);
                destroyBigNum(quotient);
                return NULL;
            }
            destroyBigNum(current);
            current = temp;
        }

        quotient->digits[i - 1] = q;
    }

    trimLeadingZeros(quotient);

    if (remainder != NULL) {
        *remainder = current;
    } else {
        destroyBigNum(current);
    }

    return quotient;
}

/**
 * @brief Divides first BigNum by second
 */
BigNum* divide(const BigNum* a, const BigNum* b) {
    BigNum* result;

    if (a == NULL || b == NULL) {
        return NULL;
    }

    /* Division by zero */
    if (isZero(b)) {
        return NULL;
    }

    /* 0 / anything = 0 */
    if (isZero(a)) {
        return createBigNumZero();
    }

    /* Divide absolute values */
    result = dividePositive(a, b, NULL);
    if (result == NULL) return NULL;

    /* Result is negative if signs differ */
    result->isNegative = (a->isNegative != b->isNegative);

    /* Zero is never negative */
    if (isZero(result)) {
        result->isNegative = false;
    }

    return result;
}

/**
 * @brief Modulo operation
 */
BigNum* modulo(const BigNum* a, const BigNum* b) {
    BigNum* quotient;
    BigNum* product;
    BigNum* result;

    if (a == NULL || b == NULL) {
        return NULL;
    }

    /* Modulo by zero */
    if (isZero(b)) {
        return NULL;
    }

    /* 0 % anything = 0 */
    if (isZero(a)) {
        return createBigNumZero();
    }

    /* Calculate: a - (a/b)*b */
    quotient = divide(a, b);
    if (quotient == NULL) return NULL;

    product = multiply(quotient, b);
    destroyBigNum(quotient);
    if (product == NULL) return NULL;

    result = subtract(a, product);
    destroyBigNum(product);

    return result;
}

/**
 * @brief Negates a BigNum
 */
BigNum* negate(const BigNum* num) {
    BigNum* result;

    if (num == NULL) {
        return NULL;
    }

    result = copyBigNum(num);
    if (result == NULL) return NULL;

    /* Flip sign (but zero stays positive) */
    if (!isZero(result)) {
        result->isNegative = !result->isNegative;
    }

    return result;
}
