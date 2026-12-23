#pragma once
// Bounded socket send for the MJPEG stream and /capture (camera board).
// Kept free of Arduino types so test/stream_send_test.cpp can run it on a PC.
//
// Two limits instead of one short deadline: a frame survives a Wi-Fi hiccup (a lost TCP
// segment is only retransmitted after hundreds of ms), but a dead viewer is still dropped.
//   stallUs : longest time without the socket accepting a single byte
//   totalUs : longest time for the whole frame, even if bytes keep trickling
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/select.h>
#include <sys/socket.h>
#ifdef ESP_PLATFORM
#include "esp_timer.h"
#endif

enum SendResult { SEND_OK = 0, SEND_STALLED, SEND_TOO_SLOW, SEND_CLOSED, SEND_ABORTED };

static inline const char* sendResultName(int r) {
  static const char* const names[] = { "ok", "stalled", "too_slow", "closed", "aborted" };
  return r >= SEND_OK && r <= SEND_ABORTED ? names[r] : "none";
}

struct SendBudget {
  int64_t deadline;          // absolute limit for the whole frame
  int64_t stallUs;           // limit without progress
  int64_t lastProgress;
  const volatile bool* abort;  // e.g. an OTA update started
};

static inline SendBudget makeSendBudget(int64_t stallUs, int64_t totalUs, const volatile bool* abort = nullptr) {
  const int64_t now = esp_timer_get_time();
  return SendBudget{ now + totalUs, stallUs, now, abort };
}

// Do not use WiFiClient::write here: Arduino 2.x retries select() for up to a second per iteration.
static SendResult sendWithBudget(int fd, const void* bytes, size_t len, SendBudget& b) {
  const uint8_t* data = (const uint8_t*)bytes;
  while (len) {
    if (b.abort && *b.abort) return SEND_ABORTED;
    const int sent = (int)send(fd, data, len, MSG_DONTWAIT);
    const int64_t now = esp_timer_get_time();
    if (sent > 0) {
      data += sent; len -= (size_t)sent; b.lastProgress = now;
      if (len && now >= b.deadline) return SEND_TOO_SLOW;
      continue;
    }
    if (sent == 0) return SEND_CLOSED;
    if (errno == EINTR) continue;
    if (errno != EAGAIN && errno != EWOULDBLOCK) return SEND_CLOSED;
    if (now - b.lastProgress >= b.stallUs) return SEND_STALLED;
    if (now >= b.deadline) return SEND_TOO_SLOW;
    int64_t wait = b.lastProgress + b.stallUs - now;
    if (b.deadline - now < wait) wait = b.deadline - now;
    if (wait > 100000) wait = 100000;            // short slices, so an abort is noticed quickly
    fd_set writable; FD_ZERO(&writable); FD_SET(fd, &writable);
    timeval timeout = { (long)(wait / 1000000), (long)(wait % 1000000) };
    if (select(fd + 1, nullptr, &writable, nullptr, &timeout) < 0 && errno != EINTR) return SEND_CLOSED;
  }
  return SEND_OK;
}
