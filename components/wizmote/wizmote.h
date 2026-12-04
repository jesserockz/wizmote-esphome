#pragma once

#include "esphome/components/espnow/espnow_component.h"
#include "esphome/core/automation.h"
#include "esphome/core/helpers.h"

#include <cinttypes>
#include <cstring>
#include <map>
#include <vector>

namespace esphome {
namespace wizmote {

typedef uint64_t MACAddress;

typedef struct __attribute__((__packed__)) WizMotePacket {
  union {
    uint8_t bssid[6];
    MACAddress mac_address;
  };

  union {
    uint8_t program;    // 0x91 for ON button, 0x81 for all others
    struct __attribute__((__packed__)) {
      unsigned :4;
      unsigned pairing:1;
      unsigned :3;
    };
  };
  uint32_t sequence;    // Incremental sequence number 32 bit unsigned integer LE
  uint8_t dType1 = 32;  // Data type: button (32)
  uint8_t button;       // Identifies which button is being pressed
  uint8_t dType2 = 1;   // Data type: batteryLevel (1)
  uint8_t batteryLevel; // WiZMote batteryLevel out of 100
  uint8_t mac[4];       // CCM MAC (Message Authentication Code)

  static inline WizMotePacket build(const espnow::ESPNowRecvInfo &info, const uint8_t *data, size_t size) {
    WizMotePacket packet{};
    memcpy(packet.bssid, info.src_addr, 6);
    size_t copy_len = size < (sizeof(WizMotePacket) - 6) ? size : (sizeof(WizMotePacket) - 6);
    memcpy(&packet.program, data, copy_len);
    return packet;
  }
} WizMotePacket;

class WizMoteListener {
 public:
  void handle_packet(const espnow::ESPNowRecvInfo &info, const uint8_t *data, size_t size);

  Trigger<WizMotePacket> *get_on_button_trigger() { return this->on_button_; }

 protected:
  std::map<MACAddress, uint32_t> last_sequence_;
  Trigger<WizMotePacket> *on_button_ = new Trigger<WizMotePacket>();
};

template<typename... Ts>
class WizMoteReceiveAction : public Action<const espnow::ESPNowRecvInfo &, const std::vector<uint8_t> &, Ts...> {
 public:
  explicit WizMoteReceiveAction(WizMoteListener *listener) : listener_(listener) {}

  void play(const espnow::ESPNowRecvInfo &info, const std::vector<uint8_t> &data, Ts... x) override {
    this->listener_->handle_packet(info, data.data(), data.size());
  }

 protected:
  WizMoteListener *listener_;
};

}  // namespace wizmote
}  // namespace esphome
