#include "web.h"

#include <ESPmDNS.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

#include "aim.h"
#include "config.h"
#include "sensor.h"
#include "web_assets.h"

#ifdef POND_POP_WIFI_STA
#ifndef WIFI_SSID
#error "WIFI_SSID missing — check workspace-root .env and scripts/load_env.py"
#endif
#ifndef WIFI_PASS
#error "WIFI_PASS missing — check workspace-root .env and scripts/load_env.py"
#endif
#endif

static AsyncWebServer s_server(80);
static AsyncWebSocket s_ws("/ws");
static WebMsgHandler s_handler = nullptr;

static void send_hello(AsyncWebSocketClient *client) {
  char buf[96];
  snprintf(buf, sizeof(buf), "{\"t\":\"hello\",\"mode\":\"%s\",\"sens\":%u}",
           aim_mode_name(sensor_mode()), static_cast<unsigned>(aim_sensitivity()));
  client->text(buf);
}

static void on_ws_event(AsyncWebSocket *server, AsyncWebSocketClient *client,
                        AwsEventType type, void *arg, uint8_t *data, size_t len) {
  (void)server;
  if (type == WS_EVT_CONNECT) {
    send_hello(client);
    return;
  }
  if (type == WS_EVT_DATA && s_handler != nullptr && arg != nullptr) {
    AwsFrameInfo *info = static_cast<AwsFrameInfo *>(arg);
    if (info->opcode == WS_TEXT && info->final && info->index == 0 && info->len == len) {
      s_handler(reinterpret_cast<const char *>(data), len);
    }
  }
}

static void send_asset(AsyncWebServerRequest *request, const char *body,
                       const char *content_type) {
  AsyncWebServerResponse *response =
      request->beginResponse(200, content_type, body);
  response->addHeader("Cache-Control", "no-store");
  request->send(response);
}

static bool start_ap() {
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  const IPAddress ip(192, 168, 4, 1);
  const IPAddress gw(192, 168, 4, 1);
  const IPAddress mask(255, 255, 255, 0);
  WiFi.softAPConfig(ip, gw, mask);
  if (!WiFi.softAP(AP_SSID)) {
    Serial.println("softAP failed");
    return false;
  }
  Serial.print("AP ");
  Serial.print(AP_SSID);
  Serial.print("  IP=");
  Serial.println(WiFi.softAPIP());
  return true;
}

#ifdef POND_POP_WIFI_STA
static bool start_sta() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setHostname("pond-pop");
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > WIFI_CONNECT_TIMEOUT_MS) {
      Serial.println("Wi-Fi connect timed out");
      return false;
    }
    delay(200);
    Serial.print('.');
  }
  Serial.println();
  Serial.print("Wi-Fi OK  IP=");
  Serial.println(WiFi.localIP());

  if (MDNS.begin("pond-pop")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS: http://pond-pop.local/");
  }
  return true;
}
#endif

bool web_begin() {
#ifdef POND_POP_WIFI_STA
  if (!start_sta()) {
    Serial.println("STA failed, falling back to AP");
    if (!start_ap()) {
      return false;
    }
  }
#else
  if (!start_ap()) {
    return false;
  }
#endif

  s_ws.onEvent(on_ws_event);
  s_server.addHandler(&s_ws);

  s_server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    send_asset(request, ASSET_INDEX_HTML, "text/html; charset=utf-8");
  });
  s_server.on("/index.html", HTTP_GET, [](AsyncWebServerRequest *request) {
    send_asset(request, ASSET_INDEX_HTML, "text/html; charset=utf-8");
  });
  s_server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request) {
    send_asset(request, ASSET_STYLE_CSS, "text/css; charset=utf-8");
  });
  s_server.on("/app.js", HTTP_GET, [](AsyncWebServerRequest *request) {
    send_asset(request, ASSET_APP_JS, "application/javascript; charset=utf-8");
  });
  s_server.on("/sprites.js", HTTP_GET, [](AsyncWebServerRequest *request) {
    send_asset(request, ASSET_SPRITES_JS, "application/javascript; charset=utf-8");
  });
  s_server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/plain", "Not found");
  });
  s_server.begin();
  return true;
}

void web_loop() {
  s_ws.cleanupClients();
}

void web_broadcast(const char *message) {
  if (message == nullptr || message[0] == '\0') {
    return;
  }
  s_ws.textAll(message);
}

void web_set_handler(WebMsgHandler handler) {
  s_handler = handler;
}

IPAddress web_ip() {
#ifdef POND_POP_WIFI_STA
  if (WiFi.status() == WL_CONNECTED) {
    return WiFi.localIP();
  }
#endif
  return WiFi.softAPIP();
}

bool web_has_client() {
  return s_ws.count() > 0;
}
