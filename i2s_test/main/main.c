#include "driver/i2s_std.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <math.h>

#define BCK_PIN  27
#define WS_PIN   25
#define DOUT_PIN 26
#define SAMPLE_RATE 44100
#define TONE_HZ 440

static const char *TAG = "I2S_TEST";

void app_main(void) {
    i2s_chan_handle_t tx_handle;
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &tx_handle, NULL));

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = BCK_PIN,
            .ws   = WS_PIN,
            .dout = DOUT_PIN,
            .din  = I2S_GPIO_UNUSED,
            .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
        },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_handle, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(tx_handle));
    ESP_LOGI(TAG, "I2S tone test running: BCK=%d WS=%d DOUT=%d", BCK_PIN, WS_PIN, DOUT_PIN);

    const int BUF_SAMPLES = 256;
    int32_t buf[BUF_SAMPLES * 2]; // stereo
    float phase = 0.0f;
    const float phase_inc = 2.0f * (float)M_PI * TONE_HZ / SAMPLE_RATE;

    while (1) {
        for (int i = 0; i < BUF_SAMPLES; i++) {
            int32_t sample = (int32_t)(sinf(phase) * 2000000000.0f);
            buf[2 * i]     = sample;
            buf[2 * i + 1] = sample;
            phase += phase_inc;
            if (phase > 2.0f * (float)M_PI) phase -= 2.0f * (float)M_PI;
        }
        size_t written;
        i2s_channel_write(tx_handle, buf, sizeof(buf), &written, portMAX_DELAY);
    }
}