/**
 * @file vl530lx_manager.c
 * @author Alain Désandré
 * @date November 29th 2026
 * @brief Implementation of the VL53L0X sensor manager
 * 
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "vl53l0x.h"
#include "vl530lx_manager.h"

 static const char *TAG = "VL53L0X";

/** 
 * @brief Compare two uint16_t values
 * @param a Pointer to the first value
 * @param b Pointer to the second value
 * @return The difference between the two values
 */
 static int compare_uint16(const void *a, const void *b) {
     return (*(uint16_t *)a - *(uint16_t *)b);
 }

 /** 
 * @brief Switch the sensor power by controlling the XSHUT pin
 * @param enable true to power on, false to power off
 */
 static void set_sensor_power(bool enable) {
    if (enable) {
        ESP_LOGI(TAG, "Powering ON the VL53L0X sensor");
        gpio_hold_dis(PIN_XSHUT);
        gpio_set_level(PIN_XSHUT, 1);
        vTaskDelay(pdMS_TO_TICKS(5)); // Wait for the sensor to power up
    } else {
        ESP_LOGI(TAG, "Powering OFF the VL53L0X sensor"); 
        gpio_set_level(PIN_XSHUT, 0);
        gpio_hold_en(PIN_XSHUT);      
    }
 }

 /** 
 * @brief Measure the distance using a median filter
 * @param sensor The VL53L0X sensor handle
 * @param out_mm Pointer to the output distance in mm
 * @return true if the measurement was successful, false otherwise
 */
static bool mesurer_distance_mediane(vl53l0x_handle_t sensor, uint16_t *out_mm) {
    uint16_t samples[FILTER_SAMPLES] = {0};
    int valid = 0;

    for (int i = 0; i<15 && i < FILTER_SAMPLES; i++) {
        vl53l0x_data_t data;
        if(vl53l0x_single_measure(sensor, &data) == ESP_OK) {
            ESP_LOGI(TAG, "Mesure %d: Distance = %d mm, Statut = %d, Signal_rate = %f, Ambiant_rate = %f, spads = %f", i+1, data.distance_mm, data.range_status, data.signal_rate_mcps, data.ambient_rate_mcps, data.effective_spad_count);
            if(data.range_status == 0 && data.distance_mm > 30 && data.distance_mm < 1000) {  
                samples[valid++] = data.distance_mm;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10)); // Small delay between measurements
    }

    if (valid < 3) return false; // Not enough valid samples

    qsort(samples, valid, sizeof(uint16_t), compare_uint16);
    *out_mm = samples[valid / 2]; // Median value
    return true;
}

/** 
 * @brief Detect if a mail should be sent based on the distance measurements
 * @param distance_boite_vide_mm The distance when the mailbox is empty
 * @param distance_mesuree_mm The measured distance
 * @param courrier_deja_signale Pointer to the flag indicating if a letter has already been reported
 * @return true if a mail should be sent, false otherwise
 */
bool detect_if_mail_to_send(uint16_t distance_boite_vide_mm, uint16_t distance_mesuree_mm, bool *courrier_deja_signale) { 
    
    static bool mail_to_send = false;

    int difference = (int)( distance_boite_vide_mm) - (int)distance_mesuree_mm;
    if(difference >= THRESHOLD_DISTANCE_MM && !(*courrier_deja_signale)) {
         ESP_LOGW(TAG, "COURRIER DETECTE ! (Hauteur occupée : %d mm)", difference);
        *courrier_deja_signale = true; // On signale que le courrier a été détecté
        mail_to_send = true; // On indique qu'un mail doit être envoyé
        }   
    else if(difference < (THRESHOLD_DISTANCE_MM / 2) && (*courrier_deja_signale)) {
        ESP_LOGW(TAG, "Boîte aux lettres vide. Différence : %d mm", difference);
        *courrier_deja_signale = false; // On réinitialise le signalement si la boîte est vide
        }

    return mail_to_send;

}

/** 
 * @brief Measure the distance using the VL53L0X sensor
 * @param distance_mesuree_mm Pointer to the output distance in mm
 * @return true if the measurement was successful, false otherwise
 */
bool vl53l0x_mesure_distance(uint16_t *distance_mesuree_mm) {

    bool mesure_reussie = false;

    // 1. Configuring the XSHUT pin to reset the sensor
    gpio_config_t xshut_cfg = {
        .pin_bit_mask = 1ULL << PIN_XSHUT,
        .mode = GPIO_MODE_OUTPUT,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&xshut_cfg));

    // 2 Wake up the sensor by setting the XSHUT pin to HIGH
    set_sensor_power(true);

    // 3. Configuring I2C and the VL53L0X sensor
    i2c_master_bus_config_t bus_cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port   = I2C_PORT,  
        .sda_io_num = PIN_SDA,
        .scl_io_num = PIN_SCL,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus_handle;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus_handle));

    vl53l0x_handle_t sensor = NULL;     // CAUTION sensor must be initialized to NULL (checked in vl53l0x_create)
    ESP_ERROR_CHECK(vl53l0x_create(&sensor, bus_handle));
    ESP_ERROR_CHECK(vl53l0x_init(sensor));
    // Apply calibration values tuned for this setup (replace with your own measured values for best accuracy).
    ESP_ERROR_CHECK(vl53l0x_set_reference_spads(sensor, VL53L0X_CALIBRATION_REF_SPAD));         // allows you to configure the reference SPADs (Single-Photon Avalanche Diodes) used by the sensor for its measurements.
    ESP_ERROR_CHECK(vl53l0x_perform_ref_calibration(sensor, &(vl53l0x_ref_calibration_t){}));   // performs a reference calibration on the sensor, which helps improve measurement accuracy by compensating for any inherent offsets or variations in the sensor's performance.
    ESP_ERROR_CHECK(vl53l0x_set_offset_calibration(sensor, VL53L0X_CALIBRATION_OFFSET_UM));     // is used to apply an offset correction to the distances measured by the VL53L0X.
    ESP_ERROR_CHECK(vl53l0x_set_xtalk_calibration(sensor, VL53L0X_CALIBRATION_XTALK_MCPS));     // allows you to configure the optical crosstalk compensation for the VL53L0X.
    ESP_ERROR_CHECK(vl53l0x_set_xtalk_compensation_enable(sensor, true));                       // simply enables or disables the previously configured crosstalk compensation.
    ESP_ERROR_CHECK(vl53l0x_set_profile(sensor, VL53L0X_PROFILE_HIGH_ACCURACY));

   // 4. Taking measurements and applying a median filter to N samples
    *distance_mesuree_mm = 0;
    if(mesurer_distance_mediane(sensor, distance_mesuree_mm)) {       
        ESP_LOGI(TAG, "Distance mesurée : %u mm", *distance_mesuree_mm);
        mesure_reussie = true;
    } else 
        ESP_LOGE(TAG, "Erreur lors de la mesure de distance");

    // 5. Physically turn off the sensor by setting the XSHUT pin to LOW
    set_sensor_power(false);    

    return(mesure_reussie);
}

