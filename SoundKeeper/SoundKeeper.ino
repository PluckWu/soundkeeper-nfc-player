#ifndef STANDALONE_MODE
#define STANDALONE_MODE 0
#endif
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <MFRC522.h>
#include <driver/i2s_std.h>
#include <AudioGeneratorMP3a.h>
#include <libhelix-mp3/mp3dec.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <freertos/semphr.h>
#include <esp32-hal-alloc-bt-classic-mem.h>
#include <esp_a2dp_api.h>
#include <esp_avrc_api.h>
#include <esp_gap_bt_api.h>
#include <esp_bt_device.h>
#include <esp_bt_main.h>
#include <cJSON.h>
#include "pins.h"
#include "app.h"
