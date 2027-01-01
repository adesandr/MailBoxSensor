/** 
 * @file main.c
 * @author Alain Désandré
 * @date November 22th 2026
 * @brief This project is designed to survey a letterbox : wake up the ESP32 from deep sleep each 24h, connect to Wi-Fi, 
 *        synchronize time using SNTP, and send an email via SMTP if a postmail is detected. A mail is also sent each 15 reboot
 *        if no mail has been sent previously to check if the ESP32 is still alive. The ESP32 is powered by a 2900 mAh battery 
 *        and is designed to operate for several months without recharging.
 *        For Initializing the system, the ESP32 wakes up more frequently to measure the distance and determine the empty letterbox distance.
 *        he ESP32 uses the VL53L0X sensor to measure the distance, with a mediane filter to stabilize the readings.
 *        If you not use a Lolin D32 board, and if you want measure the battery voltage, you must use a voltage divider circuit
 *        to reduce the battery voltage to a level that can be read by the ESP32 ADC pin (two resistors in series, for example 100k and 100k,
 *        to divide the voltage by 2).
 *        Components : Lolin ESP32 D32 (with an MDE6211 regulator with a low deep sleep current between 30 µA and 50 µA)
 *                     Module VL53L0X with XSHUT pin connected to GPIO 4
 *                     Batterie NCR18650PF 2900 mAh
 *                     smtp.orange.fr:465
 *                     Measuring Battery Voltage with a Voltage Divider Circuit 100k/100k (included into Lolin ESP32 D32 model
 *                     pkolt/vL530LX library for VL53L0X sensor
 * 
 */
#include "config_secrets.h"
#include "wifi_manager.h"
#include "smtp_client.h"
#include "sntp_synchro.h"
#include "read_battery_voltage.h"
#include "vl530lx_manager.h"

#include "esp_sleep.h"
#include "esp_log.h"

static const char *TAG="MAIN";

/*--- RTC Variables, persist along deep sleep ---*/
RTC_DATA_ATTR uint32_t reboot_counter = 0;                                              // number of reboots
RTC_DATA_ATTR float battery_voltage = 0.0f;                                             // battery voltage 
RTC_DATA_ATTR uint16_t distance_boite_vide_mm = 0;                                      // distance measured without postmail. Calculated during initiationzation phase
RTC_DATA_ATTR bool courrier_deja_signale = false;                                       // If one postmail has been detected, no mail to send to limit battery consumption
RTC_DATA_ATTR uint16_t derniere_distance_mesuree_mm = 0;                                // Last distance measured by the sensor.
RTC_DATA_ATTR bool bInit = false;                                                       // Init Phase if true, Normal phase if false.
RTC_DATA_ATTR uint8_t nb_samples_stables = 0;                                           // stables reads during init phase.
RTC_DATA_ATTR uint64_t wakeup_period_minutes = (uint64_t)WAKEUP_PERIOD_MINUTES_INIT;    // More frequent wakeup during init phase.
RTC_DATA_ATTR uint8_t nb_reboot_without_mail_to_send = 0;                               // Nb of reboots without mail to send. If it reaches NB_REBOOT_WITHOUT_MAIL, a mail is sent to check if the ESP32 is still alive.

void app_main(void)
{
    static bool mail_to_send = false;               // Variable to indicate if an email needs to be sent
    static uint16_t distance_mesuree_mm = 0;        // Variable to store the measured distance
    static int16_t difference_distance_mm = 0;      // Variable to store the difference in distance

    /*--- 1° wakeup ---*/
    ESP_LOGI(TAG,"Wakeup");
    reboot_counter++;
    ESP_LOGI(TAG,"Reboot counter: %d",reboot_counter);

    /*--- Mode Init : Calibration during the initialization, we check if the measure is stabilized ---*/
    if(!bInit)
    {

        if(vl53l0x_mesure_distance(&distance_mesuree_mm)) {
            
            difference_distance_mm = distance_mesuree_mm - derniere_distance_mesuree_mm;

            if(difference_distance_mm < 0) 
                difference_distance_mm = -difference_distance_mm;

            if(difference_distance_mm < THRESHOLD_DISTANCE_INIT_MM) {
                nb_samples_stables++;
                distance_boite_vide_mm += distance_mesuree_mm;
            }

            ESP_LOGI(TAG,"Distance mesurée init itération %d : %d mm - Distance n-1 mesurée %d mm - Différence : %d mm - distance_boite_vide_mm : %d mm", nb_samples_stables, distance_mesuree_mm, derniere_distance_mesuree_mm, difference_distance_mm, distance_boite_vide_mm);
            
            derniere_distance_mesuree_mm = distance_mesuree_mm;
            
            if (nb_samples_stables >= NB_SAMPLES_STABLES_INIT) {
                bInit = true;
                distance_boite_vide_mm /= nb_samples_stables;
                wakeup_period_minutes = (uint64_t)WAKEUP_PERIOD_MINUTES_NORMAL;
                ESP_LOGW(TAG,"Mesure stabilisée durant l'initialisation : distance_boite_vide_mm = %d mm",distance_boite_vide_mm);
            }
            
        }
        else
            ESP_LOGE(TAG, "Erreur lors de la mesure de distance durant l'initialisation");
    }

    /*---- Normal mode----*/
    else
    {
        ESP_LOGI(TAG,"Mode normal : distance_boite_vide_mm = %d mm",distance_boite_vide_mm);

        /*--- 3° measure distance with VL53L0X sensor ---*/
        if (vl53l0x_mesure_distance(&derniere_distance_mesuree_mm)) {
            
            ESP_LOGI(TAG, "Distance mesurée mode normal: %d mm", derniere_distance_mesuree_mm);

            if (detect_if_mail_to_send(distance_boite_vide_mm, derniere_distance_mesuree_mm, &courrier_deja_signale)) {
                mail_to_send = true;

                ESP_LOGW(TAG, "COURRIER DETECTE ! (Hauteur occupée : %d mm)", distance_boite_vide_mm - derniere_distance_mesuree_mm);
            }
        }
        else
            ESP_LOGE(TAG, "Erreur lors de la mesure de distance"); 

        /*--- 3.1° Forcing mail to be sent if the reboot counter reaches a certain value ---*/
        if(mail_to_send) {
            nb_reboot_without_mail_to_send = 0; // Reset the counter if a mail is sent
        } else {
            nb_reboot_without_mail_to_send++;
        }

        ESP_LOGI(TAG, "nb_reboot_without_mail_to_send: %d", nb_reboot_without_mail_to_send);

        if (nb_reboot_without_mail_to_send == NB_REBOOT_WITHOUT_MAIL) {
            ESP_LOGI(TAG, "nb_reboot_without_mail_to_send reached %d without sending mail, forcing mail to be sent", nb_reboot_without_mail_to_send);
            mail_to_send = true;
            nb_reboot_without_mail_to_send = 0; // Reset the counter after forcing a mail to be sent
        }

        /*-- */
        if(mail_to_send) {

            /*--- 4° Read Battery Voltage before wakeup wifi to avoid current pic ---*/
            battery_voltage = read_battery_voltage();
            ESP_LOGI(TAG,"Battery voltage: %.2f V",battery_voltage);

            /*--- 4°1 wifi connexion ---*/
            if(wifi_connect() == ESP_OK)
            {
            /*--- 4.2° The ESP32 must know the exact date and time to validate the SMTP Server SSL certificate ---*/
            init_and_wait_sntp();

            /*--- 4.3° Send an Email ---*/
            smtp_send_mail(battery_voltage, 
                           derniere_distance_mesuree_mm,
                           distance_boite_vide_mm,
                           courrier_deja_signale,
                           reboot_counter);

            ESP_LOGI(TAG,"Mail sent");

            }

        } else 
            ESP_LOGI(TAG, "No mail to send");
    }
    
    /*--- 5° Go to deep sleep ---*/
    ESP_LOGI(TAG,
             "Sleep %llu min ",
             wakeup_period_minutes);

    esp_sleep_enable_timer_wakeup(
        (uint64_t)wakeup_period_minutes *
        60ULL *
        1000000ULL);

    esp_deep_sleep_start();

}