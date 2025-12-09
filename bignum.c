/**
 * @file bignum.c
 * @brief Implementation of core BigNum operations (base-10^9 representation)
 */

#include "bignum.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

/**
 * @brief Helper function to remove leading zero digits from array
 *
 * Adjusts the length field to exclude leading zeros, but keeps at least
 * one digit (for representing zero).
 *
 * @param num BigNum to trim
 */
static void trimLeadingZeros(BigNum* num) {
    if (num == NULL || num->length == 0) {
        return;
    }

    /* Find first non-zero digit from the end (most significant) */
    while (num->length > 1 && num->digits[num->length - 1] == 0) {
        num->length--;
    }

    /* Zero is never negative */
    if (num->length == 1 && num->digits[0] == 0) {
        num->isNegative = false;
    }
}

/**
 * @brief Convert decimal string to uint32_t array (base-10^9)
 *
 * Example: "123456789012345" (15 digits) becomes:
 *   digits[0] = 789012345 (rightmost 9 digits)
 *   digits[1] = 123456    (remaining 6 digits)
 *   length = 2
 *
 * @param str Decimal digit string (no sign, no leading zeros)
 * @param out_length Pointer to store resulting array length
 * @return Pointer to allocated uint32_t array, or NULL on error
 */
static uint32_t* stringToDigits(const char* str, size_t* out_length) {
    size_t str_len = strlen(str);
    size_t num_chunks;
    uint32_t* digits;
    int str_pos;
    size_t i;

    if (str_len == 0) {
        return NULL;
    }

    /* Calculate number of base-10^9 digits needed (ceiling division) */
    num_chunks = (str_len + 8) / 9;

    /* Allocate array */
    digits = (uint32_t*)calloc(num_chunks, sizeof(uint32_t));
    if (digits == NULL) {
        return NULL;
    }

    /* Parse string right-to-left in chunks of up to 9 digits */
    str_pos = (int)str_len;

    for (i = 0; i < num_chunks; i++) {
        int chunk_start;
        int chunk_len;
        char chunk[10];

        /* Extract up to 9 digits from right */
        chunk_start = (str_pos >= 9) ? (str_pos - 9) : 0;
        chunk_len = str_pos - chunk_start;

        /* Copy chunk into temp buffer */
        strncpy(chunk, str + chunk_start, (size_t)chunk_len);
        chunk[chunk_len] = '\0';

        /* Convert to uint32_t using atoi */
        digits[i] = (uint32_t)atoi(chunk);

        /* Move to next chunk */
        str_pos = chunk_start;
    }

    *out_length = num_chunks;
    return digits;
}

/**
 * @brief Convert uint32_t array (base-10^9) to decimal string
 *
 * Example: digits={789012345, 123456}, length=2 becomes "123456789012345"
 *
 * @param num BigNum to convert
 * @return Pointer to allocated string, or NULL on error
 */
static char* digitsToString(const BigNum* num) {
    char* result;
    char* ptr;
    size_t max_len;
    int i;

    if (num == NULL || num->length == 0) {
        return NULL;
    }

    /* Handle zero specially */
    if (num->length == 1 && num->digits[0] == 0) {
        result = (char*)malloc(2);
        if (result == NULL) {
            return NULL;
        }
        strcpy(result, "0");
        return result;
    }

    /* Worst case: length chunks * 9 digits + sign + null */
    max_len = num->length * 9 + 2;
    result = (char*)malloc(max_len);
    if (result == NULL) {
        return NULL;
    }

    ptr = result;

    /* Add sign if negative */
    if (num->isNegative) {
        *ptr++ = '-';
    }

    /* Most significant digit (no leading zeros) */
    ptr += sprintf(ptr, "%u", num->digits[num->length - 1]);

    /* Remaining digits (pad to 9 digits with leading zeros) */
    for (i = (int)num->length - 2; i >= 0; i--) {
        ptr += sprintf(ptr, "%09u", num->digits[i]);
    }

    return result;
}

/**
 * @brief Creates a new BigNum from a decimal string
 */
BigNum* createBigNum(const char* str) {
    BigNum* num;
    const char* p;
    const char* digitsStart;
    size_t len;
    bool negative;
    char* digitsCopy;
    char* digitsTrimmed;

    if (str == NULL || *str == '\0') {
        return NULL;
    }

    /* Allocate BigNum structure */
    num = (BigNum*)malloc(sizeof(BigNum));
    if (num == NULL) {
        return NULL;
    }

    /* Skip whitespace */
    p = str;
    while (isspace((unsigned char)*p)) {
        p++;
    }

    /* Check for sign */
    negative = false;
    if (*p == '-') {
        negative = true;
        p++;
    } else if (*p == '+') {
        p++;
    }

    /* Validate and count digits */
    digitsStart = p;
    len = 0;
    while (*p != '\0') {
        if (!isDigitChar(*p)) {
            free(num);
            return NULL;
        }
        len++;
        p++;
    }

    /* Empty digits */
    if (len == 0) {
        free(num);
        return NULL;
    }

    /* Copy digits to temp buffer for processing */
    digitsCopy = (char*)malloc(len + 1);
    if (digitsCopy == NULL) {
        free(num);
        return NULL;
    }
    memcpy(digitsCopy, digitsStart, len);
    digitsCopy[len] = '\0';

    /* Remove leading zeros from string before converting */
    digitsTrimmed = digitsCopy;
    while (*digitsTrimmed == '0' && *(digitsTrimmed + 1) != '\0') {
        digitsTrimmed++;
    }

    /* Convert string to uint32_t array */
    num->digits = stringToDigits(digitsTrimmed, &num->length);
    free(digitsCopy);

    if (num->digits == NULL) {
        free(num);
        return NULL;
    }

    num->capacity = num->length;

    /* Zero is never negative */
    if (num->length == 1 && num->digits[0] == 0) {
        num->isNegative = false;
    } else {
        num->isNegative = negative;
    }

    return num;
}

/**
 * @brief Creates a new BigNum initialized to zero
 */
BigNum* createBigNumZero(void) {
    BigNum* num;

    num = (BigNum*)malloc(sizeof(BigNum));
    if (num == NULL) {
        return NULL;
    }

    num->digits = (uint32_t*)malloc(sizeof(uint32_t));
    if (num->digits == NULL) {
        free(num);
        return NULL;
    }

    num->digits[0] = 0;
    num->length = 1;
    num->capacity = 1;
    num->isNegative = false;

    return num;
}

/**
 * @brief Creates a deep copy of a BigNum
 */
BigNum* copyBigNum(const BigNum* num) {
    BigNum* copy;

    if (num == NULL) {
        return NULL;
    }

    copy = (BigNum*)malloc(sizeof(BigNum));
    if (copy == NULL) {
        return NULL;
    }

    /* Allocate and copy digits array */
    copy->digits = (uint32_t*)malloc(num->length * sizeof(uint32_t));
    if (copy->digits == NULL) {
        free(copy);
        return NULL;
    }

    memcpy(copy->digits, num->digits, num->length * sizeof(uint32_t));
    copy->length = num->length;
    copy->capacity = num->length;
    copy->isNegative = num->isNegative;

    return copy;
}

/**
 * @brief Frees memory associated with a BigNum
 */
void destroyBigNum(BigNum* num) {
    if (num == NULL) {
        return;
    }

    if (num->digits != NULL) {
        free(num->digits);
    }

    free(num);
}

/**
 * @brief Checks if a BigNum is zero
 */
bool isZero(const BigNum* num) {
    if (num == NULL || num->digits == NULL) {
        return false;
    }

    return (num->length == 1 && num->digits[0] == 0);
}

/**
 * @brief Checks if two BigNums are equal
 */
bool isEqual(const BigNum* a, const BigNum* b) {
    if (a == NULL || b == NULL) {
        return false;
    }

    /* Same sign and same length */
    if (a->isNegative != b->isNegative) {
        return false;
    }

    if (a->length != b->length) {
        return false;
    }

    /* Compare digit arrays */
    return memcmp(a->digits, b->digits, a->length * sizeof(uint32_t)) == 0;
}

/**
 * @brief Compares absolute values of two BigNums
 * @return true if |a| < |b|, false otherwise
 */
bool isLessAbs(const BigNum* a, const BigNum* b) {
    size_t i;

    if (a == NULL || b == NULL) {
        return false;
    }

    /* Compare lengths first */
    if (a->length < b->length) {
        return true;
    }
    if (a->length > b->length) {
        return false;
    }

    /* Same length - compare digit by digit from most significant */
    for (i = a->length; i > 0; i--) {
        if (a->digits[i - 1] < b->digits[i - 1]) {
            return true;
        }
        if (a->digits[i - 1] > b->digits[i - 1]) {
            return false;
        }
    }

    /* Equal */
    return false;
}

/**
 * @brief Checks if first BigNum is less than second
 */
bool isLess(const BigNum* a, const BigNum* b) {
    if (a == NULL || b == NULL) {
        return false;
    }

    /* Handle different signs */
    if (a->isNegative && !b->isNegative) {
        return true;  /* negative < positive */
    }
    if (!a->isNegative && b->isNegative) {
        return false;  /* positive >= negative */
    }

    /* Same sign */
    if (a->isNegative) {
        /* Both negative: -5 < -3, so compare opposite */
        return isLessAbs(b, a);
    } else {
        /* Both positive */
        return isLessAbs(a, b);
    }
}

/**
 * @brief Checks if a BigNum is negative
 */
bool isNegative(const BigNum* num) {
    if (num == NULL) {
        return false;
    }

    return num->isNegative && !isZero(num);
}
