// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

#include "Print.h"

// An IPv4 address in network byte order, printed as a dotted quad like Arduino's IPAddress.
class IPAddress : public Printable {
public:
    IPAddress(uint32_t address = 0) : address_(address) {}
    uint8_t operator[](int index) const { return (address_ >> (8 * index)) & 0xFF; }
    operator uint32_t() const { return address_; }
    size_t printTo(Print &p) const override;

private:
    uint32_t address_;
};
