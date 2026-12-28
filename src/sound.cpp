// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "sound.h"

#include <Arduino.h>
#include <ESP_I2S.h>
#include <LittleFS.h>
#include <hal/hal_types.h>
#include <pixel_board.h>

#include "settings.h"

namespace sound {
namespace {

constexpr uint32_t kStackBytes = 4096;
constexpr size_t kChunk = 256;          // отсчётов за одну запись в I2S
constexpr uint32_t kDmaFrames = 6 * 240; // буферы DMA драйвера ESP_I2S

// Сигнал без файла: мотив тонами.
struct Note {
  uint16_t hz;
  uint16_t ms;
  uint16_t releaseMs; // затухание в конце ноты
  uint8_t degree;     // ступень 1…7, по ней отрисовка выбирает цвет
};
constexpr Note kLadder[] = {{977, 380, 8, 2}, {1096, 320, 8, 3}, {870, 600, 8, 1},
                            {435, 820, 8, 1}, {652, 3000, 1200, 5}};
constexpr size_t kLadderCount = sizeof(kLadder) / sizeof(kLadder[0]);
constexpr uint32_t kToneRate = 8000;
constexpr uint32_t kToneFadeMs = 8; // нарастание ноты, без щелчка
constexpr float kToneLevel = 0.5f;  // доля полной шкалы

volatile uint32_t s_tuneStartMs = 0;
volatile bool s_tuneStarted = false;

portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
bool s_busy = false;     // поток звука запущен
char s_pending[16] = ""; // ждущий запрос
uint32_t s_pendingMs = 0; // когда он появился
constexpr uint32_t kMaxHoldMs = 3000;
bool (*s_hold)() = nullptr;

I2SClass s_i2s;

#ifdef PIXEL_MEM_PROBE
void memLog(const char *what) {
  HAL_LOG_INFO("MEMP", "sound %s: free=%u largest=%u", what,
               (unsigned)heap_caps_get_free_size(MALLOC_CAP_DEFAULT),
               (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT));
}
#else
void memLog(const char *) {}
#endif

void holdPinsLow() {
  for (int pin : {PIXEL_I2S_BCLK_PIN, PIXEL_I2S_LRC_PIN, PIXEL_I2S_DIN_PIN}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
}

bool i2sStart(uint32_t rate) {
  s_i2s.setPins(PIXEL_I2S_BCLK_PIN, PIXEL_I2S_LRC_PIN, PIXEL_I2S_DIN_PIN);
  if (s_i2s.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    memLog("i2s on");
    return true;
  }
  HAL_LOG_WARN("SOUND", "I2S start failed at %lu Hz", (unsigned long)rate);
  holdPinsLow();
  return false;
}

// Тишина на весь объём DMA: write() возвращается раньше, чем звук прозвучал.
void i2sStop(uint32_t rate) {
  static const int16_t zeros[kChunk] = {};
  for (uint32_t left = kDmaFrames + rate / 50; left;) {
    const size_t n = left < kChunk ? left : kChunk;
    s_i2s.write((const uint8_t *)zeros, n * sizeof(int16_t));
    left -= n;
  }
  s_i2s.end();
  holdPinsLow();
  memLog("i2s off");
}

void writeScaled(int16_t *buf, size_t n) {
  const int32_t gain = settings::soundGainPct();
  for (size_t i = 0; i < n; ++i) buf[i] = (int16_t)((int32_t)buf[i] * gain / 100);
  s_i2s.write((const uint8_t *)buf, n * sizeof(int16_t));
}

uint16_t le16(const uint8_t *p) { return p[0] | (p[1] << 8); }
uint32_t le32(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

// Файл остаётся на начале отсчётов. Только моно, 16 бит, PCM.
bool openWav(File &f, uint32_t &rate, uint32_t &dataBytes) {
  uint8_t h[16];
  if (f.read(h, 12) != 12 || memcmp(h, "RIFF", 4) != 0 || memcmp(h + 8, "WAVE", 4) != 0) return false;
  bool fmtOk = false;
  while (f.read(h, 8) == 8) {
    const uint32_t size = le32(h + 4);
    if (memcmp(h, "data", 4) == 0) {
      dataBytes = size;
      return fmtOk;
    }
    if (memcmp(h, "fmt ", 4) == 0 && size >= 16) {
      if (f.read(h, 16) != 16) return false;
      rate = le32(h + 4);
      fmtOk = le16(h) == 1 && le16(h + 2) == 1 && le16(h + 14) == 16 && rate >= 8000 && rate <= 48000;
      if (!f.seek(f.position() + size - 16 + (size & 1))) return false;
    } else if (!f.seek(f.position() + size + (size & 1))) {
      return false;
    }
  }
  return false;
}

void playFile(File &f, const char *name) {
  uint32_t rate = 0, dataBytes = 0;
  if (!openWav(f, rate, dataBytes)) {
    HAL_LOG_WARN("SOUND", "%s: not a mono 16-bit PCM WAV", name);
    return;
  }
  if (!i2sStart(rate)) return;
  HAL_LOG_INFO("SOUND", "%s: %lu Hz, %.2f s, gain %u %%", name, (unsigned long)rate,
               (float)dataBytes / 2 / rate, settings::soundGainPct());
  int16_t buf[kChunk];
  for (uint32_t left = dataBytes / 2; left;) {
    const size_t want = left < kChunk ? left : kChunk;
    const size_t got = f.read((uint8_t *)buf, want * sizeof(int16_t)) / sizeof(int16_t);
    if (!got) break;
    writeScaled(buf, got);
    left -= got;
  }
  i2sStop(rate);
}

void playNotes(const Note *notes, size_t count) {
  const uint32_t fade = kToneRate * kToneFadeMs / 1000;
  int16_t buf[kChunk];
  for (size_t k = 0; k < count; ++k) {
    const uint32_t total = kToneRate * notes[k].ms / 1000;
    const uint32_t release = kToneRate * notes[k].releaseMs / 1000;
    const float step = 2.0f * PI * notes[k].hz / kToneRate;
    for (uint32_t i = 0; i < total;) {
      size_t n = 0;
      for (; n < kChunk && i < total; ++n, ++i) {
        const uint32_t tail = total - i;
        const float env = i < fade ? (float)i / fade : tail < release ? (float)tail / release : 1.0f;
        buf[n] = (int16_t)(sinf(step * i) * env * kToneLevel * 32767);
      }
      writeScaled(buf, n);
    }
  }
}

void playLadder(const char *name) {
  if (!i2sStart(kToneRate)) return;
  HAL_LOG_INFO("SOUND", "%s: no file, ladder, gain %u %%", name, settings::soundGainPct());
  // Первый отсчёт уходит в пустой буфер DMA: мотив звучит с этого момента.
  s_tuneStartMs = millis();
  s_tuneStarted = true;
  playNotes(kLadder, kLadderCount);
  i2sStop(kToneRate);
}

void playOne(const char *name) {
  if (!settings::soundGainPct()) return;
  char path[32];
  snprintf(path, sizeof(path), "/snd/%s.wav", name);
  File f = LittleFS.exists(path) ? LittleFS.open(path, "r") : File();
  if (f) {
    playFile(f, name);
    f.close();
  } else {
    playLadder(name);
  }
}

void soundTask(void *) {
  memLog("task");
  for (;;) {
    char name[sizeof(s_pending)];
    portENTER_CRITICAL(&s_lock);
    strlcpy(name, s_pending, sizeof(name));
    s_pending[0] = 0;
    if (!name[0]) s_busy = false;
    portEXIT_CRITICAL(&s_lock);
    if (!name[0]) break;
    playOne(name);
  }
#ifdef PIXEL_MEM_PROBE
  HAL_LOG_INFO("MEMP", "sound stack left=%u", (unsigned)uxTaskGetStackHighWaterMark(nullptr));
#endif
  vTaskDelete(nullptr);
}

} // namespace

void begin() { holdPinsLow(); }

bool tuneNote(uint32_t nowMs, uint8_t &degree, uint32_t &sinceMs, uint16_t &ms) {
  if (!s_tuneStarted) return false;
  uint32_t t = nowMs - s_tuneStartMs;
  for (size_t k = 0; k < kLadderCount; ++k) {
    if (t < kLadder[k].ms) {
      degree = kLadder[k].degree;
      sinceMs = t;
      ms = kLadder[k].ms;
      return true;
    }
    t -= kLadder[k].ms;
  }
  return false;
}

void play(const char *name) {
  if (!name || !*name) return;
  const uint32_t now = millis();
  portENTER_CRITICAL(&s_lock);
  if (!s_pending[0]) s_pendingMs = now;
  strlcpy(s_pending, name, sizeof(s_pending));
  portEXIT_CRITICAL(&s_lock);
  tick();
}

void holdWhile(bool (*busy)()) { s_hold = busy; }

void tick() {
  const bool hold = s_hold && s_hold();
  const uint32_t now = millis();
  portENTER_CRITICAL(&s_lock);
  const bool start = s_pending[0] && !s_busy && (!hold || (int32_t)(now - s_pendingMs) >= (int32_t)kMaxHoldMs);
  if (start) s_busy = true;
  portEXIT_CRITICAL(&s_lock);
  if (!start) return;
  // Ядро 0: отрисовка и основной цикл — на ядре 1.
  if (xTaskCreatePinnedToCore(soundTask, "sound", kStackBytes, nullptr, 2, nullptr, 0) != pdPASS) {
    HAL_LOG_WARN("SOUND", "no memory for sound task");
    portENTER_CRITICAL(&s_lock);
    s_busy = false;
    s_pending[0] = 0;
    portEXIT_CRITICAL(&s_lock);
  }
}

} // namespace sound
