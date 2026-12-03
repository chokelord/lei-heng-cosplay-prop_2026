#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// Arduino Nano: DFPlayer TX -> D8, DFPlayer RX <- D9 (1k ohm series resistor recommended)
const uint8_t DF_RX_PIN = 8;
const uint8_t DF_TX_PIN = 9;
const uint8_t B1_PIN = 2;
const uint8_t B2_PIN = 3;

SoftwareSerial dfSerial(DF_RX_PIN, DF_TX_PIN);
DFRobotDFPlayerMini player;

// Files in /MP3/0001.mp3 ... /MP3/0006.mp3
const uint16_t ULTIMATE = 1;
const uint16_t SKILLS[] = {2, 3, 4, 5};
const uint16_t RELOAD = 6;
uint8_t nextSkill = 0;

// A short chord window allows near-simultaneous B1+B2 to count as reload.
const unsigned long DEBOUNCE_MS = 25;
const unsigned long CHORD_MS = 90;
bool stable1 = false, stable2 = false;
bool raw1 = false, raw2 = false;
unsigned long change1 = 0, change2 = 0;
unsigned long firstPressAt = 0;
uint8_t pending = 0; // 0 none, 1 B1, 2 B2
bool chordHandled = false;

void playFile(uint16_t number) {
  player.stop();
  delay(25);
  player.playMp3Folder(number);
  Serial.print(F("Play /MP3/"));
  if (number < 10) Serial.print(F("000"));
  else if (number < 100) Serial.print(F("00"));
  else if (number < 1000) Serial.print(F("0"));
  Serial.println(number);
}

void doSingle(uint8_t which) {
  if (which == 1) {
    playFile(ULTIMATE);
  } else if (which == 2) {
    playFile(SKILLS[nextSkill]);
    nextSkill = (nextSkill + 1) % 4;
  }
}

void setup() {
  pinMode(B1_PIN, INPUT_PULLUP);
  pinMode(B2_PIN, INPUT_PULLUP);
  Serial.begin(9600);
  dfSerial.begin(9600);
  delay(800);
  if (!player.begin(dfSerial, true, true)) {
    Serial.println(F("DFPlayer init failed. Check wiring, power and SD card."));
    while (true) delay(1000);
  }
  player.volume(24); // 0..30
  Serial.println(F("Ready: B1=Ultimate, B2=next skill, B1+B2=Reload"));
}

void loop() {
  const unsigned long now = millis();
  const bool r1 = (digitalRead(B1_PIN) == LOW);
  const bool r2 = (digitalRead(B2_PIN) == LOW);
  if (r1 != raw1) { raw1 = r1; change1 = now; }
  if (r2 != raw2) { raw2 = r2; change2 = now; }

  const bool old1 = stable1;
  const bool old2 = stable2;
  if (now - change1 >= DEBOUNCE_MS) stable1 = raw1;
  if (now - change2 >= DEBOUNCE_MS) stable2 = raw2;

  const bool pressed1 = stable1 && !old1;
  const bool pressed2 = stable2 && !old2;

  if (!stable1 && !stable2) chordHandled = false;

  // Both pressed: reload once, suppress any pending single press.
  if (stable1 && stable2 && !chordHandled) {
    pending = 0;
    chordHandled = true;
    playFile(RELOAD);
    return;
  }

  // Ignore presses while one button remains held after a chord.
  if (chordHandled) return;

  if (pressed1 && !stable2 && pending == 0) {
    pending = 1;
    firstPressAt = now;
  }
  if (pressed2 && !stable1 && pending == 0) {
    pending = 2;
    firstPressAt = now;
  }

  if (pending != 0 && now - firstPressAt >= CHORD_MS) {
    const uint8_t action = pending;
    pending = 0;
    doSingle(action);
  }
}
