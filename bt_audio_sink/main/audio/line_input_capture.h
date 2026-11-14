#pragma once
#include "esp_adc/adc_continuous.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "../display/audio_tap.h"

class LineInputCapture {
public:
    static void init() {
        adc_continuous_handle_cfg_t handleCfg = {
            .max_store_buf_size = 2048,
            .conv_frame_size = 512,
        };
        esp_err_t err = adc_continuous_new_handle(&handleCfg, &s_handle);
        if (err != ESP_OK) { ESP_LOGE("LineInput", "new_handle failed: %s", esp_err_to_name(err)); return; }

        adc_digi_pattern_config_t pattern[2] = {};
        pattern[0].atten = ADC_ATTEN_DB_12;
        pattern[0].channel = ADC_CHANNEL_7;   // GPIO35, Left
        pattern[0].unit = ADC_UNIT_1;
        pattern[0].bit_width = ADC_BITWIDTH_12;

        pattern[1].atten = ADC_ATTEN_DB_12;
        pattern[1].channel = ADC_CHANNEL_5;   // GPIO33, Right
        pattern[1].unit = ADC_UNIT_1;
        pattern[1].bit_width = ADC_BITWIDTH_12;

        adc_continuous_config_t digCfg = {};
        digCfg.pattern_num = 2;
        digCfg.adc_pattern = pattern;
        digCfg.sample_freq_hz = 44100 * 2;   // driver interleaves both channels within this rate
        digCfg.conv_mode = ADC_CONV_SINGLE_UNIT_1;
        digCfg.format = ADC_DIGI_OUTPUT_FORMAT_TYPE1;

        err = adc_continuous_config(s_handle, &digCfg);
        if (err != ESP_OK) { ESP_LOGE("LineInput", "config failed: %s", esp_err_to_name(err)); return; }

        err = adc_continuous_start(s_handle);
        if (err != ESP_OK) { ESP_LOGE("LineInput", "start failed: %s", esp_err_to_name(err)); return; }

        xTaskCreatePinnedToCore(captureTask, "line_capture", 3072, nullptr, 4, nullptr, 1);
        ESP_LOGI("LineInput", "Stereo ADC capture started: L=GPIO35 R=GPIO33");
    }

private:
    static inline adc_continuous_handle_t s_handle = nullptr;

    static void captureTask(void*) {
        adc_continuous_data_t samples[128];
        int32_t dcAvgL = 0, dcAvgR = 0;
        int16_t lpPrevL = 0, lpPrevR = 0;
        int16_t lastL = 0, lastR = 0;

        for (;;) {
            uint32_t numSamples = 0;
            esp_err_t err = adc_continuous_read_parse(s_handle, samples, 128, &numSamples, pdMS_TO_TICKS(20));
            if (err != ESP_OK) continue;

            for (uint32_t i = 0; i < numSamples; i++) {
                if (!samples[i].valid) continue;
                int16_t raw = ((int16_t)samples[i].raw_data - 2048) << 4;

                if (samples[i].channel == ADC_CHANNEL_7) {
                    dcAvgL += (raw - dcAvgL) >> 7;
                    int16_t dcRemoved = raw - (int16_t)dcAvgL;
                    int16_t filtered = (int16_t)(0.4f * dcRemoved + 0.6f * lpPrevL);
                    lpPrevL = filtered;
                    int32_t val = (int32_t)filtered * 3 / 2;
                    lastL = (int16_t)(val > INT16_MAX ? INT16_MAX : (val < INT16_MIN ? INT16_MIN : val));
                } else if (samples[i].channel == ADC_CHANNEL_5) {
                    dcAvgR += (raw - dcAvgR) >> 7;
                    int16_t dcRemoved = raw - (int16_t)dcAvgR;
                    int16_t filtered = (int16_t)(0.4f * dcRemoved + 0.6f * lpPrevR);
                    lpPrevR = filtered;
                    int32_t val = (int32_t)filtered * 3 / 2;
                    lastR = (int16_t)(val > INT16_MAX ? INT16_MAX : (val < INT16_MIN ? INT16_MIN : val));
                }

                AudioTap::instance().onFrame((int32_t)lastL << 16, (int32_t)lastR << 16);
                // vTaskDelay(2);
            }
        }
    }
};