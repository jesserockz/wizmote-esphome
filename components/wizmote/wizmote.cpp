#include "wizmote.h"
#include "esphome/core/log.h"

namespace esphome {
namespace wizmote {

bool WizMoteListener::on_packet(const espnow::ESPNowRecvInfo &info, const uint8_t *data, uint8_t size) {
  if (size < 13 || size > 20) {
    return false;
  }

  if (data[0] != 0x91 && data[0] != 0x81) {
    return false;
  }

  WizMotePacket wizmote = WizMotePacket::build(info, data, size);

  ESP_LOGI("wizmote", "Legitimate Packet Intercepted -> Button: %d | Sequence: %d", wizmote.button, wizmote.sequence);

  if (this->last_sequence_[wizmote.mac_address] == wizmote.sequence) {
    return true;
  }
  this->last_sequence_[wizmote.mac_address] = wizmote.sequence;

  this->on_button_->trigger(wizmote);
  return true;
}

}  // namespace wizmote
}  // namespace esphome
