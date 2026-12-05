// SPDX-License-Identifier: MIT
// Host test driver for led_error_json(): prints one reply per line for
// tests/led_json.test.js to parse. Usage: led_json_test <buffer size> <message>...
#include <stdio.h>
#include <stdlib.h>

#include "led_json.h"

int main(int argc, char **argv)
{
    if (argc < 3) return 2;
    size_t len = (size_t)atoi(argv[1]);
    char *buf = malloc(len ? len : 1);
    if (!buf) return 1;
    for (int i = 2; i < argc; ++i) {
        int n = led_error_json(buf, len, argv[i]);
        if (n < 0) {
            puts("ERROR");
        } else {
            fwrite(buf, 1, (size_t)n, stdout);
            putchar('\n');
        }
    }
    free(buf);
    return 0;
}
