#include <WiFi.h>
#include <WebServer.h>
#include "Page.h"

WebServer server(80);
const char* apName = "Vibe32";
const char* apPassword = "Vibe32-local";
const char* headers[] = {"Origin"};

bool hotspotReady;

void reportStatus() {
  if (hotspotReady) {
    Serial.print("Vibe32 ready: http://");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("Vibe32 could not start its Wi-Fi hotspot");
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  hotspotReady = WiFi.softAP(apName, apPassword);
  server.collectHeaders(headers, 1);
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", page);
  });
  server.on("/network", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain", WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String(""));
  });
  server.on("/network", HTTP_POST, []() {
    if (server.client().localIP() != WiFi.softAPIP() ||
        server.header("Origin") != "http://" + WiFi.softAPIP().toString()) {
      server.send(403, "text/plain", "Connect directly to the Vibe32 hotspot");
      return;
    }
    String ssid = server.arg("ssid");
    String password = server.arg("password");
    if (ssid.length() == 0 || ssid.length() > 32 ||
        (password.length() && (password.length() < 8 || password.length() > 63))) {
      server.send(400, "text/plain", "Invalid Wi-Fi name or password length");
      return;
    }
    server.send(202, "text/plain", "");
    WiFi.disconnect();
    WiFi.begin(ssid.c_str(), password.c_str());
  });
  server.begin();
  reportStatus();
}

void loop() {
  server.handleClient();
  if (Serial.available()) {
    const int command = Serial.read();
    if (command == '?') reportStatus();
    if (command == '!') {
      Serial.printf("VIBE32 %u\n", static_cast<unsigned>(sizeof(page) - 1));
      Serial.write(reinterpret_cast<const uint8_t*>(page), sizeof(page) - 1);
    }
  }
  delay(2);
}
