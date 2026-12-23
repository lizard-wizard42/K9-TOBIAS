#pragma once
// Pure decisions for the legs board (no Arduino calls), so test/motion_net_test.cpp can check them on a computer.
#include <math.h>
#include <stdint.h>

// Moves four leg angles toward `target`, spending at most `budgetDeg` degrees summed over the legs. All legs keep the
// same proportion, so they arrive together. Returns true when every leg is there.
static inline bool k9SlewLegs(float deg[4], const float target[4], float budgetDeg) {
  float total = 0;
  for (int i = 0; i < 4; i++) total += fabsf(target[i] - deg[i]);
  if (total <= budgetDeg || total < 0.01f) {
    for (int i = 0; i < 4; i++) deg[i] = target[i];
    return true;
  }
  const float k = budgetDeg / total;
  for (int i = 0; i < 4; i++) deg[i] += (target[i] - deg[i]) * k;
  return false;
}

// Home Wi-Fi recovery WITHOUT restarting: a restart would snap the servos to centre from whatever pose is held.
//   network lost  -> reconnect every 30 s; after 3 min open the emergency access point
//   emergency AP opened by itself and unused for 2 min -> look for the home network for 20 s, then reopen the AP
// An AP the user asked for (fieldap), or one with somebody connected, is never closed.
enum K9NetAction { K9_NET_NONE, K9_NET_RECONNECT, K9_NET_OPEN_AP, K9_NET_TRY_HOME };
struct K9NetState {
  bool connected;    // station connected to the home network
  bool apMode;       // emergency access point is open
  bool apAutomatic;  // ... and it was opened by the board, not by the user
  bool busy;         // a phone is on the access point, or the robot is moving
};
struct K9NetSupervisor {
  uint32_t since = 0, lastTry = 0;
  enum { OK, DOWN, AP, PROBE } phase = OK;

  void go(uint32_t now, int next) { phase = (decltype(phase))next; since = lastTry = now; }
  K9NetAction step(uint32_t now, const K9NetState& s) {
    if (s.apMode) {
      if (phase != AP) go(now, AP);
      if (!s.apAutomatic || s.busy) { since = now; return K9_NET_NONE; }
      if (now - since < 120000UL) return K9_NET_NONE;
      go(now, PROBE);
      return K9_NET_TRY_HOME;
    }
    if (s.connected) { phase = OK; return K9_NET_NONE; }
    if (phase == PROBE) {
      if (now - since < 20000UL) return K9_NET_NONE;
      go(now, DOWN);
      return K9_NET_OPEN_AP;
    }
    if (phase != DOWN) { go(now, DOWN); return K9_NET_NONE; }
    if (now - since >= 180000UL) { go(now, DOWN); return K9_NET_OPEN_AP; }
    if (now - lastTry >= 30000UL) { lastTry = now; return K9_NET_RECONNECT; }
    return K9_NET_NONE;
  }
};

// Trial of a firmware that has just arrived over the air: 30 s in a row of working network confirm it; 3 min without that
// give it up. While the robot is moving the deadline waits, because giving up restarts the board.
enum K9TrialAction { K9_TRIAL_WAIT, K9_TRIAL_CONFIRM, K9_TRIAL_REVERT };
struct K9FirmwareTrial {
  uint32_t goodSince = 0;
  bool good = false;
  K9TrialAction step(uint32_t now, bool networkOk, bool moving) {
    if (!networkOk) good = false;
    else if (!good) { good = true; goodSince = now; }
    if (good && now - goodSince >= 30000UL) return K9_TRIAL_CONFIRM;
    if (now >= 180000UL && !good && !moving) return K9_TRIAL_REVERT;
    return K9_TRIAL_WAIT;
  }
};
