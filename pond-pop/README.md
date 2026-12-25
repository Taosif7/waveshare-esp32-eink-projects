# Pond Pop

An original 8-bit duck shooter. An **ESP32-C3 Super Mini** sits in a toy gun, hosts a Wi-Fi access point, and serves a 426×240 widescreen canvas page. A laptop or TV browser joins that network and plays. Aim comes from an MPU6050 gyro when one is on the bus, otherwise from an ADXL345 tilt, otherwise from a joystick. The trigger is a 3-pin active-high button. The page also plays with the mouse when no gun is connected.

The working name lives in one constant, `GAME_NAME`, in `data/app.js`. Art, the frog sidekick, the dusk palette, the HUD, and the chiptune are original.

There is no e-paper and no OLED on this build.

## Parts

| Part | Role |
|------|------|
| ESP32-C3 Super Mini | Gun brain, AP, page, WebSocket |
| MPU6050 (GY-521) | Primary aim: yaw/pitch rate, Wii-style. Optional until the module arrives |
| ADXL345 | Fallback aim: pitch for vertical, roll for horizontal |
| 3-pin button module | Trigger. Active-high |
| Analog joystick | Emergency aim if neither IMU answers |
| Toy gun body | Mount for the board, sensor, and trigger |
| USB-C cable | Power and flashing |

## Wiring — ESP32-C3 Super Mini

Power every module from **3.3**. Do not use **5V**. Leave **GPIO18 / GPIO19** for USB. Leave straps **GPIO2 / GPIO8 / GPIO9** alone.

| MPU6050 or ADXL345 | Board pin | GPIO | Notes |
|--------------------|-----------|------|--------|
| VCC | **3.3** | — | |
| GND | **G** | — | |
| SDA | **6** | 6 | Same I2C bus as the other C3 sketches |
| SCL | **7** | 7 | |
| MPU6050 AD0 | **G** | — | Address `0x68` |
| ADXL345 CS | **3.3** | — | High selects I2C |
| ADXL345 SDO | **G** | — | Address `0x53` |

Mount the sensor flat and aligned with the barrel, chip up, X toward the muzzle. Flip `MPU_YAW_SIGN`, `MPU_PITCH_SIGN`, `ADXL_ROLL_SIGN`, or `ADXL_PITCH_SIGN` in `src/config.h` if an axis aims backwards.

| Trigger (3-pin module) | Board pin | GPIO | Notes |
|------------------------|-----------|------|--------|
| VCC | **3.3** | — | |
| GND | **G** | — | |
| SIG | **3** | 3 | **Active-high.** Firmware uses `INPUT_PULLDOWN`. `INPUT_PULLUP` is wrong for this module |

| Joystick (optional) | Board pin | GPIO |
|---------------------|-----------|------|
| GND | **G** | — |
| +5V / VCC | **3.3** | — |
| VRx | **0** | 0 |
| VRy | **1** | 1 |

## Flash

```bash
cd pond-pop
pio run -e esp32-c3-mini -t upload
pio device monitor -e esp32-c3-mini
```

Or use the workspace **pond-pop** Flash run config.

AP mode is the default and does not need `.env`. To join home Wi-Fi instead, uncomment `-DPOND_POP_WIFI_STA=1` in `platformio.ini`, fill the workspace-root `.env`, and rebuild. STA prints the DHCP address (also try `http://pond-pop.local/`).

Force an aim source with `-DFORCE_AIM_MODE=1` (MPU), `2` (ADXL), or `3` (joystick). `0` auto-detects: MPU6050 first, then ADXL345, then joystick.

## Connect

1. Power the gun.
2. Join the open Wi-Fi network **pond-pop**.
3. Open [http://192.168.4.1/](http://192.168.4.1/).
4. Click **Start** once to unlock sound.
5. Pull the trigger, or click, to begin.

The laptop loses internet while it is on the gun AP. That is expected.

With no gun on the network the same page is playable with the mouse: move to aim, click to fire. The 16:9 game field fills a widescreen display without distorting the art. Use **Fullscreen** on the start screen or in-game, or press `F` to toggle fullscreen. `D` toggles a debug overlay. Keys `1`–`5` set sensitivity. `R` asks the gun to re-centre.

## Calibration

Hold the gun still and point it at the centre of the screen.

- Hold the trigger while the board powers on, then release, to re-centre at boot.
- During play, hold the trigger for about 1.5 s to re-centre. In gyro mode that also remeasures bias. In tilt mode it stores the current pose as centre.

Gyro mode integrates yaw and pitch rate, with a dead-zone so hand tremor does not jitter the crosshair. Tilt mode cannot sense yaw: aim by pitching and rolling the gun. Tilt needs a heavier smooth, so it lags a little more than the gyro.

Serial prints the I2C scan, the chosen mode, and each shot.

## Play

Each round sends ten marsh birds across a dusk pond, usually two at a time. Three shots per wave. Hit enough birds to pass; the quota rises with the round. The frog pops up after each wave. Eight rounds, then the score card. The page draws a 256×240 dithered scene and puts the score, prompts, and banners in crisp HTML text on top.
