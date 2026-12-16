#include "Board.h"

constexpr uint32_t SECOND_MS = 1000;  // 测试时可临时改成 10，计时加快 100 倍
int workMinutes = 25, restMinutes = 5;
bool started = false, running = false, workPhase = true;
bool previewRest = false;
uint32_t remainingMs = 0, lastTick = 0, previewAt = 0;
int lastShown = -1;

uint32_t durationMs(bool work) {
  return uint32_t(work ? workMinutes : restMinutes) * 60UL * SECOND_MS;
}

void updateIndicator() {
  if (started && !running) board::color(16, 12, 0);
  else if (previewRest || !workPhase) board::color(0, 0, 18);
  else board::color(0, 15, 0);
  lastShown = -1;  // 立即刷新串口，即便剩余秒数没有改变
}

void resetTimer() {
  started = false;
  running = false;
  workPhase = true;
  previewRest = false;
  remainingMs = durationMs(true);
  updateIndicator();
}

void advanceTimer(uint32_t now) {
  uint32_t elapsed = now - lastTick;
  lastTick = now;
  if (!running) return;
  // 保留跨阶段时多走的毫秒，减少长时间运行时的累计误差。
  while (elapsed >= remainingMs) {
    elapsed -= remainingMs;
    workPhase = !workPhase;
    remainingMs = durationMs(workPhase);
    board::beep(workPhase ? 1320 : 784, 350);
    updateIndicator();
  }
  remainingMs -= elapsed;
}

void setup() {
  Serial.begin(115200);
  board::beginKeys();
  board::beginDisplay();
  board::beginPixels();
  resetTimer();
  Serial.println("K1 start/pause, K2 reset, K3 work +5, K4 rest +1");
}

void loop() {
  uint32_t now = millis();
  advanceTimer(now);
  bool toggle = board::pressed(0), reset = board::pressed(1);
  bool moreWork = board::pressed(2), moreRest = board::pressed(3);
  if (reset) {
    resetTimer();
  } else if (toggle) {
    previewRest = false;
    started = true;
    running = !running;
    updateIndicator();
  } else if (!started && (moreWork || moreRest)) {
    if (moreWork) {
      workMinutes = workMinutes >= 60 ? 5 : workMinutes + 5;
      remainingMs = durationMs(true);
    } else {
      restMinutes = restMinutes >= 15 ? 1 : restMinutes + 1;
    }
    previewRest = !moreWork;
    previewAt = now;
    Serial.printf("Work %d min   rest %d min\n", workMinutes, restMinutes);
    updateIndicator();
  }
  if (previewRest && now - previewAt >= 2000) {
    previewRest = false;
    updateIndicator();
  }

  uint32_t displayMs = previewRest ? durationMs(false) : remainingMs;
  int seconds = int((displayMs + SECOND_MS - 1) / SECOND_MS);
  if (seconds != lastShown) {
    lastShown = seconds;
    board::showTime(seconds / 60, seconds % 60);
    Serial.printf("%s   %s   %02d:%02d\n", !started ? "Ready" : (running ? "Run" : "Paused"),
                  previewRest || !workPhase ? "rest" : "work", seconds / 60, seconds % 60);
  }
  delay(5);
}
