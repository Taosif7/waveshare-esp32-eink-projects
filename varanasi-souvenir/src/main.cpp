#include <Arduino.h>
#include <esp_attr.h>
#include <esp_sleep.h>

#include "epaper_config.h"
#include "exio/esp_io_expander_tca9554.h"
#include "port_display.h"
#include "port_i2c.h"
#include "varanasi_bitmap.h"

// Survives a deep-sleep reset, including the USB wake that brings setup()
// back without a power cycle. Lost when the battery latch actually drops,
// so the next PWR press paints once. Never set this before the waveform
// has finished: a second boot must not be the one that first touches the panel.
static constexpr uint32_t kShownMagic = 0x56415231u;
static RTC_DATA_ATTR uint32_t gShown = 0;

static I2cMasterBus *i2c_bus = nullptr;
static esp_io_expander_handle_t io_expander = nullptr;

// EXIO0 is panel power. EXIO5 is the battery soft-power latch.
static constexpr uint32_t kRails = IO_EXPANDER_PIN_NUM_0 | IO_EXPANDER_PIN_NUM_5;

static bool expander_begin() {
  if (io_expander != nullptr) {
    return true;
  }
  i2c_bus = I2cMasterBus::requestInstance(ESP32_I2C_SCL_PIN, ESP32_I2C_SDA_PIN, ESP32_I2C_DEV_NUM);
  if (i2c_bus == nullptr) {
    return false;
  }
  return esp_io_expander_new_i2c_tca9554(
             i2c_bus->Get_I2cBusHandle(), ESP_IO_EXPANDER_I2C_TCA9554_ADDRESS_000,
             &io_expander) == ESP_OK;
}

static bool rails_set(uint8_t level) {
  if (!expander_begin()) {
    return false;
  }
  if (esp_io_expander_set_dir(io_expander, kRails, IO_EXPANDER_OUTPUT) != ESP_OK) {
    return false;
  }
  return esp_io_expander_set_level(io_expander, kRails, level) == ESP_OK;
}

static bool rails_set_retry(uint8_t level) {
  for (int attempt = 0; attempt < 8; ++attempt) {
    if (rails_set(level)) {
      return true;
    }
    delay(30);
  }
  return false;
}

static void park() {
  // No wake source. A button must not bring the CPU back and redraw.
  Serial.flush();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  esp_deep_sleep_start();
  while (true) {
    delay(1000);
  }
}

static void show_souvenir() {
  // Rails are already held. Give the panel supply a moment to settle.
  delay(100);

  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  pinMode(PWR_BUTTON_PIN, INPUT_PULLUP);

  PortDisplay_Init();
  EPD_Init();
  EPD_BlitFullscreen(kVaranasiBitmap);
  // Both RAM planes, full waveform. Partial mode is not armed, and nothing
  // after this writes the panel — including shutdown.
  EPD_DisplayPartBaseImage();
  EPD_DeepSleep();

  // Drop the rails only after the controller is asleep. The expander driver's
  // constructor rewrites the TCA9554 to all-high, so this is the one time we
  // talk to it on the way down — a later boot must not construct it again.
  if (rails_set_retry(0)) {
    gShown = kShownMagic;
    Serial.println("varanasi: image latched, panel asleep, power released");
  } else {
    Serial.println("varanasi: panel asleep, latch drop failed");
  }
  park();
}

void setup() {
  if (gShown == kShownMagic) {
    // Already on the glass, rails already down. Do not construct the
    // TCA9554 driver and do not reset the panel: both can power the
    // controller back up and run a blank waveform.
    Serial.begin(115200);
    Serial.println("varanasi: already shown, staying down");
    park();
  }

  // On battery the board dies when PWR is released, until EXIO5 is high.
  // Latch before Serial.begin: that call waits for USB and would drop a
  // short press before a single pixel is drawn.
  if (!rails_set_retry(1)) {
    Serial.begin(115200);
    Serial.println("varanasi: TCA9554 did not latch");
    park();
  }

  Serial.begin(115200);
  delay(200);
  Serial.println("varanasi: paint");
  show_souvenir();
}

void loop() {
  delay(1000);
}
