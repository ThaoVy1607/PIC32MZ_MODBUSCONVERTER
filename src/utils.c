#include "utils.h"

/* ====================================
     Utils Function
=====================================*/
uint8_t utils_HexFromChars(char high, char low) {
    uint8_t hex_value = 0;

    if (isdigit(high)) {
        hex_value = (high - '0') << 4;
    } else if (high >= 'A' && high <= 'F') {
        hex_value = (high - 'A' + 10) << 4;
    } else if (high >= 'a' && high <= 'f') {
        hex_value = (high - 'a' + 10) << 4;
    } else {
        return 0;
    }

    if (isdigit(low)) {
        hex_value |= (low - '0');
    } else if (low >= 'A' && low <= 'F') {
        hex_value |= (low - 'A' + 10);
    } else if (low >= 'a' && low <= 'f') {
        hex_value |= (low - 'a' + 10);
    } else {
        return 0;
    }

    return hex_value;
}

void utils_HexStringToArray(const char* hex_string, uint8_t* hex_array, size_t array_size) {
    size_t hex_string_len = strlen(hex_string);
    size_t i;
    for (i = 0; i < hex_string_len / 2 && i < array_size; i++) {
        hex_array[i] = utils_HexFromChars(hex_string[2 * i], hex_string[2 * i + 1]);
    }
}

uint8_t utils_Make8(uint16_t var, uint8_t offset) {
    uint8_t value = 0;
    value = (uint8_t) ((var >> (8 * offset))&0x00FF);
    return value;
}

uint16_t utils_Make16(uint8_t high, uint8_t low) {
    uint16_t value = 0;
    value = (((uint16_t) high << 8)&0xFF00)+(uint16_t) low;
    return value;
}

void swap(uint16_t *a, uint16_t *b) {
    uint16_t temp = *a;
    *a = *b;
    *b = temp;
}

void utils_bubble_sort(uint16_t arr[], uint8_t n) {
    bool swapped;
    for (int i = 0; i < n - 1; i++) {
        swapped = false;
        for (int j = 0; j < n - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                swap(&arr[j], &arr[j + 1]);
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

