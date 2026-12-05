// SPDX-License-Identifier: MIT
#include "led_json.h"

#include <stdio.h>
#include <string.h>

int led_error_json(char *buf, size_t len, const char *message)
{
    static const char prefix[] = "{\"ok\":false,\"error\":\"";
    static const char suffix[] = "\"}";
    const size_t fixed = sizeof(prefix) - 1 + sizeof(suffix) - 1;
    if (!buf || len < fixed + 1) return -1;
    size_t n = sizeof(prefix) - 1;
    memcpy(buf, prefix, n);
    for (const unsigned char *p = (const unsigned char *)(message ? message : ""); *p; ++p) {
        char esc[7];
        size_t esc_len;
        if (*p == '"' || *p == '\\') {
            esc[0] = '\\';
            esc[1] = (char)*p;
            esc_len = 2;
        } else if (*p < 0x20) {
            esc_len = (size_t)snprintf(esc, sizeof(esc), "\\u%04x", *p);
        } else {
            esc[0] = (char)*p;
            esc_len = 1;
        }
        if (n + esc_len + sizeof(suffix) > len) break; // Keep room for "} and the NUL
        memcpy(buf + n, esc, esc_len);
        n += esc_len;
    }
    memcpy(buf + n, suffix, sizeof(suffix)); // Includes the NUL
    return (int)(n + sizeof(suffix) - 1);
}
