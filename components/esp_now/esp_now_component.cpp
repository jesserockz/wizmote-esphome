#include "esp_now_component.h"

#if defined(USE_ESP32)
#include <esp_now.h>
#elif defined(USE_ESP8266)
#include <ESP8266WiFi.h>
#include <espnow.h>
#endif

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "esphome/core/version.h"

namespace esphome {
namespace esp_now {

static const char *const TAG = "esp_now";

ESPNowComponent::ESPNowComponent() { global_esp_now = this; }

void ESPNowComponent::setup() {
  ESP_LOGCONFIG(TAG, "Setting up ESP-NOW...");

#ifdef USE_ESP32
  esp_err_t err = esp_now_init();
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "esp_now_init failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return;
  }

  err = esp_now_register_recv_cb(ESPNowComponent::on_data_received);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "esp_now_register_recv_cb failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return;
  }

#elif defined(USE_ESP8266)
  int err = esp_now_init();
  if (err) {
    ESP_LOGE(TAG, "esp_now_init failed: %d", err);
    this->mark_failed();
    return;
  }

  err = esp_now_set_self_role(ESP_NOW_ROLE_SLAVE);
  if (err) {
    ESP_LOGE(TAG, "esp_now_set_self_role failed: %d", err);
    this->mark_failed();
    return;
  }

  err = esp_now_register_recv_cb(ESPNowComponent::on_data_received);
  if (err) {
    ESP_LOGE(TAG, "esp_now_register_recv_cb failed: %d", err);
    this->mark_failed();
    return;
  }
#endif

  ESP_LOGCONFIG(TAG, "ESP-NOW setup complete");
}
void ESPNowComponent::loop() {
  while (!receive_queue_.empty()) {
    std::unique_ptr<ESPNowPacket> packet = std::move(this->receive_queue_.front());
    this->receive_queue_.pop();
#if ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_DEBUG
    {
      // Format locally so we don't depend on ESPHome helpers: the std::string
      // returning format_hex_pretty() was removed in recent ESPHome versions.
      const auto bssid = packet->get_bssid();
      const auto data = packet->get_data();
      char mac_str[6 * 3];
      static char data_str[250 * 3 + 1];  // ESP-NOW max payload is 250 bytes; static to spare the stack
      char *p = mac_str;
      for (size_t i = 0; i < bssid.size(); i++)
        p += snprintf(p, sizeof(mac_str) - (p - mac_str), i ? ":%02X" : "%02X", bssid[i]);
      data_str[0] = '\0';
      p = data_str;
      for (size_t i = 0; i < data.size() && i < 250; i++)
        p += snprintf(p, sizeof(data_str) - (p - data_str), i ? ".%02X" : "%02X", data[i]);
      ESP_LOGD(TAG, "mac: %s, data: %s", mac_str, data_str);
    }
#endif
    for (auto *listener : this->listeners_)
      listener->on_esp_now_message(*packet);

    this->on_packet_->trigger(*packet);
  }
}
void ESPNowComponent::dump_config() { ESP_LOGCONFIG(TAG, "esp_now:"); }

#ifdef USE_ESP8266
void ESPNowComponent::on_data_received(uint8_t *bssid, uint8_t *data, uint8_t len) {
  auto packet = make_unique<ESPNowPacket>(bssid, data, len);
#elif defined(USE_ESP32)
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
void ESPNowComponent::on_data_received(const esp_now_recv_info_t *esp_now_info, const uint8_t *data, int len) {
  auto packet = make_unique<ESPNowPacket>(esp_now_info->src_addr, data, len);
#else
void ESPNowComponent::on_data_received(const uint8_t *bssid, const uint8_t *data, int len) {
  auto packet = make_unique<ESPNowPacket>(bssid, data, len);
#endif
#endif
  global_esp_now->receive_queue_.push(std::move(packet));
}

ESPNowComponent *global_esp_now = nullptr;

}  // namespace esp_now
}  // namespace esphome
