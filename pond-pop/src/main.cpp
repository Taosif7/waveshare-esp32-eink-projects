#include <Arduino.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aim.h"
#include "config.h"
#include "i2c_bus.h"
#include "sensor.h"
#include "trigger.h"
#include "web.h"

static uint32_t s_last_sample_ms = 0;
static uint32_t s_last_aim_ms = 0;
static int16_t s_last_sent_x = -1;
static int16_t s_last_sent_y = -1;
static bool s_last_trigger_down = false;
static bool s_boot_hold_done = false;

static void send_aim(bool force) {
  const int16_t x = aim_x();
  const int16_t y = aim_y();
  if (!force && x == s_last_sent_x && y == s_last_sent_y) {
    return;
  }
  char buf[48];
  snprintf(buf, sizeof(buf), "{\"t\":\"aim\",\"x\":%d,\"y\":%d}", x, y);
  web_broadcast(buf);
  s_last_sent_x = x;
  s_last_sent_y = y;
}

static void send_shot() {
  char buf[48];
  snprintf(buf, sizeof(buf), "{\"t\":\"shot\",\"x\":%d,\"y\":%d}", aim_x(), aim_y());
  web_broadcast(buf);
}

static void send_trigger(bool down) {
  web_broadcast(down ? "{\"t\":\"trigger\",\"down\":true}" : "{\"t\":\"trigger\",\"down\":false}");
}

static void do_recenter() {
  aim_recenter();
  web_broadcast("{\"t\":\"recenter\"}");
  send_aim(true);
  Serial.println("re-centred");
}

static int json_int_after(const char *msg, const char *key) {
  const char *p = strstr(msg, key);
  if (p == nullptr) {
    return -1;
  }
  p += strlen(key);
  while (*p == ' ' || *p == ':' || *p == '"') {
    p++;
  }
  return atoi(p);
}

static void on_page_msg(const char *msg, size_t len) {
  if (msg == nullptr || len == 0) {
    return;
  }
  char buf[96];
  if (len >= sizeof(buf)) {
    len = sizeof(buf) - 1;
  }
  memcpy(buf, msg, len);
  buf[len] = '\0';

  if (strstr(buf, "\"recenter\"") != nullptr) {
    do_recenter();
    return;
  }
  if (strstr(buf, "\"sens\"") != nullptr) {
    const int v = json_int_after(buf, "\"v\"");
    if (v >= AIM_SENS_MIN && v <= AIM_SENS_MAX) {
      aim_set_sensitivity(static_cast<uint8_t>(v));
      char hello[96];
      snprintf(hello, sizeof(hello), "{\"t\":\"hello\",\"mode\":\"%s\",\"sens\":%u}",
               aim_mode_name(sensor_mode()), static_cast<unsigned>(aim_sensitivity()));
      web_broadcast(hello);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("pond-pop");

  trigger_begin();
  i2c_begin();
  const AimMode mode = sensor_begin();
  Serial.printf("aim mode: %s\n", aim_mode_name(mode));
  aim_begin(mode);

  if (trigger_held_at_boot()) {
    Serial.println("Trigger held at boot — release, then hold still to re-centre");
    while (trigger_is_down()) {
      trigger_poll();
      delay(10);
    }
    delay(200);
    s_boot_hold_done = true;
  }
  aim_calibrate();
  if (s_boot_hold_done) {
    Serial.println("boot re-centre done");
  }

  web_set_handler(on_page_msg);
  if (!web_begin()) {
    Serial.println("Web/Wi-Fi failed");
  } else {
    Serial.print("Open http://");
    Serial.print(web_ip());
    Serial.println('/');
  }

  s_last_sample_ms = millis();
  s_last_aim_ms = s_last_sample_ms;
}

void loop() {
  trigger_poll();
  web_loop();

  const uint32_t now = millis();
  if (now - s_last_sample_ms >= SAMPLE_MS) {
    const float dt = (now - s_last_sample_ms) / 1000.0f;
    s_last_sample_ms = now;
    aim_tick(dt);
  }

  if (web_has_client() && (now - s_last_aim_ms >= AIM_SEND_MS)) {
    s_last_aim_ms = now;
    send_aim(false);
  }

  const bool down = trigger_is_down();
  if (down != s_last_trigger_down) {
    s_last_trigger_down = down;
    send_trigger(down);
  }

  if (trigger_was_pressed()) {
    send_shot();
    Serial.printf("shot %d,%d\n", aim_x(), aim_y());
  }
  trigger_was_released();

  if (trigger_long_press()) {
    do_recenter();
  }
}
