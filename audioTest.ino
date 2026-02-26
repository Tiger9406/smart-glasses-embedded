#include <Arduino.h>
#include "driver/i2s.h"

#define I2S_BCLK   14
#define I2S_LRCLK  15
#define I2S_DOUT   13

static const int SAMPLE_RATE = 16000;
static const int DMA_BUF_LEN = 512;
static const int DMA_BUF_CNT = 4;

static int32_t i2s_in[DMA_BUF_LEN];
static int16_t pcm_out[DMA_BUF_LEN];

void setupI2S() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,  // or ONLY_RIGHT depending on your L/R connection
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = DMA_BUF_CNT,
    .dma_buf_len = DMA_BUF_LEN,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };
  
  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRCLK,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_DOUT
  };
  
  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
  i2s_zero_dma_buffer(I2S_NUM_0);
}

void setup() {
  Serial.begin(2000000);
  delay(500);
  setupI2S();
  delay(500);
}

void loop() {
  size_t bytes_read = 0;
  i2s_read(I2S_NUM_0, (void*)i2s_in, sizeof(i2s_in), &bytes_read, portMAX_DELAY);
  
  int samples = bytes_read / sizeof(int32_t);
  
  // Simple high-pass filter to remove DC offset
  static int32_t dc_sum = 0;
  
  for (int i = 0; i < samples; i++) {
    dc_sum = (dc_sum * 15 + i2s_in[i]) >> 4;  // Moving average
    int32_t filtered = i2s_in[i] - dc_sum;
    
    // Try bit shift of 11 (can also try 12, 13, or 14)
    pcm_out[i] = (int16_t)(filtered >> 14);
  }
  
  Serial.write((uint8_t*)pcm_out, samples * sizeof(int16_t));
}
