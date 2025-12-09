/**
 * @file formatter.c
 * @brief Implementation of output formatting with two's complement
 */

#include "formatter.h"
#include "bignum_ops.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>

/* Helper: Convert BigNum to binary string (positive only) - OPTIMIZED for base-10^9 */
static char* decimalToBinary(const BigNum* num) {
    char* binary;
    size_t capacity;
    size_t length;
    size_t i;
    int bit;
    uint32_t* temp_digits;
    size_t temp_length;
    uint64_t carry;

    if (isZero(num)) {
        binary = (char*)malloc(2);
        if (binary) {
            binary[0] = '0';
            binary[1] = '\0';
        }
        return binary;
    }

    /* Allocate: worst case is num->length * 32 bits (each uint32_t = 32 bits max) */
    capacity = num->length * 32 + 1;
    binary = (char*)malloc(capacity);
    if (binary == NULL) return NULL;

    /* Copy digits for manipulation */
    temp_digits = (uint32_t*)malloc(num->length * sizeof(uint32_t));
    if (temp_digits == NULL) {
        free(binary);
        return NULL;
    }
    memcpy(temp_digits, num->digits, num->length * sizeof(uint32_t));
    temp_length = num->length;

    length = 0;

    /* Extract bits by repeatedly dividing by 2 */
    /* Optimize: divide entire array at once, not using BigNum operations */
    while (1) {
        /* Check if all digits are zero */
        int all_zero = 1;
        for (i = 0; i < temp_length; i++) {
            if (temp_digits[i] != 0) {
                all_zero = 0;
                break;
            }
        }
        if (all_zero) break;

        /* Get LSB (bit = lowest digit % 2) */
        bit = temp_digits[0] & 1;
        binary[length++] = '0' + bit;

        /* Divide entire array by 2 (right shift in base-10^9) */
        carry = 0;
        for (i = temp_length; i > 0; i--) {
            uint64_t current = ((uint64_t)carry * BASE) + temp_digits[i - 1];
            temp_digits[i - 1] = (uint32_t)(current / 2);
            carry = current % 2;
        }

        /* Trim leading zeros */
        while (temp_length > 1 && temp_digits[temp_length - 1] == 0) {
            temp_length--;
        }
    }

    binary[length] = '\0';
    free(temp_digits);

    /* Reverse (we built it backwards) */
    {
        char* reversed = stringDuplicate(binary);
        if (reversed) {
            reverseString(reversed);
        }
        free(binary);
        return reversed;
    }
}

/* Helper: Invert binary string and add 1 (two's complement) */
static char* applyTwosComplement(const char* binary) {
    char* inverted;
    size_t len;
    size_t i;
    int carry;

    len = strlen(binary);
    inverted = (char*)malloc(len + 2);  /* Extra space for possible overflow */
    if (inverted == NULL) return NULL;

    /* Invert all bits */
    for (i = 0; i < len; i++) {
        inverted[i] = (binary[i] == '0') ? '1' : '0';
    }
    inverted[len] = '\0';

    /* Add 1 */
    carry = 1;
    for (i = len; i > 0 && carry; i--) {
        if (inverted[i - 1] == '0') {
            inverted[i - 1] = '1';
            carry = 0;
        } else {
            inverted[i - 1] = '0';
        }
    }

    /* If still have carry, prepend 1 */
    if (carry) {
        memmove(inverted + 1, inverted, len + 1);
        inverted[0] = '1';
    }

    return inverted;
}

/**
 * @brief Formats a BigNum as a decimal string
 *
 * Uses bigNumToDecimalString() helper from bignum.c which handles
 * conversion from base-10^9 uint32_t array to decimal string.
 */
char* formatDecimal(const BigNum* num) {
    if (num == NULL || num->digits == NULL) return NULL;

    /* Use helper from bignum.c that handles base-10^9 conversion */
    return bigNumToDecimalString(num);
}

/**
 * @brief Formats a BigNum as a binary string with "0b" prefix
 */
char* formatBinary(const BigNum* num) {
    char* binary;
    char* withPrefix;
    size_t len;
    char leadingBit;

    if (num == NULL) return NULL;

    /* Handle zero specially */
    if (isZero(num)) {
        withPrefix = (char*)malloc(4);
        if (withPrefix) {
            strcpy(withPrefix, "0b0");
        }
        return withPrefix;
    }

    if (!num->isNegative) {
        /* Positive: standard conversion */
        BigNum* abs = copyBigNum(num);
        abs->isNegative = false;

        binary = decimalToBinary(abs);
        destroyBigNum(abs);
        if (binary == NULL) return NULL;

        /* Ensure leading bit is 0 (indicates positive) */
        leadingBit = binary[0];
        if (leadingBit == '1') {
            /* Prepend a 0 */
            len = strlen(binary);
            withPrefix = (char*)malloc(len + 4);  /* "0b" + "0" + binary + null */
            if (withPrefix) {
                strcpy(withPrefix, "0b0");
                strcat(withPrefix, binary);
            }
            free(binary);
        } else {
            /* Already has leading 0 */
            withPrefix = (char*)malloc(strlen(binary) + 3);
            if (withPrefix) {
                strcpy(withPrefix, "0b");
                strcat(withPrefix, binary);
            }
            free(binary);
        }
    } else {
        /* Negative: two's complement */
        BigNum* abs = copyBigNum(num);
        char* complement;

        abs->isNegative = false;

        binary = decimalToBinary(abs);
        destroyBigNum(abs);
        if (binary == NULL) return NULL;

        /* Apply two's complement */
        complement = applyTwosComplement(binary);
        free(binary);
        if (complement == NULL) return NULL;

        /* Ensure MSB is 1 for negative numbers in two's complement */
        if (complement[0] == '0') {
            /* Need to prepend 1 to indicate negative */
            size_t len = strlen(complement);
            char* newComp = (char*)malloc(len + 2);
            if (newComp) {
                newComp[0] = '1';
                strcpy(newComp + 1, complement);
                free(complement);
                complement = newComp;
            }
        } else {
            /* MSB is already 1, remove redundant leading 1s */
            /* Can remove '1' bits while next bit is also '1' */
            while (complement[0] == '1' && complement[1] == '1') {
                memmove(complement, complement + 1, strlen(complement));
            }
        }

        withPrefix = (char*)malloc(strlen(complement) + 3);
        if (withPrefix) {
            strcpy(withPrefix, "0b");
            strcat(withPrefix, complement);
        }
        free(complement);
    }

    return withPrefix;
}

/**
 * @brief Formats a BigNum as a hexadecimal string with "0x" prefix
 */
char* formatHexadecimal(const BigNum* num) {
    char* binary;
    char* hex;
    size_t binLen;
    size_t hexLen;
    size_t i, j;
    int val;
    const char hexDigits[] = "0123456789abcdef";
    char* withPrefix;

    if (num == NULL) return NULL;

    /* Handle zero specially */
    if (isZero(num)) {
        withPrefix = (char*)malloc(4);
        if (withPrefix) {
            strcpy(withPrefix, "0x0");
        }
        return withPrefix;
    }

    /* Get binary representation first */
    if (!num->isNegative) {
        /* Positive */
        BigNum* abs = copyBigNum(num);
        abs->isNegative = false;

        binary = decimalToBinary(abs);
        destroyBigNum(abs);
        if (binary == NULL) return NULL;

        /* Ensure leading bit is 0 (pad to multiple of 4) */
        binLen = strlen(binary);
        while (binLen % 4 != 0 || binary[0] == '1') {
            char* newBinary = (char*)malloc(binLen + 2);
            if (newBinary == NULL) {
                free(binary);
                return NULL;
            }
            newBinary[0] = '0';
            strcpy(newBinary + 1, binary);
            free(binary);
            binary = newBinary;
            binLen++;
        }
    } else {
        /* Negative: two's complement */
        BigNum* abs = copyBigNum(num);
        char* complement;

        abs->isNegative = false;

        binary = decimalToBinary(abs);
        destroyBigNum(abs);
        if (binary == NULL) return NULL;

        /* Ensure at least one leading 0 so two's complement gives leading 1 */
        binLen = strlen(binary);
        if (binary[0] == '1') {
            char* newBinary = (char*)malloc(binLen + 2);
            if (newBinary == NULL) {
                free(binary);
                return NULL;
            }
            newBinary[0] = '0';
            strcpy(newBinary + 1, binary);
            free(binary);
            binary = newBinary;
            binLen++;
        }

        /* Pad to multiple of 4 */
        while (binLen % 4 != 0) {
            char* newBinary = (char*)malloc(binLen + 2);
            if (newBinary == NULL) {
                free(binary);
                return NULL;
            }
            newBinary[0] = '0';
            strcpy(newBinary + 1, binary);
            free(binary);
            binary = newBinary;
            binLen++;
        }

        /* Apply two's complement */
        complement = applyTwosComplement(binary);
        free(binary);
        if (complement == NULL) return NULL;

        binary = complement;
        binLen = strlen(binary);
    }

    /* Convert binary to hex (4 bits = 1 hex digit) */
    hexLen = binLen / 4;
    hex = (char*)malloc(hexLen + 1);
    if (hex == NULL) {
        free(binary);
        return NULL;
    }

    for (i = 0, j = 0; i < binLen; i += 4, j++) {
        val = ((binary[i] - '0') << 3) |
              ((binary[i + 1] - '0') << 2) |
              ((binary[i + 2] - '0') << 1) |
              (binary[i + 3] - '0');
        hex[j] = hexDigits[val];
    }
    hex[hexLen] = '\0';
    free(binary);

    /* Remove unnecessary leading digits (but preserve sign indication) */
    if (!num->isNegative) {
        /* Positive: remove leading 0s but keep one leading 0-7 digit */
        while (hex[0] == '0' && hex[1] != '\0' && hex[1] < '8') {
            memmove(hex, hex + 1, strlen(hex));
        }
    } else {
        /* Negative: remove leading Fs but keep one leading 8-F digit */
        while (hex[0] == 'f' && hex[1] != '\0' && hex[1] >= '8') {
            memmove(hex, hex + 1, strlen(hex));
        }
    }

    withPrefix = (char*)malloc(strlen(hex) + 3);
    if (withPrefix) {
        strcpy(withPrefix, "0x");
        strcat(withPrefix, hex);
    }
    free(hex);

    return withPrefix;
}
