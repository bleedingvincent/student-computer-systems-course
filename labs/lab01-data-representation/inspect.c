#include <stdio.h>
#include <stdint.h>

void print_binary_8(uint8_t value)
{
    for (int i = 7; i >= 0; i--) {
        printf("%u", (value >> i) & 1u);
    }
}

int main(void)
{
    unsigned int input;
    printf("Enter 1-byte value (0-255): ");
    if (scanf("%u", &input) != 1 || input > 255) {
        printf("Invalid input. Enter a number between 0 and 255.\n");
        return 1;
    }

    uint8_t byte_val = (uint8_t)input;
    printf("\n--- 8-bit Inspection ---\n");
    printf("Decimal:      %u\n", byte_val);
    printf("Hexadecimal:  0x%02X\n", byte_val);
    printf("Binary:       ");
    print_binary_8(byte_val);
    printf("\n");

    if (byte_val >= 32 && byte_val <= 126) {
        printf("Character:    %c\n", byte_val);
    } else {
        printf("Character:    (non-printable)\n");
    }

    /* Додаткове завдання: інспекція 32-бітного числа та визначення endianness */
    uint32_t val32 = 0x12345678;
    unsigned char *p = (unsigned char *)&val32;

    printf("\n--- 32-bit Inspection ---\n");
    printf("Value: 0x%08X\n", val32);
    printf("Size:  %zu bytes\n\n", sizeof(val32));

    printf("Memory:\n");
    for (size_t i = 0; i < sizeof(val32); i++) {
        printf("byte %zu: 0x%02X\n", i, p[i]);
    }

    printf("\nByte order: ");
    if (p[0] == 0x78) {
        printf("Little-endian\n");
    } else if (p[0] == 0x12) {
        printf("Big-endian\n");
    } else {
        printf("Unknown\n");
    }

    return 0;
}