#include <SoftwareSerial.h>

#define DHTPIN 4

// Pin 2 = RX (Receiver), Pin 3 = TX (Sender)
SoftwareSerial linkSerial(2, 3);

static inline uint32_t rotl32(uint32_t x, int r) { return (x << r) | (x >> (32 - r)); }
static inline uint32_t rotr32(uint32_t x, int r) { return (x >> r) | (x << (32 - r)); }

const char Z3_STR[] = "11011011101011000110010111100000010010001010011100110100001111";
uint32_t rk[44];
uint16_t packetCounter = 1;

void simon64_128_ks(const uint32_t K[4]) {
  for (int i = 0; i < 4; i++) rk[i] = K[i];
  for (int i = 4; i < 44; i++) {
    uint32_t tmp = rotr32(rk[i - 1], 3) ^ rk[i - 3];
    tmp ^= rotr32(tmp, 1);
    uint32_t z = (Z3_STR[(i - 4) % 62] - '0');
    rk[i] = ~rk[i - 4] ^ tmp ^ z ^ 3UL;
  }
}

void simon64_enc(uint32_t &x, uint32_t &y) {
  for (int i = 0; i < 44; i++) {
    uint32_t f = (rotl32(x, 1) & rotl32(x, 8)) ^ rotl32(x, 2);
    uint32_t tmp = x;
    x = y ^ f ^ rk[i];
    y = tmp;
  }
}

void simon64_dec(uint32_t &x, uint32_t &y) {
  for (int i = 43; i >= 0; i--) {
    uint32_t tmp = y;
    uint32_t f = (rotl32(tmp, 1) & rotl32(tmp, 8)) ^ rotl32(tmp, 2);
    y = x ^ f ^ rk[i];
    x = tmp;
  }
}

// Direct DHT22 reader (no external library needed)
bool readDHT22(float &tempC) {
  uint8_t data[5] = {0};
  pinMode(DHTPIN, OUTPUT);
  digitalWrite(DHTPIN, LOW);
  delay(2);
  digitalWrite(DHTPIN, HIGH);
  delayMicroseconds(30);
  pinMode(DHTPIN, INPUT_PULLUP);

  if (pulseIn(DHTPIN, HIGH, 1000) == 0) return false;

  for (int i = 0; i < 40; i++) {
    uint32_t t = pulseIn(DHTPIN, HIGH, 1000);
    if (t == 0) return false;
    data[i / 8] <<= 1;
    if (t > 45) data[i / 8] |= 1;
  }

  if (((data[0] + data[1] + data[2] + data[3]) & 0xFF) != data[4]) return false;
  int16_t rawT = ((data[2] & 0x7F) << 8) | data[3];
  if (data[2] & 0x80) rawT = -rawT;
  tempC = rawT / 10.0;
  return true;
}

void setup() {
  Serial.begin(115200);
  linkSerial.begin(9600);
  uint32_t key[4] = {0x03020100, 0x0b0a0908, 0x13121110, 0x1b1a1918};
  simon64_128_ks(key);
  Serial.println("=== SIMON-64/128 Sensor-to-Receiver Demo ===");
  delay(1000);
}

void loop() {
  float temp = 0.0;
  if (!readDHT22(temp)) {
    delay(1000);
    return;
  }

  int16_t tempFixed = (int16_t)(temp * 100);
  uint32_t x = ((uint32_t)packetCounter << 16) | (uint16_t)tempFixed;
  uint32_t y = 0x53494D4F; // Tag "SIMO"

  // --- SENDER NODE ---
  simon64_enc(x, y);
  uint8_t channelBuf[8];
  memcpy(channelBuf, &x, 4);
  memcpy(channelBuf + 4, &y, 4);
  linkSerial.write(channelBuf, 8); // Transmit on Pin 3

  Serial.print("[SENDER]   Pkt #"); Serial.print(packetCounter);
  Serial.print(" | Temp: "); Serial.print(temp, 1); Serial.print(" C");
  Serial.print(" | Encrypted TX: ");
  for (int i = 0; i < 8; i++) {
    if (channelBuf[i] < 0x10) Serial.print("0");
    Serial.print(channelBuf[i], HEX);
  }
  Serial.println();

  delay(200);

  // --- RECEIVER NODE ---
  uint32_t rxX, rxY;
  memcpy(&rxX, channelBuf, 4);
  memcpy(&rxY, channelBuf + 4, 4);
  simon64_dec(rxX, rxY);

  int16_t decTempFixed = (int16_t)(rxX & 0xFFFF);
  uint16_t decPkt = (uint16_t)(rxX >> 16);
  bool tagOk = (rxY == 0x53494D4F);

  Serial.print("[RECEIVER] Pkt #"); Serial.print(decPkt);
  Serial.print(" | Decrypted Temp: "); Serial.print(decTempFixed / 100.0, 2);
  Serial.print(" C | Integrity Tag: ");
  Serial.println(tagOk ? "VALID" : "INVALID");
  Serial.println();

  packetCounter++;
  delay(2000);
}
