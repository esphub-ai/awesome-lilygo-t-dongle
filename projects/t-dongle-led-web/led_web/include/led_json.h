// SPDX-License-Identifier: MIT
// JSON helpers for the web and EspHub replies. No dependencies: the host unit
// test (test/led_json_test.c, run by tests/led_json.test.js) compiles it alone.
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Writes {"ok":false,"error":"<message>"} into buf with message escaped as a JSON
// string. If buf is too small the message is cut before an escape sequence, so
// the output is still valid JSON (len must be at least 24). Returns the length
// written, or -1 if len is too small for an empty message.
int led_error_json(char *buf, size_t len, const char *message);

#ifdef __cplusplus
}
#endif
