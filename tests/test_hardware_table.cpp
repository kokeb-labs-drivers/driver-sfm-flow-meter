// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_hardware_table.cpp
 * @brief The electrical and timing figures of every part against the tables of
 * docs/hardware.md (Variants and Timing), typed here from those tables.
 */
#include <array>
#include <cstdint>

#include "sfm_flow_meter.hpp"
#include "test_harness.hpp"

namespace {

using sfm::Variant;

struct Electrical {
  Variant variant;
  uint16_t mv_min;
  uint16_t mv_max;
  uint32_t clock_hz;
  int32_t span_min_mlpm;
  int32_t span_max_mlpm;
  std::array<uint32_t, 5> us; ///< Power-up, soft reset, first sample, warm-up, wake.
  uint32_t stop_us;           ///< 0 where the family has no stop time in the table.
};

// SF06 parts accept a command 0.5 ms after a stop; SFM3505 has no sleep; the
// SFM4200 has a /RES pulse instead of a soft reset.
constexpr std::array<uint32_t, 5> k4300 = {20'000, 20'000, 12'000, 30'000, 20'000};
constexpr std::array<uint32_t, 5> k3xxx = {2'000, 2'000, 12'000, 30'000, 16'000};
constexpr std::array<uint32_t, 5> k3304 = {2'000, 2'000, 4'000, 50'000, 2'000};
constexpr std::array<uint32_t, 5> k3505 = {2'000, 2'000, 4'000, 50'000, 0};
constexpr std::array<uint32_t, 5> k3000 = {100'000, 80'000, 30'000, 30'000, 0};
constexpr std::array<uint32_t, 5> k3x00 = {100'000, 80'000, 100'000, 100'000, 0};
constexpr std::array<uint32_t, 5> k4200 = {2'000, 0, 100'000, 100'000, 0};
constexpr std::array<uint32_t, 5> k4100 = {20'000, 20'000, 0, 500'000, 0};
constexpr std::array<uint32_t, 5> k6000 = {30'000, 30'000, 12'000, 1'000'000, 0};

constexpr uint32_t kFast = 1'000'000;

constexpr std::array<Electrical, 32> kParts = {{
    {Variant::SFM4300_20_B, 3000, 5500, kFast, 0, 20'000, k4300, 500},
    {Variant::SFM4300_20_O, 3000, 5500, kFast, 0, 20'000, k4300, 500},
    {Variant::SFM4300_20_P, 3000, 5500, kFast, 0, 20'000, k4300, 500},
    {Variant::SFM4300_50_B, 3000, 5500, kFast, 0, 50'000, k4300, 500},
    {Variant::SFM4300_50_O, 3000, 5500, kFast, 0, 50'000, k4300, 500},
    {Variant::SFM4300_50_P, 3000, 5500, kFast, 0, 50'000, k4300, 500},
    {Variant::SFM3003_300_CL, 2700, 5500, kFast, -30'000, 300'000, k3xxx, 500},
    {Variant::SFM3003_300_CE, 2700, 5500, kFast, -150'000, 300'000, k3xxx, 500},
    {Variant::SFM3003_300_CET, 2700, 5500, kFast, -150'000, 300'000, k3xxx, 500},
    {Variant::SFM3013_300_CL, 2700, 5500, kFast, -30'000, 300'000, k3xxx, 500},
    {Variant::SFM3013_300_CLM, 2700, 5500, kFast, -30'000, 300'000, k3xxx, 500},
    {Variant::SFM3019_200_CL, 2700, 5500, kFast, -10'000, 240'000, k3xxx, 500},
    {Variant::SFM3119_240_CL, 2700, 5500, kFast, -10'000, 240'000, k3xxx, 500},
    {Variant::SFM3304_250_D, 3150, 3450, kFast, -250'000, 250'000, k3304, 500},
    {Variant::SFM3505_300, 3200, 3400, kFast, -150'000, 300'000, k3505, 500},
    {Variant::SFM3505_300_X, 3200, 3400, kFast, -150'000, 300'000, k3505, 500},
    {Variant::SFM3000_200_C, 4750, 5250, 400'000, -200'000, 200'000, k3000, 0},
    {Variant::SFM3200, 4750, 5250, 400'000, -100'000, 250'000, k3x00, 0},
    {Variant::SFM3200_AW, 4750, 5250, 400'000, -100'000, 250'000, k3x00, 0},
    {Variant::SFM3300_D, 4750, 5250, 400'000, -250'000, 250'000, k3x00, 0},
    {Variant::SFM3300_AW, 4750, 5250, 400'000, -250'000, 250'000, k3x00, 0},
    {Variant::SFM3400_D, 4750, 5250, 400'000, -33'000, 33'000, k3x00, 0},
    {Variant::SFM3400_AW, 4750, 5250, 400'000, -33'000, 33'000, k3x00, 0},
    {Variant::SFM4200, 4750, 5250, 100'000, 0, 160'000, k4200, 0},
    {Variant::SFM4100_AIR, 3500, 9000, 120'000, 0, 20'000, k4100, 0},
    {Variant::SFM4100_O2, 3500, 9000, 120'000, 0, 20'000, k4100, 0},
    {Variant::SFM4100_CO2, 3500, 9000, 120'000, 0, 20'000, k4100, 0},
    {Variant::SFM4100_N2O, 3500, 9000, 120'000, 0, 20'000, k4100, 0},
    {Variant::SFM4100_AR, 3500, 9000, 120'000, 0, 20'000, k4100, 0},
    {Variant::SFM6000D_50, 22'800, 25'200, kFast, 0, 50'000, k6000, 1'000},
    {Variant::SFM6000D_20, 22'800, 25'200, kFast, 0, 20'000, k6000, 1'000},
    {Variant::SFM6000D_5, 22'800, 25'200, kFast, 0, 5'000, k6000, 1'000},
}};

} // namespace

TEST_CASE("every part's supply, clock, span and timing are those of the "
          "hardware page") {
  CHECK_EQ(sfm::parts::kTable.size(), kParts.size());
  for (const Electrical& want : kParts) {
    const sfm::PartInfo* row = nullptr;
    for (const sfm::PartInfo& part : sfm::parts::kTable) {
      row = (part.variant == want.variant) ? &part : row;
    }
    REQUIRE(row != nullptr);
    CHECK_EQ(row->supply_mv_min, want.mv_min);
    CHECK_EQ(row->supply_mv_max, want.mv_max);
    CHECK_EQ(row->max_clock_hz, want.clock_hz);
    CHECK_EQ(row->span_min_mlpm, want.span_min_mlpm);
    CHECK_EQ(row->span_max_mlpm, want.span_max_mlpm);
    CHECK_EQ(row->timing.power_up_us, want.us[0]);
    CHECK_EQ(row->timing.soft_reset_us, want.us[1]);
    CHECK_EQ(row->timing.first_sample_us, want.us[2]);
    CHECK_EQ(row->timing.warm_up_us, want.us[3]);
    CHECK_EQ(row->timing.wake_us, want.us[4]);
    CHECK_EQ(row->timing.stop_us, want.stop_us);
  }
}
