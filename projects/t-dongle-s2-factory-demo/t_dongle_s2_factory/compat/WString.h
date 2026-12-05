// SPDX-License-Identifier: MIT
// The part of Arduino's String class used by the sketch and TFT_eSPI.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string>

class String {
public:
    String(const char *cstr = "") : s_(cstr ? cstr : "") {}
    String(const std::string &s) : s_(s) {}
    explicit String(char c) : s_(1, c) {}
    explicit String(int value, unsigned char base = 10) : s_(format((long long)value, base)) {}
    explicit String(unsigned int value, unsigned char base = 10) : s_(format((unsigned long long)value, base)) {}
    explicit String(long value, unsigned char base = 10) : s_(format((long long)value, base)) {}
    explicit String(unsigned long value, unsigned char base = 10) : s_(format((unsigned long long)value, base)) {}

    unsigned int length() const { return s_.length(); }
    const char *c_str() const { return s_.c_str(); }
    char charAt(unsigned int index) const { return index < s_.length() ? s_[index] : 0; }
    char operator[](unsigned int index) const { return charAt(index); }
    void toCharArray(char *buf, unsigned int bufsize, unsigned int index = 0) const { getBytes((unsigned char *)buf, bufsize, index); }
    void getBytes(unsigned char *buf, unsigned int bufsize, unsigned int index = 0) const;

    String &operator+=(const String &rhs) { s_ += rhs.s_; return *this; }
    friend String operator+(const String &lhs, const String &rhs) { return String(lhs.s_ + rhs.s_); }
    friend bool operator==(const String &lhs, const String &rhs) { return lhs.s_ == rhs.s_; }
    friend bool operator!=(const String &lhs, const String &rhs) { return lhs.s_ != rhs.s_; }

private:
    static std::string format(long long value, unsigned char base);
    static std::string format(unsigned long long value, unsigned char base);
    std::string s_;
};
