/*******************************************************************************
* genterp [tests]                                                printf_oracle.c
*
*   The C library's printf, as an oracle for the wasm glue's formatReal
* (glue_reals.mjs, HX8). Each line of standard input is a case: the
* conversion's letter, its precision, its flags (1 `+`, 2 space, 4 `#`)
* and the double's bits in hexadecimal; each line of standard output is
* what printf writes for it. Its answers are those of the C library it is
* linked with: glibc rounds an exact tie to the even digit.
*
*     out/printf_oracle < CASES
*
*
* path:      /tests/genterp/wasm/printf_oracle.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*******************************************************************************/

// std
#include <stdint.h>
#include <stdio.h>
#include <string.h>


int
main(void)
{
    char               line[128];
    char               format[16];
    char               text[2048];
    char               conversion;
    int                precision;
    unsigned           flags;
    unsigned long long bits;
    double             value;
    size_t             at;

    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        if (sscanf(line, " %c %d %u %llx",
                   &conversion, &precision, &flags, &bits) != 4)
        {
            continue;
        }

        memcpy(&value, &bits, sizeof(value));

        at              = 0u;
        format[at++]    = '%';

        if ((flags & 1u) != 0u)
        {
            format[at++] = '+';
        }

        if ((flags & 2u) != 0u)
        {
            format[at++] = ' ';
        }

        if ((flags & 4u) != 0u)
        {
            format[at++] = '#';
        }

        format[at++] = '.';
        format[at++] = '*';
        format[at++] = conversion;
        format[at]   = '\0';

        snprintf(text, sizeof(text), format, precision, value);
        puts(text);
    }

    return 0;
}
