#include "wizmote.h"
#include "esphome/core/log.h"

namespace esphome {
namespace wizmote {

void WizMoteListener::handle_packet(const espnow::ESPNowRecvInfo &info, const uint8_t *data, size_t size) {
  if (size < 13 || size > 20) {
    return;
  }

  if (data[0] != 0x91 && data[0] != 0x81) {
    return;
  }

  WizMotePacket wizmote = WizMotePacket::build(info, data, size);

  ESP_LOGI("wizmote", "Legitimate Packet Intercepted -> Button: %u | Sequence: %" PRIu32, wizmote.button,
           wizmote.sequence);

  if (this->last_sequence_[wizmote.mac_address] == wizmote.sequence) {
    return;
  }
  this->last_sequence_[wizmote.mac_address] = wizmote.sequence;

  this->on_button_->trigger(wizmote);
}

}  // namespace wizmote
}  // namespace esphome
