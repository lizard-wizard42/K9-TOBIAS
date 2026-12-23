// Host test for src/cam_stable/stream_send.h: which network conditions keep the video and which drop it.
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <fcntl.h>
#include <thread>
#include <unistd.h>
#include <vector>
static int64_t esp_timer_get_time() {
  using namespace std::chrono;
  return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
}
#include "../src/cam_stable/stream_send.h"

static int failures = 0;
static void check(bool ok, const char* what) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) failures++; }
static void ms(int n) { std::this_thread::sleep_for(std::chrono::milliseconds(n)); }

struct Pair {
  int fd[2];
  Pair() {
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fd)) { perror("socketpair"); _exit(2); }
    int size = 4096; setsockopt(fd[0], SOL_SOCKET, SO_SNDBUF, &size, sizeof size);
  }
  ~Pair() { close(fd[0]); if (fd[1] >= 0) close(fd[1]); }
};
static std::vector<uint8_t> frame() {
  std::vector<uint8_t> v(200000);
  for (size_t i = 0; i < v.size(); i++) v[i] = (uint8_t)(i * 31 + i / 251);
  return v;
}

int main() {
  signal(SIGPIPE, SIG_IGN);
  const auto data = frame();
  {
    Pair p; std::vector<uint8_t> got;
    std::thread reader([&] {
      ms(400);                                    // the old 150 ms limit dropped the video here
      uint8_t buf[4096]; ssize_t n;
      while (got.size() < data.size() && (n = read(p.fd[1], buf, sizeof buf)) > 0) got.insert(got.end(), buf, buf + n);
    });
    SendBudget b = makeSendBudget(1000000, 3000000);
    int r = sendWithBudget(p.fd[0], data.data(), data.size(), b);
    shutdown(p.fd[0], SHUT_WR); reader.join();
    check(r == SEND_OK, "a 400 ms hiccup does not drop the viewer");
    check(got == data, "the frame arrives complete and in order");
  }
  {
    Pair p; SendBudget b = makeSendBudget(300000, 3000000);
    int64_t t = esp_timer_get_time();
    int r = sendWithBudget(p.fd[0], data.data(), data.size(), b);
    t = esp_timer_get_time() - t;
    check(r == SEND_STALLED && t >= 290000 && t < 900000, "a dead viewer is dropped at the stall limit");
  }
  {
    Pair p; volatile bool stop = false;
    std::thread reader([&] { uint8_t buf[2048]; while (!stop) { if (read(p.fd[1], buf, sizeof buf) <= 0) break; ms(50); } });
    SendBudget b = makeSendBudget(400000, 700000);
    int r = sendWithBudget(p.fd[0], data.data(), data.size(), b);
    stop = true; shutdown(p.fd[0], SHUT_RDWR); reader.join();
    check(r == SEND_TOO_SLOW, "a trickling viewer is dropped at the total limit");
  }
  {
    Pair p; close(p.fd[1]); p.fd[1] = -1; SendBudget b = makeSendBudget(1000000, 3000000);
    check(sendWithBudget(p.fd[0], data.data(), data.size(), b) == SEND_CLOSED, "a closed viewer is detected at once");
  }
  {
    Pair p; volatile bool abort = false; std::thread t([&] { ms(150); abort = true; });
    SendBudget b = makeSendBudget(3000000, 5000000, &abort);
    int64_t t0 = esp_timer_get_time(); int r = sendWithBudget(p.fd[0], data.data(), data.size(), b);
    t0 = esp_timer_get_time() - t0; t.join();
    check(r == SEND_ABORTED && t0 < 1000000, "an OTA update interrupts a blocked send");
  }
  return failures ? 1 : 0;
}
