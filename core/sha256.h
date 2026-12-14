// A small SHA-256 (FIPS 180-4), used to check that the user-supplied game library is the build this port supports.
#pragma once
#include <stddef.h>
#include <stdint.h>

// Writes the 64 lowercase hex digits (plus a terminating NUL) of the digest of data[0..len) to out.
void sha256_hex(const uint8_t* data, size_t len, char out[65]);
