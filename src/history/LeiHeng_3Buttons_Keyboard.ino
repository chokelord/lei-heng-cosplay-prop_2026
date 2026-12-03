#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// Nano: DFPlayer TX -> D10; DFPlayer RX <- D11 via 1k resistor
// Buttons: D3, D4, D5 -> switch -> GND
SoftwareSerial mp3Serial(10, 11);
DFRobotDFPlayerMini player;
const uint8_t BUTTON_PINS[3] = {3, 4, 5};
const unsigned long DEBOUNCE_MS = 30;
const unsigned long CHORD_WAIT_MS = 65;
const uint16_t TRACK_ULTIMATE = 1;
const uint16_t TRACK_RELOAD = 6;
const uint16_t B2_TRACKS[4] = {2, 3, 4, 5};
const char* B2_NAMES[4] = {"Iyeoncham-Explosion", "Samyeongyeok-Explosion", "Poksoecham", "Kwaedonamma"};
uint8_t b2Index = 0;
bool dfReady = false;
bool rawState[3] = {false, false, false};
bool stableState[3] = {false, false, false};
unsigned long rawChangedAt[3] = {0, 0, 0};
bool pendingAction = false;
uint8_t pendingButton = 0;
unsigned long pendingAt = 0;
bool chordConsumed = false;
bool b3UsedInChord = false;

void playTrack(uint16_t track) {
  Serial.print(F("Playing /MP3/"));
  if (track < 10) Serial.print(F("000"));
  else if (track < 100) Serial.print(F("00"));
  else if (track < 1000) Serial.print('0');
  Serial.println(track);
  if (!dfReady) {
    Serial.println(F("DFPlayer not connected: simulation only"));
    return;
  }
  player.stop();
  delay(25);
  player.playMp3Folder(track);
}
void showSelection() {
  Serial.print(F("B2 selected: "));
  Serial.print(B2_NAMES[b2Index]);
  Serial.print(F(" (/MP3/000"));
  Serial.print(B2_TRACKS[b2Index]);
  Serial.println(F(".mp3)"));
}
void nextSelection() {
  b2Index = (b2Index + 1) % 4;
  showSelection();
}
void handleKeyboard(char c) {
  switch (c) {
    case '1': Serial.println(F("Keyboard B1")); playTrack(TRACK_ULTIMATE); break;
    case '2': Serial.println(F("Keyboard B2")); showSelection(); playTrack(B2_TRACKS[b2Index]); break;
    case '3': Serial.println(F("Keyboard B3")); nextSelection(); break;
    case '4': Serial.println(F("Keyboard B3+B1")); playTrack(TRACK_RELOAD); break;
    case '5': Serial.println(F("Keyboard B3+B2")); playTrack(TRACK_RELOAD); break;
    case 's': case 'S': showSelection(); break;
    case '\n': case '\r': case ' ': break;
    default: Serial.println(F("Commands: 1 2 3 4 5 s")); break;
  }
}
void setup() {
  Serial.begin(9600);
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
    rawState[i] = (digitalRead(BUTTON_PINS[i]) == LOW);
    stableState[i] = rawState[i];
    rawChangedAt[i] = millis();
  }
  mp3Serial.begin(9600);
  dfReady = player.begin(mp3Serial, true, true);
  if (dfReady) {
    player.volume(24);
    Serial.println(F("DFPlayer ready"));
  } else {
    Serial.println(F("DFPlayer init failed; keyboard commands still show simulated actions"));
  }
  Serial.println(F("Keyboard: 1=B1 2=B2 3=B3 4=B3+B1 5=B3+B2 s=status"));
  showSelection();
}
void loop() {
  while (Serial.available() > 0) handleKeyboard((char)Serial.read());
  unsigned long now = millis();
  bool pressedEdge[3] = {false, false, false};
  bool releasedEdge[3] = {false, false, false};
  for (uint8_t i = 0; i < 3; i++) {
    bool reading = (digitalRead(BUTTON_PINS[i]) == LOW);
    if (reading != rawState[i]) {
      rawState[i] = reading;
      rawChangedAt[i] = now;
    }
    if (now - rawChangedAt[i] >= DEBOUNCE_MS && stableState[i] != rawState[i]) {
      stableState[i] = rawState[i];
      pressedEdge[i] = stableState[i];
      releasedEdge[i] = !stableState[i];
    }
  }
  const bool b1 = stableState[0], b2 = stableState[1], b3 = stableState[2];
  const bool chord = b3 && (b1 || b2);
  if (chord) {
    pendingAction = false;
    b3UsedInChord = true;
    if (!chordConsumed) {
      playTrack(TRACK_RELOAD);
      chordConsumed = true;
    }
    return;
  }
  if (!b1 && !b2) chordConsumed = false;
  if (releasedEdge[2] && !b3UsedInChord && !b1 && !b2) nextSelection();
  if (releasedEdge[2]) b3UsedInChord = false;
  if (pressedEdge[0] && !chordConsumed) {
    pendingAction = true; pendingButton = 0; pendingAt = now;
  } else if (pressedEdge[1] && !chordConsumed) {
    pendingAction = true; pendingButton = 1; pendingAt = now;
  }
  if (pendingAction && now - pendingAt >= CHORD_WAIT_MS) {
    pendingAction = false;
    if (!b3 && !chordConsumed) {
      if (pendingButton == 0) playTrack(TRACK_ULTIMATE);
      else playTrack(B2_TRACKS[b2Index]);
    }
  }
}
