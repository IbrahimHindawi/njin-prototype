#pragma once
#include "core.h"

// i32 itos(int value, char* buffer);

i32 itos(int value, char* buffer) {
    char temp[12]; // Temporary buffer (enough for INT_MIN or INT_MAX with sign)
    int i = 0;
    bool is_negative = false;

    // Handle negative numbers
    if (value < 0) {
        is_negative = true;
        value = -value;
    }

    // Convert digits to characters in reverse order
    do {
        temp[i++] = (value % 10) + '0'; // Convert digit to character
        value /= 10;
    } while (value > 0);

    // Add negative sign if necessary
    if (is_negative) {
        temp[i++] = '-';
    }

    // Reverse the string into the buffer
    int j = 0;
    while (i > 0) {
        buffer[j++] = temp[--i];
    }
    buffer[j] = '\0'; // Null-terminate the string
    return j;
    // return j + 1;
}

// i32 strgetloc(char *str, char c) { }
