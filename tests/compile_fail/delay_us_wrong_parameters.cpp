// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file delay_us_wrong_parameters.cpp
 * @brief Must NOT compile: a `DelayUs` hook with the wrong parameters is a mistake, not "no hook"
 * (handbook KB-CPP20-007).
 *
 * EXPECT: `DelayUs` must be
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
  void DelayUs() noexcept {}
};

int main() {
  WrongHookPort port;
  sfm::SfmFlowMeter<WrongHookPort> meter(port);
  return static_cast<int>(meter.GetState());
}
