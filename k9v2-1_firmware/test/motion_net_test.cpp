// Host tests for src/motion_net_logic.h: smooth centring, Wi-Fi recovery and firmware trial decisions.
#include "../src/motion_net_logic.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); exit(1); } } while (0)

static void slew() {
  float d[4] = {60, -40, 20, 0}; const float zero[4] = {0, 0, 0, 0};
  int steps = 0; float prev[4];
  for (;; steps++) {
    CHECK(steps < 200);
    for (int i = 0; i < 4; i++) prev[i] = d[i];
    const bool done = k9SlewLegs(d, zero, 150 * 0.02f);
    float moved = 0;
    for (int i = 0; i < 4; i++) { moved += fabsf(d[i] - prev[i]); CHECK(fabsf(d[i]) <= fabsf(prev[i]) + 1e-4f); }
    CHECK(moved <= 3.001f);                                   // never faster than the power budget
    if (done) break;
    CHECK(fabsf(d[0] / d[1] + 1.5f) < 0.01f);                 // legs stay coordinated
  }
  CHECK(steps == 39 || steps == 40);                          // 120 deg at 150 deg/s = 0.8 s
  for (float v : d) CHECK(v == 0);
  CHECK(k9SlewLegs(d, zero, 3));                              // already there: stays still
  const float t[4] = {-6, -6, 0, 0};
  while (!k9SlewLegs(d, t, 3)) {}
  CHECK(d[0] == -6 && d[2] == 0);
}

static void network() {
  const K9NetState on{true, false, false, false}, off{false, false, false, false};
  const K9NetState ap{false, true, true, false}, apBusy{false, true, true, true}, apAsked{false, true, false, false};
  { K9NetSupervisor n; for (uint32_t t = 0; t < 600000; t += 100) CHECK(n.step(t, on) == K9_NET_NONE); }
  { K9NetSupervisor n; int tries = 0; uint32_t opened = 0;    // router off
    for (uint32_t t = 1000; !opened; t += 100) {
      CHECK(t < 400000);
      const K9NetAction a = n.step(t, off);
      if (a == K9_NET_RECONNECT) tries++; else if (a == K9_NET_OPEN_AP) opened = t; else CHECK(a == K9_NET_NONE);
    }
    CHECK(tries == 5 && opened == 181000);
    uint32_t t = opened + 100, probe = 0, back = 0;           // unused AP: looks for home, reopens when not found
    for (; !probe; t += 100) { CHECK(t < 600000); const K9NetAction a = n.step(t, ap); if (a == K9_NET_TRY_HOME) probe = t; else CHECK(a == K9_NET_NONE); }
    CHECK(probe - opened >= 120000 && probe - opened < 121000);
    for (; !back; t += 100) { CHECK(t < 700000); const K9NetAction a = n.step(t, off); if (a == K9_NET_OPEN_AP) back = t; else CHECK(a == K9_NET_NONE); }
    CHECK(back - probe == 20000);
    for (probe = 0; !probe; t += 100) { CHECK(t < 900000); if (n.step(t, ap) == K9_NET_TRY_HOME) probe = t; }
    CHECK(n.step(t, on) == K9_NET_NONE && n.phase == K9NetSupervisor::OK);   // router is back
    CHECK(n.step(t + 100, off) == K9_NET_NONE && n.phase == K9NetSupervisor::DOWN);
  }
  { K9NetSupervisor n;                                        // never closes an AP in use or asked for
    for (uint32_t t = 0; t < 900000; t += 100) CHECK(n.step(t, t < 450000 ? apBusy : apAsked) == K9_NET_NONE);
    CHECK(n.step(900000 + 119000, ap) == K9_NET_NONE);        // unused time counts from the last use
  }
  { K9NetSupervisor n; const uint32_t t0 = 0xFFFFFFFFu - 10000;   // millis() wraps after 49 days
    CHECK(n.step(t0, off) == K9_NET_NONE);
    CHECK(n.step(t0 + 29000, off) == K9_NET_NONE);
    CHECK(n.step(t0 + 30000, off) == K9_NET_RECONNECT);
  }
}

static void trial() {
  { K9FirmwareTrial f; uint32_t t = 7000;
    for (; t < 37000; t += 100) CHECK(f.step(t, true, false) == K9_TRIAL_WAIT);
    CHECK(f.step(t, true, false) == K9_TRIAL_CONFIRM); }
  { K9FirmwareTrial f;                                        // a drop restarts the 30 s
    f.step(0, true, false); f.step(20000, false, false); f.step(21000, true, false);
    CHECK(f.step(50000, true, false) == K9_TRIAL_WAIT);
    CHECK(f.step(51000, true, false) == K9_TRIAL_CONFIRM); }
  { K9FirmwareTrial f;                                        // never healthy: gives up, but not while moving
    CHECK(f.step(179000, false, false) == K9_TRIAL_WAIT);
    CHECK(f.step(181000, false, true) == K9_TRIAL_WAIT);
    CHECK(f.step(182000, false, false) == K9_TRIAL_REVERT); }
  { K9FirmwareTrial f;                                        // network arrived at the last moment: let it finish
    f.step(170000, true, false);
    CHECK(f.step(185000, true, false) == K9_TRIAL_WAIT);
    CHECK(f.step(200000, true, false) == K9_TRIAL_CONFIRM); }
}

int main() { slew(); network(); trial(); puts("motion_net: ok"); }
