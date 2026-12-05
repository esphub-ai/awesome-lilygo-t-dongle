// SPDX-License-Identifier: MIT
// Arduino's Print class (number formatting as in Arduino-ESP32 2.x Print.cpp).
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2

class Print;
class String;

class Printable {
public:
    virtual ~Printable() = default;
    virtual size_t printTo(Print &p) const = 0;
};

class Print {
public:
    virtual ~Print() = default;
    virtual size_t write(uint8_t c) = 0;
    virtual size_t write(const uint8_t *buffer, size_t size);
    size_t write(const char *str) { return str ? write((const uint8_t *)str, strlen(str)) : 0; }
    size_t write(const char *buffer, size_t size) { return write((const uint8_t *)buffer, size); }

    size_t print(const String &s);
    size_t print(const char str[]) { return write(str); }
    size_t print(char c) { return write((uint8_t)c); }
    size_t print(unsigned char n, int base = DEC) { return print((unsigned long)n, base); }
    size_t print(int n, int base = DEC) { return print((long)n, base); }
    size_t print(unsigned int n, int base = DEC) { return print((unsigned long)n, base); }
    size_t print(long n, int base = DEC);
    size_t print(unsigned long n, int base = DEC);
    size_t print(long long n, int base = DEC);
    size_t print(unsigned long long n, int base = DEC);
    size_t print(double n, int digits = 2);
    size_t print(const Printable &p) { return p.printTo(*this); }

    size_t println(void) { return print("\r\n"); }
    template <typename T> size_t println(const T &value) { size_t n = print(value); return n + println(); }
    template <typename T> size_t println(const T &value, int format)
    {
        size_t n = print(value, format);
        return n + println();
    }
    size_t println(const char str[]) { size_t n = print(str); return n + println(); }

    int printf(const char *format, ...) __attribute__((format(printf, 2, 3)));

private:
    size_t printNumber(unsigned long long n, uint8_t base);
    size_t printFloat(double number, uint8_t digits);
};
