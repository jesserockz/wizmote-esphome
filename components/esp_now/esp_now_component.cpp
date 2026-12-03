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

    char mac_buf[18];
    char data_buf[768];
    format_hex_pretty_to(mac_buf, packet->get_bssid().data(), 6);
    format_hex_pretty_to(data_buf, packet->get_data().data(), packet->get_data().size());
    ESP_LOGD(TAG, "mac: %s, data: %s", mac_buf, data_buf);

    for (auto *listener : this->listeners_)
      listener->on_esp_now_message(*packet);

    this->on_packet_->trigger(*packet);
  }
}

void ESPNowComponent::dump_config() { ESP_LOGCONFIG(TAG, "esp_now:"); }

#ifdef USE_ESP8266
void ESPNowComponent::on_data_received(uint8_t *bssid, uint8_t *data, uint8_t len) {
  if (global_esp_now == nullptr)
    return;
  auto packet = make_unique<ESPNowPacket>(bssid, data, len);
#elif defined(USE_ESP32)
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
void ESPNowComponent::on_data_received(const esp_now_recv_info_t *esp_now_info, const uint8_t *data, int len) {
  if (global_esp_now == nullptr || esp_now_info == nullptr)
    return;
  auto packet = make_unique<ESPNowPacket>(esp_now_info->src_addr, data, len);
#else
void ESPNowComponent::on_data_received(const uint8_t *bssid, const uint8_t *data, int len) {
  if (global_esp_now == nullptr)
    return;
  auto packet = make_unique<ESPNowPacket>(bssid, data, len);
#endif
#endif
  global_esp_now->receive_queue_.push(std::move(packet));
}

ESPNowComponent *global_esp_now = nullptr;

}  // namespace esp_now
}  // namespace esphome
