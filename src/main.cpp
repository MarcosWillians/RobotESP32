#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>

#include "RobotControl.h"

constexpr int OLED_RESET = 16;
constexpr int OLED_ADDRESS = 0x3C;

Adafruit_SSD1306 display(128, 64, &Wire, OLED_RESET);
RobotControl control;
IPAddress controlIp;
ControlState displayState;
bool displayNeedsUpdate = false;
unsigned long lastDisplayUpdate = 0;

void updateDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Wi-Fi: Robo-Controle");
  display.print("IP: ");
  display.println(controlIp);
  display.printf("Esq X:%4d Y:%4d\n", displayState.leftX, displayState.leftY);
  display.printf("Dir X:%4d Y:%4d\n", displayState.rightX, displayState.rightY);
  display.display();
  lastDisplayUpdate = millis();
  displayNeedsUpdate = false;
}

void onHotspotReady(const IPAddress &ip) {
  Serial.print("IP do controle: ");
  Serial.println(ip);
  controlIp = ip;
  updateDisplay();
}

void onControlUpdate(const ControlState &state) {
  if (state.leftX != displayState.leftX || state.leftY != displayState.leftY ||
      state.rightX != displayState.rightX || state.rightY != displayState.rightY) {
    displayState = state;
    displayNeedsUpdate = true;
  }
  Serial.printf("Esq: %d,%d Dir: %d,%d Botoes: %u\n",
                state.leftX, state.leftY, state.rightX, state.rightY,
                static_cast<unsigned>(state.buttons));
}

void setup() {
  Serial.begin(115200);
  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("Falha ao iniciar o OLED");
    while (true) {
      delay(1000);
    }
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Iniciando Wi-Fi...");
  display.display();

  if (!control.begin(onHotspotReady, onControlUpdate)) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Erro no Wi-Fi");
    display.display();
  }
}

void loop() {
  control.loop();
  if (displayNeedsUpdate && millis() - lastDisplayUpdate >= 100) {
    updateDisplay();
  }
}