// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file power_cycle_wrong_parameters.cpp
 * @brief Must NOT compile: a `PowerCycle` hook with the wrong parameters is a mistake, not "no
 * hook" (handbook KB-CPP20-007).
 *
 * EXPECT: `PowerCycle` must be
 */
#include "sfm_flow_meter.hpp"

class WrongHookPort : public sfm::I2cInterface<WrongHookPort> {
public:
  bool EnsureInitialized() noexcept {
    return true;
  }
  bool Write(uint8_t, const uint8_t*, std::size_t) noexcept {
    return true;
  }
  bool Read(uint8_t, uint8_t*, std::size_t) noexcept {
    return true;
  }
  void DelayUs(uint32_t us) noexcept {
    static_cast<void>(us);
  }
  bool PowerCycle(int channel) noexcept {
    return channel == 0;
  }
};

int main() {
  WrongHookPort port;
  sfm::SfmFlowMeter<WrongHookPort> meter(port);
  return static_cast<int>(meter.GetState());
}
