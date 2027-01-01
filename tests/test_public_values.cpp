// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_public_values.cpp
 * @brief What an application sees without a sensor: the numbers of the public enumerations and
 * masks, the empty state of every result, the defaults of `Config`, and the waits derived from the
 * timing table.
 */
#include <cstdint>

#include "sfm_flow_meter.hpp"
#include "test_harness.hpp"

TEST_CASE("public: error numbers and family bits are stable") {
  CHECK_EQ(static_cast<int>(sfm::Error::Unsupported), 9);
  CHECK_EQ(static_cast<int>(sfm::Error::InvalidReply), 23);
  CHECK_EQ(static_cast<int>(sfm::Gas::Air), 0);
  CHECK_EQ(static_cast<int>(sfm::ScalingCheck::Strict), 0);
  CHECK_EQ(static_cast<int>(sfm::RangePolicy::Reject), 0);
  CHECK_EQ(static_cast<int>(sfm::TimingPolicy::Conservative), 0);
  CHECK_EQ(static_cast<int>(sfm::State::Uninitialized), 0);
  CHECK_EQ(sfm::kFamilySf06, 0x01U);
  CHECK_EQ(sfm::kFamilySf06Gen2, 0x02U);
  CHECK_EQ(sfm::kFamilySf06Dual, 0x04U);
  CHECK_EQ(sfm::kFamilySf05, 0x08U);
  CHECK_EQ(sfm::kFamilySf04, 0x10U);
  CHECK_EQ(sfm::kFamilySfx6000, 0x20U);
}

TEST_CASE("public: a result that was never filled says nothing") {
  const sfm::Sample s{};
  CHECK_EQ(s.flow_raw, 0);
  CHECK_EQ(s.flow_ml_per_min, 0);
  CHECK_EQ(s.flow2_ml_per_min, 0);
  CHECK_EQ(s.temperature_mdegc, 0);
  CHECK_EQ(s.timestamp_us, 0U);
  CHECK_EQ(s.status, 0U);
  CHECK_EQ(s.o2_permille, 0U);
  CHECK(s.gas == sfm::Gas::Air);
  CHECK(s.pure_gas);
  CHECK(!s.settled && !s.smoothed && !s.has_temperature && !s.has_flow2 && !s.has_status &&
        !s.out_of_range);
  const sfm::ProductInfo p{};
  CHECK_EQ(p.product_id, 0U);
  CHECK_EQ(p.serial, 0U);
  CHECK_EQ(p.revision, 0U);
  CHECK(p.variant == sfm::Variant::Auto);
  CHECK(!p.prototype && !p.preliminary);
  const sfm::ScalingInfo c{};
  CHECK_EQ(c.scale, 0);
  CHECK_EQ(c.offset, 0);
  CHECK_EQ(c.unit, 0U);
  CHECK(!c.matches_table);
  const sfm::Capabilities caps{};
  CHECK(!caps.scale_read && !caps.averaging && !caps.concentration && !caps.sleep);
  CHECK(!caps.temperature_in_frame && !caps.temperature_read && !caps.status_word);
  CHECK(!caps.general_call_reset && !caps.soft_reset_command && !caps.hard_reset);
  CHECK(!caps.filter && !caps.two_flows && !caps.clock_stretch && !caps.preliminary);
  const sfm::Stats stats{};
  CHECK_EQ(stats.crc_errors + stats.no_data + stats.bus_errors + stats.device_resets +
               stats.consecutive_errors + stats.power_cycles,
           0U);
  const sfm::Wait wait{};
  CHECK_EQ(wait.us, 0U);
  const sfm::RawReply raw{};
  CHECK_EQ(raw.count, 0U);
}

TEST_CASE("public: the default configuration is the documented one") {
  const sfm::Config c{};
  CHECK(c.variant == sfm::Variant::Auto);
  CHECK(c.family == sfm::Family::Sf06);
  CHECK_EQ(c.address, 0U);
  CHECK_EQ(c.averaging, sfm::kAveragingDefault);
  CHECK(!c.filter_enabled);
  CHECK_EQ(c.filter, 50961U);
  CHECK(c.scaling_check == sfm::ScalingCheck::Strict);
  CHECK(c.range_policy == sfm::RangePolicy::Reject);
  CHECK_EQ(c.range_margin_permille, 20U);
  CHECK(!c.require_settled && !c.reject_smoothed && !c.accept_prototype);
  CHECK_EQ(c.max_age_us, 0U);
  CHECK(!c.allow_general_call_reset);
  CHECK(c.timing == sfm::TimingPolicy::Conservative);
  CHECK_EQ(c.consecutive_error_limit, 5U);
  CHECK(c.restart_before_read);
  CHECK(!c.poll_with_identifier);
  CHECK(c.sf05_serial_low_word);
}

namespace {

const sfm::PartInfo& Part(sfm::Variant variant) {
  const sfm::PartInfo* found = sfm::parts::kTable.data();
  for (const sfm::PartInfo& part : sfm::parts::kTable) {
    found = (part.variant == variant) ? &part : found;
  }
  return *found;
}

} // namespace

TEST_CASE("public: a reset wait is the longest documented figure and a quarter") {
  using sfm::Variant;
  using sfm::detail::ResetBoundUs;
  CHECK_EQ(ResetBoundUs(Part(Variant::SFM4300_20_B), false), 25'000U);
  CHECK_EQ(ResetBoundUs(Part(Variant::SFM3003_300_CL), false), 20'000U);
  CHECK_EQ(ResetBoundUs(Part(Variant::SFM3003_300_CL), true), 25'000U);
  CHECK_EQ(ResetBoundUs(Part(Variant::SFM3304_250_D), false), 2'500U);
  CHECK_EQ(ResetBoundUs(Part(Variant::SFM3304_250_D), true), 25'000U);
  CHECK_EQ(ResetBoundUs(Part(Variant::SFM3505_300), true), 2'500U);
  CHECK_EQ(ResetBoundUs(Part(Variant::SFM3000_200_C), true), 125'000U);
}

TEST_CASE("public: the conservative soft reset stretches the SF06 parts only") {
  using sfm::Variant;
  using sfm::detail::SoftResetUs;
  CHECK_EQ(SoftResetUs(Part(Variant::SFM3003_300_CL), false), 2'000U);
  CHECK_EQ(SoftResetUs(Part(Variant::SFM3003_300_CL), true), 20'000U);
  CHECK_EQ(SoftResetUs(Part(Variant::SFM3304_250_D), true), 2'000U);
  CHECK_EQ(SoftResetUs(Part(Variant::SFM3000_200_C), true), 80'000U);
}

TEST_CASE("public: a sensor is silent only after one averaged period and its margin") {
  using sfm::Variant;
  using sfm::detail::SilenceBoundUs;
  CHECK_EQ(SilenceBoundUs(Part(Variant::SFM4300_20_B), 0U), 13'550U);
  CHECK_EQ(SilenceBoundUs(Part(Variant::SFM4300_20_B), 1U), 13'550U);
  CHECK_EQ(SilenceBoundUs(Part(Variant::SFM4300_20_B), 2U), 14'100U);
  CHECK_EQ(SilenceBoundUs(Part(Variant::SFM4300_20_B), 8U), 17'400U);
  CHECK_EQ(SilenceBoundUs(Part(Variant::SFM3200), 8U), 101'550U);
}

TEST_CASE("public: the word is two's complement except on SF05 and the two-flow parts") {
  for (const sfm::PartInfo& part : sfm::parts::kTable) {
    const bool dual = part.family == sfm::Family::Sf06Dual;
    CHECK_EQ(part.raw_signed, !dual && (part.family != sfm::Family::Sf05));
    CHECK_EQ(part.raw_bits, dual ? 24U : 16U);
  }
}

TEST_CASE("public: every feature has a bit of its own, in the order of the header") {
  namespace f = sfm::feature;
  const uint32_t bits[] = {f::kAveraging,       f::kAveragingZero,    f::kConcentration,
                           f::kSleep,           f::kStatusWord,       f::kTemperatureFrame,
                           f::kTemperatureRead, f::kGeneralCallReset, f::kSoftResetCommand,
                           f::kResetPin,        f::kClockStretch,     f::kFilterArg,
                           f::kFirstByteAck,    f::kTwoFlows,         f::kRestartBeforeRead,
                           f::kPowerCycle,      f::kWakeByte,         f::kIrqPin};
  uint32_t seen = 0U;
  for (const uint32_t bit : bits) {
    CHECK(bit != 0U);
    CHECK_EQ(bit & (bit - 1U), 0U);
    CHECK_EQ(seen & bit, 0U);
    seen |= bit;
  }
  CHECK_EQ(f::kAveragingZero, 0x4U);
  CHECK_EQ(f::kTwoFlows, 0x4000U);
  CHECK_EQ(f::kRestartBeforeRead, 0x8000U);
  CHECK_EQ(f::kWakeByte, 0x20000U);
  CHECK_EQ(f::kIrqPin, 0x40000U);
}

TEST_CASE("public: an empty part row, plan and decoder state describe nothing") {
  const sfm::Scaling scaling{};
  CHECK_EQ(scaling.num, 1U);
  CHECK_EQ(scaling.den, 1U);
  CHECK_EQ(scaling.offset, 0);
  CHECK_EQ(scaling.unit, 0U);
  const sfm::PartInfo part{};
  CHECK(part.variant == sfm::Variant::Auto);
  CHECK_EQ(part.id_value + part.id_mask + part.features + part.max_clock_hz, 0U);
  CHECK_EQ(part.supply_mv_min + part.supply_mv_max + part.connector, 0);
  CHECK_EQ(part.span_min_mlpm, 0);
  CHECK_EQ(part.span_max_mlpm, 0);
  CHECK_EQ(part.crc_init, 0xFFU);
  CHECK_EQ(part.raw_bits, 16U);
  CHECK(part.raw_signed);
  CHECK_EQ(part.addresses.count, 0U);
  CHECK_EQ(part.gases.count, 0U);
  CHECK_EQ(part.temperature.scale, 0);
  CHECK_EQ(part.temperature.offset, 0);
  const sfm::Timing t{};
  CHECK_EQ(t.power_up_us + t.soft_reset_us + t.first_sample_us + t.warm_up_us, 0U);
  CHECK_EQ(t.stop_us + t.wake_us + t.id_read_us + t.hard_reset_us, 0U);
  const sfm::GasRow row{};
  CHECK(row.gas == sfm::Gas::Air);
  CHECK_EQ(row.code, 0U);
  CHECK_EQ(row.status_index, 0U);
  CHECK(!row.takes_argument);
  const sfm::detail::Step step{};
  CHECK_EQ(step.len + step.retries, 0);
  CHECK_EQ(step.us, 0U);
  const sfm::detail::Request request{};
  CHECK(request.op == sfm::detail::Op::None);
  CHECK(static_cast<int>(request.op) == 0);
  CHECK(request.gas == nullptr);
  CHECK_EQ(request.value + request.filter + request.eeprom_base, 0);
  CHECK(!request.filter_on && !request.restart && !request.poll_id);
  CHECK(request.conservative && request.serial_low);
  const sfm::detail::Words words{};
  CHECK_EQ(words.n, 0U);
  const sfm::detail::Frame frame{};
  CHECK_EQ(frame.flow, 0);
  CHECK_EQ(frame.flow2, 0);
  CHECK_EQ(frame.temperature, 0);
  CHECK_EQ(frame.status, 0U);
  const sfm::detail::StatusContext context{};
  CHECK_EQ(context.gas_index + context.permille + context.averages, 0);
  CHECK(!context.mixture && !context.filter_given);
  const sfm::detail::IdentityQuery query{};
  CHECK(query.expected == nullptr);
  CHECK_EQ(query.address, 0U);
  CHECK(!query.accept_prototype);
}
