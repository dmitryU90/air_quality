#pragma once
#include <stdint.h>

struct Button {
  bool pressed = false, candidate = false;
  uint64_t changedAt = 0;

  constexpr bool update(bool down, uint64_t now) {
    if (candidate != down) {
      candidate = down;
      changedAt = now;
    }
    if (pressed == candidate || now - changedAt < 30) return false;
    pressed = candidate;
    return true;
  }
};
