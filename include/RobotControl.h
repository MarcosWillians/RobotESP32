#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

struct ControlState {
  int8_t leftX = 0;
  int8_t leftY = 0;
  int8_t rightX = 0;
  int8_t rightY = 0;
  uint8_t buttons = 0;
};

enum ControlButton : uint8_t {
  ButtonA = 1 << 0,
  ButtonB = 1 << 1,
  ButtonX = 1 << 2,
  ButtonY = 1 << 3
};

class RobotControl {
 public:
  using HotspotCallback = void (*)(const IPAddress &ip);
  using StateCallback = void (*)(const ControlState &state);

  bool begin(HotspotCallback onHotspot, StateCallback onState);
  void loop();

 private:
  void onWebSocketEvent(uint8_t client, WStype_t type, uint8_t *payload,
                        size_t length);
  void releaseControl();

  WebServer server_{80};
  WebSocketsServer socket_{81};
  StateCallback onState_ = nullptr;
  ControlState state_;
  int activeClient_ = -1;
  unsigned long lastPacket_ = 0;
};
