#include "sirair_ac.h"
#include "esphome/core/log.h"

// ---------------------------------------------------------------------------
// Sirair (Unity Intelligent) CHS-18IN/S IR protocol.
//
// Reverse engineered from raw Pronto captures. 38kHz carrier, 15-byte frame,
// bits sent LSB-first within each byte.
//
// Byte layout:
//   0     : constant 0x56
//   1     : temperature = target_temp(°C) + 92
//   2,3   : always 0x00 (unused / not yet observed)
//   4     : bits 4-6 = mode (1=Heat,2=Cool,3=Dry,4=Auto,5=Fan)
//           bits 0-1 = fan speed (0=Auto,1=High,2=Low,3=Medium)
//   5     : bit0 = H-swing, bit1 = V-swing, bits 6-7 = 11 for power OFF
//   6     : 0x40 when mode is Heat or Auto, else 0x00 (purpose unconfirmed)
//   7-13  : always 0x00 (unused / not yet observed)
//   14    : checksum = sum of the high+low nibbles of bytes 0-13
// ---------------------------------------------------------------------------

namespace esphome {
namespace sirair_ac {

static const char *const TAG = "sirair_ac.climate";

static const uint8_t PACKET_LEN = 15;
static const uint32_t SIRAIR_FREQUENCY = 38000;

static const uint16_t HEADER_MARK = 8500;
static const uint16_t HEADER_SPACE = 4200;
static const uint16_t BIT_MARK = 600;
static const uint16_t ONE_SPACE = 1600;
static const uint16_t ZERO_SPACE = 550;
static const uint16_t FOOTER_MARK = 600;
static const uint32_t FOOTER_SPACE = 10000;

void SirairAcClimate::transmit_state() {
  uint8_t data[PACKET_LEN] = {0};

  data[0] = 0x56;

  float temp = this->target_temperature;
  if (temp < SIRAIR_TEMP_MIN)
    temp = SIRAIR_TEMP_MIN;
  if (temp > SIRAIR_TEMP_MAX)
    temp = SIRAIR_TEMP_MAX;
  data[1] = static_cast<uint8_t>(temp + 92.0f);

  // Default to Cool if we land in a mode we don't have a code for (e.g. OFF),
  // so the "last known state" fields are still sane, matching what the real
  // remote does.
  uint8_t mode_val = 2;
  switch (this->mode) {
    case climate::CLIMATE_MODE_HEAT:
      mode_val = 1;
      break;
    case climate::CLIMATE_MODE_COOL:
      mode_val = 2;
      break;
    case climate::CLIMATE_MODE_DRY:
      mode_val = 3;
      break;
    case climate::CLIMATE_MODE_AUTO:
      mode_val = 4;
      break;
    case climate::CLIMATE_MODE_FAN_ONLY:
      mode_val = 5;
      break;
    default:
      break;
  }

  uint8_t fan_val = 0;  // Auto
  switch (this->fan_mode.value_or(climate::CLIMATE_FAN_AUTO)) {
    case climate::CLIMATE_FAN_HIGH:
      fan_val = 1;
      break;
    case climate::CLIMATE_FAN_LOW:
      fan_val = 2;
      break;
    case climate::CLIMATE_FAN_MEDIUM:
      fan_val = 3;
      break;
    default:
      fan_val = 0;
      break;
  }

  data[4] = static_cast<uint8_t>((mode_val << 4) | fan_val);

  uint8_t swing_val = 0x00;
  switch (this->swing_mode) {
    case climate::CLIMATE_SWING_VERTICAL:
      swing_val = 0x02;
      break;
    case climate::CLIMATE_SWING_HORIZONTAL:
      swing_val = 0x01;
      break;
    case climate::CLIMATE_SWING_BOTH:
      swing_val = 0x03;
      break;
    default:
      swing_val = 0x00;
      break;
  }

  if (this->mode == climate::CLIMATE_MODE_OFF) {
    swing_val |= 0xC0;  // power-off flag
  }
  data[5] = swing_val;

  // Observed set only alongside Heat/Auto modes. Purpose unconfirmed but
  // reproduced here since every capture in those modes had it set.
  data[6] = (mode_val == 1 || mode_val == 4) ? 0x40 : 0x00;

  uint8_t checksum = 0;
  for (uint8_t i = 0; i < PACKET_LEN - 1; i++) {
    checksum += (data[i] >> 4) + (data[i] & 0x0F);
  }
  data[PACKET_LEN - 1] = checksum;

  ESP_LOGD(TAG, "Sending: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X", data[0],
           data[1], data[2], data[3], data[4], data[5], data[6], data[7], data[8], data[9], data[10], data[11],
           data[12], data[13], data[14]);

  auto transmit = this->transmitter_->transmit();
  auto *tx = transmit.get_data();

  tx->set_carrier_frequency(SIRAIR_FREQUENCY);
  tx->mark(HEADER_MARK);
  tx->space(HEADER_SPACE);

  for (uint8_t i = 0; i < PACKET_LEN; i++) {
    for (uint8_t b = 0; b < 8; b++) {  // LSB first
      tx->mark(BIT_MARK);
      if (data[i] & (1 << b)) {
        tx->space(ONE_SPACE);
      } else {
        tx->space(ZERO_SPACE);
      }
    }
  }

  tx->mark(FOOTER_MARK);
  tx->space(FOOTER_SPACE);

  transmit.perform();
}

}  // namespace sirair_ac
}  // namespace esphome
