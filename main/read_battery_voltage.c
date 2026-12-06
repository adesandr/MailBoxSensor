/**
 * @file read_battery_voltage.c
 * @author Alain Désandré
 * @date November 29th 2026
 * @brief Calibrate and read the ADC (pin 35) connected to a Voltage divider 100k/100k
 *        Value needs to be multiply by 2. Works only for Lolin 32D or need to add two 100kOhm divider resistors for other ESP32 boards.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "read_battery_voltage.h"

static const char *TAG = "BATTERIE";

float read_battery_voltage(void) {

    // 1. Initializing the ADC1 unit
    adc_oneshot_unit_handle_t adc1_handle;
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = VBAT_ADC_UNIT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config, &adc1_handle));

    // 2. Channel Configuration (GPIO 3 on Lolin 32D)
    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = VBAT_ADC_ATTEN,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, VBAT_ADC_CHANNEL, &config));

    // 3. Calibration Initialization (Line Fitting for ESP32)
    adc_cali_handle_t cali_handle = NULL;
    adc_cali_line_fitting_config_t cali_config = {
        .unit_id = VBAT_ADC_UNIT,
        .atten = VBAT_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    bool cali_ok = (adc_cali_create_scheme_line_fitting(&cali_config, &cali_handle) == ESP_OK);
    ESP_LOGI(TAG,"Calibration %s", cali_ok ? "OK" : "NOK");

    // 4. Reading and averaging over 10 samples
    int somme_mv = 0;
    int echantillons_valides = 0;

    for (int i = 0; i < 10; i++) {
        int raw = 0;
        int voltage_mv = 0;
        if (adc_oneshot_read(adc1_handle, VBAT_ADC_CHANNEL, &raw) == ESP_OK) {
            if (cali_ok && adc_cali_raw_to_voltage(cali_handle, raw, &voltage_mv) == ESP_OK) {
                somme_mv += voltage_mv;
                echantillons_valides++;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(2));
    }

    // 5.Freeing up resources before deep sleep
    if (cali_ok) {
        adc_cali_delete_scheme_line_fitting(cali_handle);
    }
    ESP_ERROR_CHECK(adc_oneshot_del_unit(adc1_handle));

    if (echantillons_valides == 0) {
        return 0.0f;
    }

    // 6. Average in mV, multiplied by 2 (100k/100k divider bridge), converted to volts
    float moyenne_mv = (float)somme_mv / echantillons_valides;
    return (moyenne_mv * 2.0f) / 1000.0f;
}