#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <RTClib.h>

namespace {
constexpr int kScreenWidth = 320;
constexpr int kScreenHeight = 240;

constexpr uint8_t kPinSda = 21;
constexpr uint8_t kPinScl = 22;
constexpr uint8_t kPinTftCs = 5;
constexpr uint8_t kPinTftDc = 16;
constexpr uint8_t kPinEncoderClk = 32;
constexpr uint8_t kPinEncoderDt = 33;
constexpr uint8_t kPinEncoderSw = 25;
constexpr uint8_t kPinIrLearn = 27;
constexpr uint8_t kPinIrTx = 26;

constexpr uint16_t kColorBg = ILI9341_BLACK;
constexpr uint16_t kColorPanel = 0x18E3;
constexpr uint16_t kColorPanelAlt = 0x2104;
constexpr uint16_t kColorText = ILI9341_WHITE;
constexpr uint16_t kColorMuted = 0x9CD3;
constexpr uint16_t kColorAccent = 0x07FF;
constexpr uint16_t kColorWarm = 0xFDCB;
constexpr uint16_t kColorDanger = 0xF986;

Adafruit_ILI9341 tft(kPinTftCs, kPinTftDc);
RTC_DS1307 rtc;

enum class View {
  IdleClock,
  MainMenu,
  ClockDesign,
  MusicPlayer,
  RemoteControl,
};

enum class ClockFace {
  Analog,
  Digital,
  Minimal,
};

const char* const kMainMenuItems[] = {
    "Clock",
    "Music",
    "Remote",
};

const char* const kRemoteItems[] = {
    "AC power",
    "AC temp",
    "Projector",
};

constexpr int kMainMenuCount = sizeof(kMainMenuItems) / sizeof(kMainMenuItems[0]);
constexpr int kRemoteItemCount = sizeof(kRemoteItems) / sizeof(kRemoteItems[0]);

View view = View::IdleClock;
ClockFace clockFace = ClockFace::Analog;

int mainMenuIndex = 0;
int remoteIndex = 0;
int lastEncoderClk = HIGH;
bool displayDirty = true;

bool acEnabled = true;
int acTargetTempC = 24;
bool projectorEnabled = false;
bool rtcAvailable = false;
bool editingAcTemp = false;

bool musicPlaying = true;
uint8_t musicFrame = 0;
unsigned long lastMusicFrameAt = 0;
unsigned long lastClockRefreshAt = 0;
int lastRenderedClockMinute = -1;

int wrapIndex(int value, int count) {
  if (value < 0) {
    return count - 1;
  }
  if (value >= count) {
    return 0;
  }
  return value;
}

void markDirty() {
  displayDirty = true;
}

const char* viewName(View value) {
  switch (value) {
    case View::IdleClock:
      return "IdleClock";
    case View::MainMenu:
      return "MainMenu";
    case View::ClockDesign:
      return "ClockDesign";
    case View::MusicPlayer:
      return "MusicPlayer";
    case View::RemoteControl:
      return "RemoteControl";
  }
  return "Unknown";
}

const char* clockFaceName(ClockFace value) {
  switch (value) {
    case ClockFace::Analog:
      return "Analog";
    case ClockFace::Digital:
      return "Digital";
    case ClockFace::Minimal:
      return "Minimal";
  }
  return "Unknown";
}

void setView(View nextView) {
  if (view != nextView) {
    Serial.print("[view] ");
    Serial.print(viewName(view));
    Serial.print(" -> ");
    Serial.println(viewName(nextView));
  }
  view = nextView;
  markDirty();
}

void setText(uint16_t color, uint8_t size) {
  tft.setTextColor(color);
  tft.setTextSize(size);
}

void drawText(const char* text, int x, int y, uint16_t color, uint8_t size) {
  setText(color, size);
  tft.setCursor(x, y);
  tft.print(text);
}

void drawCenteredText(const char* text, int y, uint16_t color, uint8_t size) {
  int16_t x1 = 0;
  int16_t y1 = 0;
  uint16_t w = 0;
  uint16_t h = 0;
  tft.setTextSize(size);
  tft.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
  tft.setCursor((kScreenWidth - w) / 2, y);
  tft.setTextColor(color);
  tft.print(text);
}

void drawShell(const char* title, const char* detail = nullptr) {
  tft.fillScreen(kColorBg);
  tft.fillRoundRect(12, 10, 296, 36, 8, kColorPanel);
  drawText(title, 24, 21, kColorText, 2);
  if (detail != nullptr) {
    drawText(detail, 210, 22, kColorMuted, 1);
  }
}

void drawCard(int x, int y, int w, int h, bool selected) {
  const uint16_t fill = selected ? kColorAccent : kColorPanel;
  const uint16_t outline = selected ? kColorText : kColorPanelAlt;
  tft.fillRoundRect(x, y, w, h, 8, fill);
  tft.drawRoundRect(x, y, w, h, 8, outline);
}

void pulseIrLed(uint8_t count) {
  Serial.print("[ir] tx pulses: ");
  Serial.println(count);

  for (uint8_t i = 0; i < count; i++) {
    digitalWrite(kPinIrTx, HIGH);
    delay(70);
    digitalWrite(kPinIrTx, LOW);
    delay(60);
  }
}

void currentTime(uint8_t& hours, uint8_t& minutes, uint8_t& seconds) {
  if (rtcAvailable) {
    const DateTime now = rtc.now();
    hours = now.hour();
    minutes = now.minute();
    seconds = now.second();
    return;
  }

  const uint32_t elapsedSeconds = millis() / 1000;
  hours = (elapsedSeconds / 3600) % 24;
  minutes = (elapsedSeconds / 60) % 60;
  seconds = elapsedSeconds % 60;
}

void drawStatusBar(uint8_t hours, uint8_t minutes) {
  char status[22];
  snprintf(status, sizeof(status), "%02u:%02u  AC %dC", static_cast<unsigned>(hours),
           static_cast<unsigned>(minutes), acTargetTempC);
  drawText(status, 22, 218, kColorMuted, 1);
  drawText(rtcAvailable ? "RTC" : "RTC fallback", 245, 218,
           rtcAvailable ? kColorAccent : kColorDanger, 1);
}

void drawAnalogClock(uint8_t hours, uint8_t minutes, uint8_t seconds) {
  (void)seconds;

  constexpr int cx = 160;
  constexpr int cy = 124;
  constexpr int radius = 78;

  tft.fillCircle(cx, cy, radius + 8, 0x0861);
  tft.drawCircle(cx, cy, radius, kColorText);
  tft.drawCircle(cx, cy, radius - 1, kColorPanelAlt);
  tft.fillCircle(cx, cy, 4, kColorWarm);

  for (int i = 0; i < 12; i++) {
    const float angle = (i * 30 - 90) * DEG_TO_RAD;
    const int x1 = cx + cos(angle) * (radius - (i % 3 == 0 ? 12 : 7));
    const int y1 = cy + sin(angle) * (radius - (i % 3 == 0 ? 12 : 7));
    const int x2 = cx + cos(angle) * radius;
    const int y2 = cy + sin(angle) * radius;
    tft.drawLine(x1, y1, x2, y2, i % 3 == 0 ? kColorText : kColorMuted);
  }

  const float minuteAngle = (minutes * 6 - 90) * DEG_TO_RAD;
  const float hourAngle = (((hours % 12) * 30) + minutes * 0.5 - 90) * DEG_TO_RAD;

  tft.drawLine(cx, cy, cx + cos(hourAngle) * 38, cy + sin(hourAngle) * 38,
               kColorText);
  tft.drawLine(cx, cy, cx + cos(minuteAngle) * 60, cy + sin(minuteAngle) * 60,
               kColorText);
}

void renderIdleClock() {
  uint8_t hours = 0;
  uint8_t minutes = 0;
  uint8_t seconds = 0;
  currentTime(hours, minutes, seconds);
  lastRenderedClockMinute = hours * 60 + minutes;

  char timeText[9];
  snprintf(timeText, sizeof(timeText), "%02u:%02u", static_cast<unsigned>(hours),
           static_cast<unsigned>(minutes));

  tft.fillScreen(kColorBg);

  if (clockFace == ClockFace::Analog) {
    drawText("ROOM OS", 18, 18, kColorMuted, 2);
    drawText("Analog", 238, 20, kColorMuted, 1);
    drawAnalogClock(hours, minutes, seconds);
  } else if (clockFace == ClockFace::Digital) {
    drawText("ROOM OS", 18, 18, kColorMuted, 2);
    drawCenteredText(timeText, 86, kColorText, 6);
    drawCenteredText("Digital clock", 158, kColorMuted, 2);
  } else {
    drawCenteredText(timeText, 82, kColorText, 7);
    drawCenteredText("Room OS", 170, kColorMuted, 2);
  }

  drawStatusBar(hours, minutes);
}

void renderMainMenu() {
  drawShell("Room OS", "main");

  for (int i = 0; i < kMainMenuCount; i++) {
    const int y = 66 + i * 52;
    const bool selected = i == mainMenuIndex;
    drawCard(24, y, 272, 40, selected);
    drawText(kMainMenuItems[i], 42, y + 12, selected ? kColorBg : kColorText, 2);
  }

  drawText("rotate select  press open  long press home", 28, 218, kColorMuted, 1);
}

void renderClockDesign() {
  drawShell("Clock", "design");
  drawCenteredText(clockFaceName(clockFace), 86, kColorText, 4);
  drawCenteredText("Rotate to choose the idle face", 150, kColorMuted, 2);
  drawCenteredText("Press to apply", 184, kColorAccent, 2);
}

void drawMusicDisc() {
  constexpr int cx = 105;
  constexpr int cy = 132;
  constexpr int outerRadius = 58;
  constexpr int innerRadius = 15;

  tft.fillCircle(cx, cy, outerRadius + 8, 0x1082);
  tft.drawCircle(cx, cy, outerRadius, kColorText);
  tft.drawCircle(cx, cy, outerRadius - 2, kColorMuted);
  tft.drawCircle(cx, cy, innerRadius, kColorAccent);
  tft.fillCircle(cx, cy, 4, kColorAccent);

  const int spoke = musicFrame % 12;
  const float angle = (spoke * 30 - 90) * DEG_TO_RAD;
  tft.drawLine(cx, cy, cx + cos(angle) * 45, cy + sin(angle) * 45, kColorWarm);
}

void renderMusicPlayer() {
  drawShell("Music", musicPlaying ? "playing" : "paused");
  drawMusicDisc();

  drawText(musicPlaying ? "Now playing" : "Paused", 190, 86, kColorText, 2);
  drawText("Spotify / YouTube", 190, 124, kColorMuted, 2);
  drawText("Phone event later", 190, 160, kColorMuted, 1);
  drawText("press play/pause  long press menu", 28, 218, kColorMuted, 1);
}

void renderRemoteControl() {
  drawShell("Remote", editingAcTemp ? "edit temp" : "AC / projector");

  char acTempText[18];
  snprintf(acTempText, sizeof(acTempText), "AC temp %dC", acTargetTempC);

  const char* labels[] = {
      acEnabled ? "AC power on" : "AC power off",
      acTempText,
      projectorEnabled ? "Projector on" : "Projector off",
  };

  for (int i = 0; i < kRemoteItemCount; i++) {
    const int y = 68 + i * 48;
    const bool selected = i == remoteIndex;
    drawCard(24, y, 272, 36, selected);
    drawText(labels[i], 42, y + 10, selected ? kColorBg : kColorText, 2);
  }

  drawText(editingAcTemp ? "rotate temp  press send  long press cancel"
                         : "rotate select  press action  long press menu",
           24, 218, kColorMuted, 1);
}

void render() {
  if (!displayDirty) {
    return;
  }

  switch (view) {
    case View::IdleClock:
      renderIdleClock();
      break;
    case View::MainMenu:
      renderMainMenu();
      break;
    case View::ClockDesign:
      renderClockDesign();
      break;
    case View::MusicPlayer:
      renderMusicPlayer();
      break;
    case View::RemoteControl:
      renderRemoteControl();
      break;
  }

  displayDirty = false;
}

void applyRemoteAction() {
  if (remoteIndex == 0) {
    acEnabled = !acEnabled;
    Serial.println(acEnabled ? "[remote] AC on" : "[remote] AC off");
    pulseIrLed(4);
    markDirty();
    return;
  }

  if (remoteIndex == 1) {
    if (!editingAcTemp) {
      editingAcTemp = true;
      Serial.println("[remote] edit AC temp");
      markDirty();
      return;
    }

    Serial.print("[remote] send AC temp ");
    Serial.println(acTargetTempC);
    pulseIrLed(5);
    editingAcTemp = false;
    markDirty();
    return;
  }

  projectorEnabled = !projectorEnabled;
  Serial.println(projectorEnabled ? "[remote] projector on" : "[remote] projector off");
  pulseIrLed(6);
  markDirty();
}

void handleRotate(int direction) {
  if (view == View::IdleClock) {
    setView(View::MainMenu);
    return;
  }

  if (view == View::MainMenu) {
    mainMenuIndex = wrapIndex(mainMenuIndex + direction, kMainMenuCount);
    Serial.print("[menu] ");
    Serial.println(kMainMenuItems[mainMenuIndex]);
    markDirty();
    return;
  }

  if (view == View::ClockDesign) {
    int faceIndex = static_cast<int>(clockFace);
    faceIndex = wrapIndex(faceIndex + direction, 3);
    clockFace = static_cast<ClockFace>(faceIndex);
    Serial.print("[clock] face ");
    Serial.println(clockFaceName(clockFace));
    markDirty();
    return;
  }

  if (view == View::RemoteControl) {
    if (editingAcTemp) {
      acTargetTempC = constrain(acTargetTempC + direction, 16, 30);
      Serial.print("[remote] AC target ");
      Serial.println(acTargetTempC);
      markDirty();
      return;
    }

    remoteIndex = wrapIndex(remoteIndex + direction, kRemoteItemCount);
    Serial.print("[remote] selected ");
    Serial.println(kRemoteItems[remoteIndex]);
    markDirty();
  }
}

void selectMainMenuItem() {
  if (mainMenuIndex == 0) {
    setView(View::ClockDesign);
    return;
  }
  if (mainMenuIndex == 1) {
    setView(View::MusicPlayer);
    return;
  }
  setView(View::RemoteControl);
}

void handleShortPress() {
  switch (view) {
    case View::IdleClock:
      setView(View::MainMenu);
      break;
    case View::MainMenu:
      selectMainMenuItem();
      break;
    case View::ClockDesign:
      Serial.print("[clock] applied ");
      Serial.println(clockFaceName(clockFace));
      setView(View::IdleClock);
      break;
    case View::MusicPlayer:
      musicPlaying = !musicPlaying;
      Serial.println(musicPlaying ? "[music] play" : "[music] pause");
      markDirty();
      break;
    case View::RemoteControl:
      applyRemoteAction();
      break;
  }
}

void handleLongPress() {
  if (view == View::IdleClock) {
    return;
  }

  Serial.println("[input] back");
  if (view == View::RemoteControl && editingAcTemp) {
    editingAcTemp = false;
    markDirty();
    return;
  }

  if (view == View::MainMenu) {
    setView(View::IdleClock);
  } else {
    setView(View::MainMenu);
  }
}

void handleSerialCommand(char command) {
  switch (command) {
    case 'h':
    case 'H':
      setView(View::IdleClock);
      break;
    case 'c':
    case 'C':
      setView(View::ClockDesign);
      break;
    case 'm':
    case 'M':
      setView(View::MusicPlayer);
      break;
    case 'r':
    case 'R':
      setView(View::RemoteControl);
      break;
    case 'a':
    case 'A':
      acEnabled = !acEnabled;
      Serial.println(acEnabled ? "[app-sim] AC on" : "[app-sim] AC off");
      pulseIrLed(4);
      markDirty();
      break;
    case 'p':
    case 'P':
      projectorEnabled = !projectorEnabled;
      Serial.println(projectorEnabled ? "[app-sim] projector on"
                                      : "[app-sim] projector off");
      pulseIrLed(6);
      markDirty();
      break;
    case '+':
      acTargetTempC = constrain(acTargetTempC + 1, 16, 30);
      Serial.print("[app-sim] AC target ");
      Serial.println(acTargetTempC);
      markDirty();
      break;
    case '-':
      acTargetTempC = constrain(acTargetTempC - 1, 16, 30);
      Serial.print("[app-sim] AC target ");
      Serial.println(acTargetTempC);
      markDirty();
      break;
    case '1':
      clockFace = ClockFace::Analog;
      Serial.println("[app-sim] clock face Analog");
      markDirty();
      break;
    case '2':
      clockFace = ClockFace::Digital;
      Serial.println("[app-sim] clock face Digital");
      markDirty();
      break;
    case '3':
      clockFace = ClockFace::Minimal;
      Serial.println("[app-sim] clock face Minimal");
      markDirty();
      break;
    case '\n':
    case '\r':
      break;
    default:
      Serial.print("[app-sim] unknown command: ");
      Serial.println(command);
      break;
  }
}

void pollSerialCommands() {
  while (Serial.available() > 0) {
    handleSerialCommand(static_cast<char>(Serial.read()));
  }
}

void pollEncoder() {
  const int clk = digitalRead(kPinEncoderClk);
  if (clk != lastEncoderClk) {
    if (clk == LOW) {
      const int dt = digitalRead(kPinEncoderDt);
      handleRotate(dt == HIGH ? 1 : -1);
    }
    lastEncoderClk = clk;
  }
}

void pollEncoderButton() {
  static int lastReading = HIGH;
  static int stableState = HIGH;
  static unsigned long readingChangedAt = 0;
  static unsigned long pressedAt = 0;
  static bool longPressHandled = false;

  const int reading = digitalRead(kPinEncoderSw);
  if (reading != lastReading) {
    readingChangedAt = millis();
    lastReading = reading;
  }

  if ((millis() - readingChangedAt) < 35 || reading == stableState) {
    if (stableState == LOW && !longPressHandled && (millis() - pressedAt) > 850) {
      handleLongPress();
      longPressHandled = true;
    }
    return;
  }

  stableState = reading;
  if (stableState == LOW) {
    pressedAt = millis();
    longPressHandled = false;
  } else if (!longPressHandled) {
    handleShortPress();
  }
}

void refreshClock() {
  if (view != View::IdleClock || displayDirty) {
    return;
  }

  const unsigned long now = millis();
  if (now - lastClockRefreshAt < 250) {
    return;
  }

  lastClockRefreshAt = now;

  uint8_t hours = 0;
  uint8_t minutes = 0;
  uint8_t seconds = 0;
  currentTime(hours, minutes, seconds);

  const int currentMinute = hours * 60 + minutes;
  if (currentMinute != lastRenderedClockMinute) {
    markDirty();
  }
}

void refreshMusic() {
  if (view != View::MusicPlayer || !musicPlaying || displayDirty) {
    return;
  }

  const unsigned long now = millis();
  if (now - lastMusicFrameAt >= 180) {
    lastMusicFrameAt = now;
    musicFrame++;
    drawMusicDisc();
  }
}

void showBoot() {
  tft.fillScreen(kColorBg);
  drawCenteredText("Room OS", 78, kColorText, 4);
  drawCenteredText("TFT prototype", 132, kColorMuted, 2);
  drawCenteredText("Clock  Music  Remote", 174, kColorAccent, 2);
  delay(900);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("[boot] Room OS TFT V0");
  Serial.println("[boot] features: clock, music, AC/projector remote");

  pinMode(kPinEncoderClk, INPUT_PULLUP);
  pinMode(kPinEncoderDt, INPUT_PULLUP);
  pinMode(kPinEncoderSw, INPUT_PULLUP);
  pinMode(kPinIrLearn, INPUT_PULLUP);
  pinMode(kPinIrTx, OUTPUT);
  digitalWrite(kPinIrTx, LOW);

  Wire.begin(kPinSda, kPinScl);
  rtcAvailable = rtc.begin();
  Serial.println(rtcAvailable ? "[rtc] DS1307 ready" : "[rtc] not found");

  tft.begin();
  tft.setRotation(1);

  lastEncoderClk = digitalRead(kPinEncoderClk);
  showBoot();
  markDirty();
}

void loop() {
  pollSerialCommands();
  pollEncoder();
  pollEncoderButton();
  refreshClock();
  refreshMusic();
  render();
}
