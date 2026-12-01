/*
  Arduino.h minimo para compilar a ProtocoloLab no PC (so para os testes).
  Imita apenas o que o emissor usa da classe Print.
*/
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
using std::isinf;
using std::isnan;

#define F(s) (s)

class Print {
public:
  virtual ~Print() {}
  virtual size_t write(uint8_t) = 0;
  virtual size_t write(const uint8_t *b, size_t n) { size_t k = 0; while (n--) k += write(*b++); return k; }
  size_t print(const char *s)      { size_t k = 0; while (*s) k += write((uint8_t)*s++); return k; }
  size_t print(char c)             { return write((uint8_t)c); }
  size_t print(unsigned long v)    { char b[24]; snprintf(b, sizeof b, "%lu", v); return print(b); }
  size_t print(int v)              { char b[16]; snprintf(b, sizeof b, "%d", v); return print(b); }
  size_t print(double v, int casas){ char b[32]; snprintf(b, sizeof b, "%.*f", casas, v); return print(b); }
};
