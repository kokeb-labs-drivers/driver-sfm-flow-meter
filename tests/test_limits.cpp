// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_limits.cpp
 * @brief The supply, clock and timing figures of docs/hardware.md, and the last argument and flow
 * the driver accepts.
 */
#include <array>
#include <cstdint>

#include "rig.hpp"

namespace {

/// One row of the hardware page's timing table ("These are the datasheet maxima"), in microseconds.
struct Times {
  uint32_t power_up;
  uint32_t soft_reset;
  uint32_t first_sample;
  uint32_t warm_up;
  uint32_t wake;
};

struct Electrical {
  uint16_t supply_min_mv;
  uint16_t supply_max_mv;
  uint32_t max_clock_hz;
};

void Expect(sfm::Variant v, const Times& t, const Electrical& e) {
  const sfm::PartInfo* row = sfm::FindPart(v);
  REQUIRE(row != nullptr);
  CHECK_EQ(row->timing.power_up_us, t.power_up);
  CHECK_EQ(row->timing.soft_reset_us, t.soft_reset);
  CHECK_EQ(row->timing.first_sample_us, t.first_sample);
  CHECK_EQ(row->timing.warm_up_us, t.warm_up);
  CHECK_EQ(row->timing.wake_us, t.wake);
  CHECK_EQ(row->supply_mv_min, e.supply_min_mv);
  CHECK_EQ(row->supply_mv_max, e.supply_max_mv);
  CHECK_EQ(row->max_clock_hz, e.max_clock_hz);
}

} // namespace

TEST_CASE("limits: supply, clock and timings equal the hardware page's tables") {
  using V = sfm::Variant;
  constexpr Times k4300{20000, 20000, 12000, 30000, 20000};
  constexpr Times k3xxx{2000, 2000, 12000, 30000, 16000};
  constexpr Times k3304{2000, 2000, 4000, 50000, 2000};
  constexpr Times k3505{2000, 2000, 4000, 50000, 0}; // no sleep
  constexpr Times k3000{100000, 80000, 30000, 30000, 0};
  constexpr Times k3x00{100000, 80000, 100000, 100000, 0};
  constexpr Times k4200{2000, 0, 100000, 100000, 0};
  constexpr Times k4100{20000, 20000, 0, 500000, 0};
  constexpr Times k6000{30000, 30000, 12000, 1000000, 0};
  constexpr Electrical kSupply4300{3000, 5500, 1000000};
  constexpr Electrical kSupply3xxx{2700, 5500, 1000000};
  constexpr Electrical kSupply05{4750, 5250, 400000};
  for (const V v : {V::SFM4300_20_B, V::SFM4300_20_O, V::SFM4300_20_P, V::SFM4300_50_B,
                    V::SFM4300_50_O, V::SFM4300_50_P}) {
    Expect(v, k4300, kSupply4300);
  }
  for (const V v : {V::SFM3003_300_CL, V::SFM3003_300_CE, V::SFM3003_300_CET, V::SFM3013_300_CL,
                    V::SFM3013_300_CLM, V::SFM3019_200_CL, V::SFM3119_240_CL}) {
    Expect(v, k3xxx, kSupply3xxx);
  }
  Expect(V::SFM3304_250_D, k3304, {3150, 3450, 1000000});
  Expect(V::SFM3505_300, k3505, {3200, 3400, 1000000});
  Expect(V::SFM3505_300_X, k3505, {3200, 3400, 1000000});
  Expect(V::SFM3000_200_C, k3000, kSupply05);
  for (const V v :
       {V::SFM3200, V::SFM3200_AW, V::SFM3300_D, V::SFM3300_AW, V::SFM3400_D, V::SFM3400_AW}) {
    Expect(v, k3x00, kSupply05);
  }
  Expect(V::SFM4200, k4200, {4750, 5250, 100000});
  for (const V v : {V::SFM4100_AIR, V::SFM4100_O2, V::SFM4100_CO2, V::SFM4100_N2O, V::SFM4100_AR}) {
    Expect(v, k4100, {3500, 9000, 120000});
  }
  for (const V v : {V::SFM6000D_50, V::SFM6000D_20, V::SFM6000D_5}) {
    Expect(v, k6000, {22800, 25200, 1000000});
  }
}

TEST_CASE("limits: an oxygen fraction is at most 1000 per mille") {
  rig::Rig<> r(sfm::Variant::SFM4300_20_B);
  REQUIRE(r.Init());
  const auto n = r.chip.logged;
  CHECK_EQ(r.meter.StartMeasurement(sfm::Gas::AirO2, 1001).error, sfm::Error::InvalidArgument);
  CHECK_EQ(r.chip.logged, n);
  REQUIRE(r.Start(sfm::Gas::AirO2, 1000));
  CHECK_EQ(r.meter.UpdateConcentration(1001).error, sfm::Error::InvalidArgument);
  CHECK(r.Finish(r.meter.UpdateConcentration(1000)));
}

TEST_CASE("limits: a flow on the edge of the span plus margin is in range") {
  // 0 to 20 slm, 50 per mille of margin: -1000 to 21000 ml/min.
  const sfm::Config base = sfm::PresetFor(sfm::Variant::SFM4300_20_B);
  sfm::Config c = base;
  c.range_margin_permille = 50;
  rig::Rig<> r(*expect::Find(sfm::Variant::SFM4300_20_B), c);
  REQUIRE(r.Init());
  REQUIRE(r.Start(sfm::Gas::Air));
  for (const int32_t inside : {-1000, 21000}) {
    r.chip.flow_ml = inside;
    const auto s = r.meter.ReadSample();
    CHECK_EQ(s.error, sfm::Error::Ok);
    CHECK_EQ(s.value.flow_ml_per_min, inside);
    CHECK(!s.value.out_of_range);
  }
  for (const int32_t outside : {-1001, 21001}) {
    r.chip.flow_ml = outside;
    CHECK_EQ(r.meter.ReadSample().error, sfm::Error::OutOfRange);
  }
}
