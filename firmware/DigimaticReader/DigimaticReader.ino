// DigimaticReader - read Mitutoyo (and iGaging Origin) Digimatic SPC output: micrometers, calipers,
// indicators, linear scales. Prints each reading with sign and units over serial.
// Steve Spence (KK4HFJ) - https://kk4hfj.com/
// 2026 cleanup of the Instructable "Interfacing a Digital Micrometer to a Microcontroller".
// Bit-reading approach from the original with Mark Burmistrak's modifications.
//
//   Digimatic cable (2x5 header): DATA -> D2, CLK -> D3, GND -> GND
//   REQ -> PN2222A collector; base via 10k from D5; emitter GND (Arduino HIGH pulls REQ low)
//   Cable "data" button -> D4 (10k pull-up to +5 V, as in the original; INPUT_PULLUP also works)
//
// Digimatic frame: 13 nibbles, LSB first, clocked out after REQ goes low:
//   d1-d4 = 0xF, d5 = sign (0 = +, 8 = -), d6-d11 = six BCD digits (MSD first),
//   d12 = decimal point position (0-5), d13 = unit (0 = mm, 1 = inch)

const uint8_t DAT = 2, CLK = 3, BTN = 4, REQ = 5;
const uint16_t TIMEOUT_MS = 200;      // no gauge / cable unplugged -> give up instead of hanging
const uint16_t READ_EVERY_MS = 100;
#define PRINT_ON_BUTTON_ONLY 0        // 1 = only send a reading when the cable's data button is pressed

struct Reading { bool ok; bool negative; long digits; uint8_t decimals; bool inch; };

// Wait for a level on CLK, with a deadline. Returns false on timeout.
bool waitClk(uint8_t level, uint32_t deadline) {
  while (digitalRead(CLK) != level) if ((long)(millis() - deadline) > 0) return false;
  return true;
}

Reading readGauge() {
  Reading r = {false, false, 0, 0, false};
  uint8_t nib[13];
  uint32_t deadline = millis() + TIMEOUT_MS;
  digitalWrite(REQ, HIGH);                       // pull REQ low through the transistor
  for (uint8_t i = 0; i < 13; i++) {
    uint8_t k = 0;
    for (uint8_t b = 0; b < 4; b++) {
      if (!waitClk(HIGH, deadline) || !waitClk(LOW, deadline)) { digitalWrite(REQ, LOW); return r; }
      if (digitalRead(DAT)) k |= 1 << b;         // data valid on the falling edge, LSB first
    }
    nib[i] = k;
  }
  digitalWrite(REQ, LOW);

  for (uint8_t i = 0; i < 4; i++) if (nib[i] != 0xF) return r;   // bad sync
  if ((nib[4] != 0 && nib[4] != 8) || nib[11] > 5 || nib[12] > 1) return r;
  long v = 0;
  for (uint8_t i = 5; i <= 10; i++) {
    if (nib[i] > 9) return r;                    // not BCD - corrupt frame
    v = v * 10 + nib[i];
  }
  r.ok = true; r.negative = nib[4] == 8; r.digits = v; r.decimals = nib[11]; r.inch = nib[12] == 1;
  return r;
}

void printReading(const Reading &r) {
  // Print from the integer digits so no float rounding creeps in (0.00005" resolution needs 5 places)
  long scale = 1;
  for (uint8_t i = 0; i < r.decimals; i++) scale *= 10;
  if (r.negative) Serial.print('-');
  Serial.print(r.digits / scale);
  if (r.decimals) {
    Serial.print('.');
    long frac = r.digits % scale;
    for (long p = scale / 10; p > 1 && frac < p; p /= 10) Serial.print('0');
    Serial.print(frac);
  }
  Serial.println(r.inch ? F(" in") : F(" mm"));
}

void setup() {
  Serial.begin(9600);
  digitalWrite(REQ, LOW);
  pinMode(REQ, OUTPUT);
  pinMode(CLK, INPUT_PULLUP);
  pinMode(DAT, INPUT_PULLUP);
  pinMode(BTN, INPUT_PULLUP);
}

void loop() {
#if PRINT_ON_BUTTON_ONLY
  if (digitalRead(BTN) == HIGH) return;
  while (digitalRead(BTN) == LOW) delay(5);      // act on release
#endif
  Reading r = readGauge();
  if (r.ok) printReading(r);
  else Serial.println(F("no gauge / bad frame"));
  delay(READ_EVERY_MS);
}
