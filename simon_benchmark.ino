#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return (x << r) | (x >> (32 - r)); }
static inline uint32_t rotr32(uint32_t x, int r) { return (x >> r) | (x << (32 - r)); }
static inline uint64_t rotl64(uint64_t x, int r) { return (x << r) | (x >> (64 - r)); }
static inline uint64_t rotr64(uint64_t x, int r) { return (x >> r) | (x << (64 - r)); }

const char Z2_STR[] = "10101111011100000011010010011000101000010001111110010110110011";
const char Z3_STR[] = "11011011101011000110010111100000010010001010011100110100001111";

// --- SIMON 64/96 ---
void simon64_96_ks(const uint32_t K[3], uint32_t rk[42]) {
  for (int i = 0; i < 3; i++) rk[i] = K[i];
  for (int i = 3; i < 42; i++) {
    uint32_t tmp = rotr32(rk[i - 1], 3);
    tmp ^= rotr32(tmp, 1);
    uint32_t z = (Z2_STR[(i - 3) % 62] - '0');
    rk[i] = ~rk[i - 3] ^ tmp ^ z ^ 3UL;
  }
}

// --- SIMON 64/128 ---
void simon64_128_ks(const uint32_t K[4], uint32_t rk[44]) {
  for (int i = 0; i < 4; i++) rk[i] = K[i];
  for (int i = 4; i < 44; i++) {
    uint32_t tmp = rotr32(rk[i - 1], 3) ^ rk[i - 3];
    tmp ^= rotr32(tmp, 1);
    uint32_t z = (Z3_STR[(i - 4) % 62] - '0');
    rk[i] = ~rk[i - 4] ^ tmp ^ z ^ 3UL;
  }
}

void simon64_enc(uint32_t &x, uint32_t &y, const uint32_t rk[], int rounds) {
  for (int i = 0; i < rounds; i++) {
    uint32_t f = (rotl32(x, 1) & rotl32(x, 8)) ^ rotl32(x, 2);
    uint32_t tmp = x;
    x = y ^ f ^ rk[i];
    y = tmp;
  }
}

void simon64_dec(uint32_t &x, uint32_t &y, const uint32_t rk[], int rounds) {
  for (int i = rounds - 1; i >= 0; i--) {
    uint32_t tmp = y;
    uint32_t f = (rotl32(tmp, 1) & rotl32(tmp, 8)) ^ rotl32(tmp, 2);
    y = x ^ f ^ rk[i];
    x = tmp;
  }
}

// --- SIMON 128/128 ---
void simon128_128_ks(const uint64_t K[2], uint64_t rk[68]) {
  for (int i = 0; i < 2; i++) rk[i] = K[i];
  for (int i = 2; i < 68; i++) {
    uint64_t tmp = rotr64(rk[i - 1], 3);
    tmp ^= rotr64(tmp, 1);
    uint64_t z = (Z2_STR[(i - 2) % 62] - '0');
    rk[i] = ~rk[i - 2] ^ tmp ^ z ^ 3ULL;
  }
}

void simon128_enc(uint64_t &x, uint64_t &y, const uint64_t rk[], int rounds) {
  for (int i = 0; i < rounds; i++) {
    uint64_t f = (rotl64(x, 1) & rotl64(x, 8)) ^ rotl64(x, 2);
    uint64_t tmp = x;
    x = y ^ f ^ rk[i];
    y = tmp;
  }
}

void simon128_dec(uint64_t &x, uint64_t &y, const uint64_t rk[], int rounds) {
  for (int i = rounds - 1; i >= 0; i--) {
    uint64_t tmp = y;
    uint64_t f = (rotl64(tmp, 1) & rotl64(tmp, 8)) ^ rotl64(tmp, 2);
    y = x ^ f ^ rk[i];
    x = tmp;
  }
}

void setup() {
  Serial.begin(115200);
  const int ITERS = 500;
  unsigned long t0, t1;

  Serial.println("=== SIMON BENCHMARK (Arduino Uno 16MHz) ===");

  // 1. SIMON-64/96
  uint32_t k96[3] = {0x03020100, 0x0b0a0908, 0x13121110};
  uint32_t rk96[42];
  t0 = micros();
  for (int i = 0; i < ITERS; i++) simon64_96_ks(k96, rk96);
  t1 = micros();
  float ks96 = (t1 - t0) / (float)ITERS;

  volatile uint32_t x = 0x6f722067, y = 0x6e696c63;
  uint32_t tx = x, ty = y;
  simon64_enc(tx, ty, rk96, 42);
  Serial.print("64/96 Test Vector: ");
  Serial.println((tx == 0x5ca2e27f && ty == 0x111a8fc8) ? "PASS" : "FAIL");

  t0 = micros();
  for (int i = 0; i < ITERS; i++) { tx = x; ty = y; simon64_enc(tx, ty, rk96, 42); }
  t1 = micros();
  float enc96 = (t1 - t0) / (float)ITERS;

  t0 = micros();
  for (int i = 0; i < ITERS; i++) { tx = 0x5ca2e27f; ty = 0x111a8fc8; simon64_dec(tx, ty, rk96, 42); }
  t1 = micros();
  float dec96 = (t1 - t0) / (float)ITERS;

  Serial.print("64/96 -> KS(us): "); Serial.print(ks96);
  Serial.print(" | Enc(us): "); Serial.print(enc96);
  Serial.print(" | Dec(us): "); Serial.print(dec96);
  Serial.print(" | KeyRAM(B): "); Serial.println(sizeof(rk96));

  // 2. SIMON-64/128
  uint32_t k128[4] = {0x03020100, 0x0b0a0908, 0x13121110, 0x1b1a1918};
  uint32_t rk128[44];
  t0 = micros();
  for (int i = 0; i < ITERS; i++) simon64_128_ks(k128, rk128);
  t1 = micros();
  float ks128 = (t1 - t0) / (float)ITERS;

  tx = 0x656b696c; ty = 0x20646e75;
  simon64_enc(tx, ty, rk128, 44);
  Serial.print("64/128 Test Vector: ");
  Serial.println((tx == 0x44c8fc20 && ty == 0xb9dfa07a) ? "PASS" : "FAIL");

  t0 = micros();
  for (int i = 0; i < ITERS; i++) { tx = 0x656b696c; ty = 0x20646e75; simon64_enc(tx, ty, rk128, 44); }
  t1 = micros();
  float enc128 = (t1 - t0) / (float)ITERS;

  t0 = micros();
  for (int i = 0; i < ITERS; i++) { tx = 0x44c8fc20; ty = 0xb9dfa07a; simon64_dec(tx, ty, rk128, 44); }
  t1 = micros();
  float dec128 = (t1 - t0) / (float)ITERS;

  Serial.print("64/128 -> KS(us): "); Serial.print(ks128);
  Serial.print(" | Enc(us): "); Serial.print(enc128);
  Serial.print(" | Dec(us): "); Serial.print(dec128);
  Serial.print(" | KeyRAM(B): "); Serial.println(sizeof(rk128));

  // 3. SIMON-128/128
  uint64_t k128_128[2] = {0x0706050403020100ULL, 0x0f0e0d0c0b0a0908ULL};
  uint64_t rk128_128[68];
  t0 = micros();
  for (int i = 0; i < ITERS; i++) simon128_128_ks(k128_128, rk128_128);
  t1 = micros();
  float ks128_128 = (t1 - t0) / (float)ITERS;

  uint64_t x64 = 0x6373656420737265ULL, y64 = 0x6c6c657661727420ULL;
  simon128_enc(x64, y64, rk128_128, 68);
  Serial.print("128/128 Test Vector: ");
  Serial.println((x64 == 0x49681b1e1e54fe3fULL && y64 == 0x65aa832af84e0bbcULL) ? "PASS" : "FAIL");

  t0 = micros();
  for (int i = 0; i < ITERS; i++) { x64 = 0x6373656420737265ULL; y64 = 0x6c6c657661727420ULL; simon128_enc(x64, y64, rk128_128, 68); }
  t1 = micros();
  float enc128_128 = (t1 - t0) / (float)ITERS;

  t0 = micros();
  for (int i = 0; i < ITERS; i++) { x64 = 0x49681b1e1e54fe3fULL; y64 = 0x65aa832af84e0bbcULL; simon128_dec(x64, y64, rk128_128, 68); }
  t1 = micros();
  float dec128_128 = (t1 - t0) / (float)ITERS;

  Serial.print("128/128 -> KS(us): "); Serial.print(ks128_128);
  Serial.print(" | Enc(us): "); Serial.print(enc128_128);
  Serial.print(" | Dec(us): "); Serial.print(dec128_128);
  Serial.print(" | KeyRAM(B): "); Serial.println(sizeof(rk128_128));
}

void loop() {}
