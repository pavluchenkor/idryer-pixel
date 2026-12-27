// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// PixelKit: анимация из файла .pxa в разделе LittleFS. Формат — pipe_announce
// в mqtt_contract.yaml: палитра, затем кадры командами «пропуск / точки /
// заливка» поверх предыдущего кадра. Распаковщика со словарём нет: в памяти
// кадр значений (индексы — до 4 КБ, без палитры — до 8 КБ), палитра и буфер чтения.

#include <LittleFS.h>

#include "pixelkit.h"

namespace pk {

class AnimPlayer {
public:
  // Кадр с палитрой: столько выделяет reserve().
  static constexpr size_t kPaletteFrameBytes = (size_t)kWidth * kHeight;

  // Выделить буфер кадра заранее, один раз. Дальше анимации с палитрой не
  // просят память; кадру без палитры (вдвое больше) — отдельный буфер до close().
  bool reserve() {
    if (!base_) base_ = static_cast<uint8_t *>(malloc(kPaletteFrameBytes));
    return base_ != nullptr;
  }

  // Открывает файл. Возвращает false, если файла нет или он не в формате .pxa.
  bool open(const char *path) {
    close();
    file_ = LittleFS.open(path, "r");
    if (!file_) return false;
    uint8_t h[16];
    if (file_.read(h, sizeof(h)) != sizeof(h) || memcmp(h, "PXA1", 4) != 0) return fail();
    width_ = h[4] | h[5] << 8;
    height_ = h[6] | h[7] << 8;
    frames_ = h[8] | h[9] << 8;
    palette_ = (h[10] & 1) != 0;
    const int palSize = h[12] | h[13] << 8;
    if (width_ < 1 || width_ > kWidth || height_ < 1 || height_ > kHeight || frames_ < 1) return fail();
    if (palette_ && (palSize < 1 || palSize > 256)) return fail();
    if (palette_ && file_.read(reinterpret_cast<uint8_t *>(pal_), palSize * 2) != (size_t)palSize * 2) return fail();
    bufBytes_ = (size_t)width_ * height_ * (palette_ ? 1 : 2);
    if (base_ && bufBytes_ <= kPaletteFrameBytes) buf_ = base_;
    else buf_ = own_ = static_cast<uint8_t *>(malloc(bufBytes_));
    if (!buf_) return fail();
    firstFrame_ = file_.position();
    rewind();
    opened_ = true;
    nextFrameMs_ = 0;
    return true;
  }

  void close() {
    if (file_) file_.close();
    free(own_);
    own_ = buf_ = nullptr;
    opened_ = false;
  }

  ~AnimPlayer() {
    close();
    free(base_);
  }

  bool isOpen() const { return opened_; }
  int width() const { return width_; }
  int height() const { return height_; }

  // Следующий кадр, когда подошло его время. Вызывать каждый кадр экрана.
  void update(uint32_t nowMs) {
    if (!opened_ || (int32_t)(nowMs - nextFrameMs_) < 0) return;
    if (frame_ >= frames_) rewind();
    const int delayMs = readFrame();
    if (delayMs < 0) {
      rewind(); // испорченный кадр — с начала
      nextFrameMs_ = nowMs + 100;
      return;
    }
    ++frame_;
    nextFrameMs_ = nowMs + (delayMs > 0 ? delayMs : 100);
  }

  // Переносит текущий кадр на холст левым верхним углом в (left, top).
  void drawAt(Canvas &c, int left, int top, int opacity = 255) const {
    if (!opened_) return;
    for (int y = 0; y < height_; ++y)
      for (int x = 0; x < width_; ++x) {
        const int i = y * width_ + x;
        const uint16_t p = palette_ ? pal_[buf_[i]] : (uint16_t)(buf_[i * 2] | buf_[i * 2 + 1] << 8);
        const Rgb color{(uint8_t)(((p >> 11) & 0x1F) * 255 / 31), (uint8_t)(((p >> 5) & 0x3F) * 255 / 63),
                        (uint8_t)((p & 0x1F) * 255 / 31)};
        c.blend(left + x, top + y, color, opacity);
      }
  }

private:
  bool fail() {
    close();
    return false;
  }

  // Буфер — значение 0, чтение — с первого кадра.
  void rewind() {
    memset(buf_, 0, bufBytes_);
    file_.seek(firstFrame_);
    fill_ = pos_ = 0;
    frame_ = 0;
  }

  int nextByte() {
    if (pos_ >= fill_) {
      const int n = file_.read(rb_, sizeof(rb_));
      if (n <= 0) return -1;
      fill_ = n;
      pos_ = 0;
    }
    return rb_[pos_++];
  }

  // Команды одного кадра поверх буфера. Возвращает задержку кадра, мс, или -1.
  int readFrame() {
    uint8_t h[6];
    for (int i = 0; i < 6; ++i) {
      const int b = nextByte();
      if (b < 0) return -1;
      h[i] = b;
    }
    const int delay = h[0] | h[1] << 8;
    uint32_t left = h[2] | h[3] << 8 | (uint32_t)h[4] << 16 | (uint32_t)h[5] << 24;
    const uint32_t total = (uint32_t)width_ * height_;
    uint32_t cursor = 0;
    auto take = [&]() -> int {
      if (!left) return -1;
      --left;
      return nextByte();
    };
    auto value = [&]() -> int {
      const int lo = take();
      if (lo < 0 || palette_) return lo;
      const int hi = take();
      return hi < 0 ? -1 : (lo | hi << 8);
    };
    auto put = [&](uint32_t i, int v) {
      if (palette_) buf_[i] = (uint8_t)v;
      else {
        buf_[i * 2] = (uint8_t)v;
        buf_[i * 2 + 1] = (uint8_t)(v >> 8);
      }
    };
    while (left) {
      const int b = take();
      if (b < 0) return -1;
      const int type = b >> 6, n = b & 63;
      uint32_t run = n + 1;
      if (n == 62) {
        const int e = take();
        if (e < 0) return -1;
        run = e + 63;
      } else if (n == 63) {
        const int lo = take(), hi = take();
        if (lo < 0 || hi < 0) return -1;
        run = lo | hi << 8;
      }
      if (cursor + run > total) return -1;
      if (type == 0) {
        cursor += run;
      } else if (type == 2) {
        const int v = value();
        if (v < 0) return -1;
        for (uint32_t i = 0; i < run; ++i) put(cursor++, v);
      } else if (type == 1) {
        for (uint32_t i = 0; i < run; ++i) {
          const int v = value();
          if (v < 0) return -1;
          put(cursor++, v);
        }
      } else {
        return -1;
      }
    }
    return delay;
  }

  File file_;
  uint16_t pal_[256] = {};
  uint8_t *base_ = nullptr; // от reserve(), живёт всё время
  uint8_t *own_ = nullptr;  // только для открытого файла
  uint8_t *buf_ = nullptr;  // рабочий: base_ или own_
  size_t bufBytes_ = 0;
  uint8_t rb_[128];
  int fill_ = 0, pos_ = 0;
  uint32_t firstFrame_ = 0;
  int width_ = 0, height_ = 0, frames_ = 0, frame_ = 0;
  bool palette_ = false;
  bool opened_ = false;
  uint32_t nextFrameMs_ = 0;
};

} // namespace pk
