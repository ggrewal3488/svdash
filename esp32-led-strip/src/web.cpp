// Wi-Fi connection and phone control page.

#include "web.h"

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>

#include "config.h"
#include "control.h"
#include "page.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#endif

constexpr uint32_t CONNECT_TIMEOUT_MS = 30000;
constexpr uint32_t HOTSPOT_RETRY_MS = 180000;

enum class Net : uint8_t { Connecting, Online, Hotspot };

static WebServer server(80);
static Net net = Net::Connecting;
static uint32_t netSince = 0;

static void setNet(Net next) {
  net = next;
  netSince = millis();
}

static void startStation() {
  Serial.printf("Connecting to Wi-Fi \"%s\"...\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  setNet(Net::Connecting);
}

static void startHotspot() {
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(HOTSPOT_NAME, HOTSPOT_PASSWORD)) {
    Serial.println("Hotspot failed to start (password needs 8+ characters).");
  }
  Serial.printf("Hotspot \"%s\" is on. Join it, then open http://%s\n",
                HOTSPOT_NAME, WiFi.softAPIP().toString().c_str());
  setNet(Net::Hotspot);
}

static void sendState() {
  char json[128];
  stateJson(json, sizeof(json));
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

static void handleCommandPost() {
  const String body = server.arg("plain");
  char line[48];
  if (body.length() >= sizeof(line)) {
    server.send(400, "text/plain", "Command too long");
    return;
  }
  strlcpy(line, body.c_str(), sizeof(line));
  if (applyCommand(line)) {
    sendState();
  } else {
    server.send(400, "text/plain", "Invalid command");
  }
}

void webBegin() {
  WiFi.persistent(false);
  WiFi.setHostname(HOSTNAME);
  if (strlen(WIFI_SSID) > 0) {
    startStation();
  } else {
    startHotspot();
  }

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", PAGE_HTML); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/command", HTTP_POST, handleCommandPost);
  server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

void webPoll() {
  server.handleClient();

  const bool connected = WiFi.status() == WL_CONNECTED;
  const uint32_t elapsed = millis() - netSince;
  switch (net) {
    case Net::Connecting:
      if (connected) {
        setNet(Net::Online);
        MDNS.end();
        if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
        Serial.printf("Wi-Fi connected. Open http://%s or http://%s.local\n",
                      WiFi.localIP().toString().c_str(), HOSTNAME);
      } else if (elapsed > CONNECT_TIMEOUT_MS) {
        Serial.println("Could not join Wi-Fi.");
        startHotspot();
      }
      break;
    case Net::Online:
      if (!connected) {
        Serial.println("Wi-Fi lost.");
        startStation();
      }
      break;
    case Net::Hotspot:
      // The router may just have been slow to start, so try it again unless
      // someone is using the hotspot.
      if (strlen(WIFI_SSID) > 0 && elapsed > HOTSPOT_RETRY_MS) {
        if (WiFi.softAPgetStationNum() == 0) {
          startStation();
        } else {
          netSince = millis();
        }
      }
      break;
  }
}
