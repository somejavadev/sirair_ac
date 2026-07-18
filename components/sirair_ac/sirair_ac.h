#pragma once

#include "esphome/components/climate_ir/climate_ir.h"

namespace esphome {
namespace sirair_ac {

// Temperature range taken from the CHS-18IN/S nameplate / original remote.
static const float SIRAIR_TEMP_MIN = 16.0f;
static const float SIRAIR_TEMP_MAX = 31.0f;
static const float SIRAIR_TEMP_STEP = 1.0f;

class SirairAcClimate : public climate_ir::ClimateIR {
 public:
  SirairAcClimate()
      : climate_ir::ClimateIR(
            SIRAIR_TEMP_MIN, SIRAIR_TEMP_MAX, SIRAIR_TEMP_STEP,
            true,   // supports_dry
            true,   // supports_fan_only
            {climate::CLIMATE_FAN_AUTO, climate::CLIMATE_FAN_LOW, climate::CLIMATE_FAN_MEDIUM,
             climate::CLIMATE_FAN_HIGH},
            {climate::CLIMATE_SWING_OFF, climate::CLIMATE_SWING_VERTICAL,
             climate::CLIMATE_SWING_HORIZONTAL, climate::CLIMATE_SWING_BOTH}) {}

 protected:
  void transmit_state() override;
};

}  // namespace sirair_ac
}  // namespace esphome
