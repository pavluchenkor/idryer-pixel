// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// PixelKit: анимация из GIF-файла в разделе LittleFS.
// Кадры GIF — это изменения поверх предыдущего кадра, поэтому картинка
// накапливается в собственном буфере и уже из него переносится на холст.

#include <AnimatedGIF.h>
#include <LittleFS.h>

#include "pixelkit.h"

namespace pk {

class GifPlayer {
public:
  // Открывает файл. Возвращает false, если файла нет или он не читается.
  bool open(const char *path) {
    close();
    gif_.begin(GIF_PALETTE_RGB565_LE);
    if (!gif_.open(path, openFile, closeFile, readFile, seekFile, drawLine)) return false;
    memset(frame_, 0, sizeof(frame_));
    width_ = gif_.getCanvasWidth();
    height_ = gif_.getCanvasHeight();
    opened_ = true;
    nextFrameMs_ = 0;
    return true;
  }

  void close() {
    if (opened_) gif_.close();
    opened_ = false;
  }

  bool isOpen() const { return opened_; }
  int width() const { return width_; }
  int height() const { return height_; }
  uint32_t framesDecoded() const { return framesDecoded_; }
  uint32_t maxDecodeUs() const { return maxDecodeUs_; }

  // Декодирует следующий кадр, когда подошло его время. Вызывать каждый кадр экрана.
  void update(uint32_t nowMs) {
    if (!opened_ || (int32_t)(nowMs - nextFrameMs_) < 0) return;
    int delayMs = 0;
    const uint32_t started = micros();
    const int more = gif_.playFrame(false, &delayMs, this);
    const uint32_t spent = micros() - started;
    if (spent > maxDecodeUs_) maxDecodeUs_ = spent;
    ++framesDecoded_;
    if (more <= 0) gif_.reset(); // конец файла — с начала
    nextFrameMs_ = nowMs + (delayMs > 0 ? delayMs : 100);
  }

  // Переносит текущий кадр на холст, по центру, с прозрачностью.
  void draw(Canvas &c, int opacity = 255) const {
    if (!opened_) return;
    const int left = (kWidth - width_) / 2;
    const int top = (kHeight - height_) / 2;
    for (int y = 0; y < height_ && y < kHeight; ++y)
      for (int x = 0; x < width_ && x < kWidth; ++x) {
        const uint8_t *p = &frame_[(y * kWidth + x) * 3];
        c.blend(left + x, top + y, {p[0], p[1], p[2]}, opacity);
      }
  }

private:
  static void *openFile(const char *name, int32_t *size) {
    static File file;
    file = LittleFS.open(name, "r");
    if (!file) return nullptr;
    *size = file.size();
    return &file;
  }
  static void closeFile(void *handle) {
    if (handle) static_cast<File *>(handle)->close();
  }
  static int32_t readFile(GIFFILE *gf, uint8_t *buf, int32_t len) {
    File *file = static_cast<File *>(gf->fHandle);
    if (gf->iSize - gf->iPos < len) len = gf->iSize - gf->iPos - 1;
    if (len <= 0) return 0;
    len = file->read(buf, len);
    gf->iPos = file->position();
    return len;
  }
  static int32_t seekFile(GIFFILE *gf, int32_t position) {
    File *file = static_cast<File *>(gf->fHandle);
    file->seek(position);
    gf->iPos = file->position();
    return gf->iPos;
  }

  // Одна строка кадра: индексы палитры → RGB888 в накопительный буфер.
  static void drawLine(GIFDRAW *d) {
    GifPlayer *self = static_cast<GifPlayer *>(d->pUser);
    const int y = d->iY + d->y;
    if (y < 0 || y >= kHeight) return;
    const uint16_t *palette = d->pPalette;
    for (int i = 0; i < d->iWidth; ++i) {
      const int x = d->iX + i;
      if (x < 0 || x >= kWidth) continue;
      const uint8_t index = d->pPixels[i];
      uint8_t *p = &self->frame_[(y * kWidth + x) * 3];
      if (d->ucHasTransparency && index == d->ucTransparent) {
        // Прозрачный пиксель: при «очистке фона» гасим, иначе оставляем прежний.
        if (d->ucDisposalMethod == 2) p[0] = p[1] = p[2] = 0;
        continue;
      }
      const uint16_t c565 = palette[index];
      p[0] = ((c565 >> 11) & 0x1F) * 255 / 31;
      p[1] = ((c565 >> 5) & 0x3F) * 255 / 63;
      p[2] = (c565 & 0x1F) * 255 / 31;
    }
  }

  AnimatedGIF gif_;
  uint8_t frame_[kWidth * kHeight * 3] = {};
  int width_ = 0, height_ = 0;
  bool opened_ = false;
  uint32_t nextFrameMs_ = 0;
  uint32_t framesDecoded_ = 0;
  uint32_t maxDecodeUs_ = 0;
};

} // namespace pk
