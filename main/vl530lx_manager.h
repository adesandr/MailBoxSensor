/**
 * @file vl530lx_manager.h
 * @author Alain Désandré
 * @date November 29th 2026
 * @brief Header file for the VL53L0X sensor manager
 * 
 */
#ifndef VL53L0X_MANAGER_H
#define VL53L0X_MANAGER_H  

// I2C Pins configuration for the VL53L0X sensor
#define I2C_PORT     I2C_NUM_0
#define PIN_SDA      GPIO_NUM_21
#define PIN_SCL      GPIO_NUM_22
#define PIN_XSHUT    GPIO_NUM_4   // XSHUT pin connected to GPIO 4 for sensor shutdown control

#define THRESHOLD_DISTANCE_MM  4        // Threshold distance in millimeters for detection
#define FILTER_SAMPLES         5        // Number of samples for moving median filter
#define NB_SAMPLES_STABLES_INIT 10      // Number of stable samples required during initialization  
#define THRESHOLD_DISTANCE_INIT_MM  4   // Threshold distance in millimeters for initialization

#define VL53L0X_CALIBRATION_OFFSET_UM 15000
#define VL53L0X_CALIBRATION_XTALK_MCPS 0.0
#define VL53L0X_CALIBRATION_REF_SPAD \
    &(vl53l0x_ref_spad_calibration_t){ \
        .count = 3, \
        .is_aperture = true \
    }

bool vl53l0x_mesure_distance(uint16_t *);  // Function to measure distance using the VL53L0X sensor
bool detect_if_mail_to_send(uint16_t distance_boite_vide_mm, uint16_t distance_mesuree_mm, bool *courrier_deja_signale);  // Function to determine if an email should be sent based on distance measurements    

#endif