#include "RobotControl.h"

#include <WiFi.h>
#include "ControlPage.h"

namespace {
constexpr char AP_SSID[] = "Robo-Controle";
constexpr char AP_PASSWORD[] = "robo12345";
constexpr unsigned long CONTROL_TIMEOUT_MS = 500;
const IPAddress AP_IP(192, 168, 4, 1);
const IPAddress AP_MASK(255, 255, 255, 0);

bool parsePacket(const uint8_t *payload, size_t length, ControlState &state) {
  int values[5] = {};
  size_t position = 0;
  for (int i = 0; i < 5; ++i) {
    bool negative = position < length && payload[position] == '-';
    if (negative) ++position;
    size_t digits = 0;
    while (position < length && payload[position] >= '0' && payload[position] <= '9') {
      if (++digits > 3) return false;
      values[i] = values[i] * 10 + payload[position++] - '0';
    }
    if (digits == 0) return false;
    if (negative) values[i] = -values[i];
    if (i < 4) {
      if (position == length || payload[position++] != ',') return false;
    }
  }
  if (position != length || values[0] < -100 || values[0] > 100 ||
      values[1] < -100 || values[1] > 100 ||
      values[2] < -100 || values[2] > 100 ||
      values[3] < -100 || values[3] > 100 ||
      values[4] < 0 || values[4] > 15) return false;
  state.leftX = values[0];
  state.leftY = values[1];
  state.rightX = values[2];
  state.rightY = values[3];
  state.buttons = values[4];
  return true;
}
}

bool RobotControl::begin(HotspotCallback onHotspot, StateCallback onState) {
  onState_ = onState;
  if (!WiFi.mode(WIFI_AP) || !WiFi.softAPConfig(AP_IP, AP_IP, AP_MASK) ||
      !WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.println("Erro ao iniciar o ponto de acesso Wi-Fi");
    return false;
  }

  server_.on("/", HTTP_GET, [this]() {
    server_.send_P(200, "text/html; charset=utf-8", CONTROL_PAGE);
  });
  server_.begin();
  socket_.begin();
  socket_.onEvent([this](uint8_t client, WStype_t type, uint8_t *payload, size_t length) {
    onWebSocketEvent(client, type, payload, length);
  });

  if (onHotspot) {
    onHotspot(WiFi.softAPIP());
  }
  return true;
}

void RobotControl::loop() {
  if (activeClient_ >= 0 && millis() - lastPacket_ >= CONTROL_TIMEOUT_MS) {
    const uint8_t client = static_cast<uint8_t>(activeClient_);
    releaseControl();
    socket_.disconnect(client);
    Serial.println("Controle interrompido: tempo limite de pacotes");
  }
  socket_.loop();
  server_.handleClient();
}

void RobotControl::releaseControl() {
  activeClient_ = -1;
  state_ = ControlState{};
  if (onState_) {
    onState_(state_);
  }
}

void RobotControl::onWebSocketEvent(uint8_t client, WStype_t type, uint8_t *payload,
                                    size_t length) {
  if (type == WStype_CONNECTED) {
    if (activeClient_ >= 0) {
      Serial.println("Controle recusado: ja existe um cliente");
      socket_.disconnect(client);
      return;
    }
    activeClient_ = client;
    lastPacket_ = millis();
    Serial.println("Controle conectado");
    return;
  }
  if (client != activeClient_) {
    return;
  }
  if (type == WStype_DISCONNECTED) {
    releaseControl();
    Serial.println("Controle desconectado");
    return;
  }
  if (type != WStype_TEXT || length == 0 || length > 32) {
    return;
  }

  ControlState next;
  if (!parsePacket(payload, length, next)) {
    Serial.println("Pacote de controle invalido");
    return;
  }
  state_ = next;
  lastPacket_ = millis();
  if (onState_) {
    onState_(state_);
  }
}
