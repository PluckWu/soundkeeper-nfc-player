#pragma once

// Shared SPI Bus (VSPI)
#define PIN_SPI_SCK      18
#define PIN_SPI_MISO     19
#define PIN_SPI_MOSI     23

// MFRC522 NFC
#define PIN_NFC_CS       5
#define PIN_NFC_RST      4

// microSD Card
#define PIN_SD_CS        32

// MAX98357A I2S Audio
#define PIN_I2S_BCLK     26
#define PIN_I2S_LRC      25
#define PIN_I2S_DOUT     22

// User Interface
#define PIN_BTN_PLAY     27  // Active LOW, use INPUT_PULLUP
#define PIN_POT_VOL      34  // ADC1_CH6, input only
#define PIN_LED_R        16  // RX2, Active HIGH (Common Cathode)
#define PIN_LED_G        17  // TX2, Active HIGH (Common Cathode)
#define PIN_LED_B        21  // Active HIGH (Common Cathode)

