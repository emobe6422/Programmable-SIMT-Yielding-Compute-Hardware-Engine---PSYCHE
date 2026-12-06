#pragma once
#include <cstdio>
#include <cstdint>

//I got a really weird glitch when using backslash so i gave up and made it one (long) line
#define CHECK(actual, expected) do { auto a_ = (actual); auto e_ = (expected); if (a_ != e_) { printf("FAIL: %s line %d, %s = 0x%08X, expected 0x%08X\n", __FILE__, __LINE__, #actual, (uint32_t)a_, (uint32_t)e_); failures++; } } while (0)