/** 
 * @file sntp_synchro.c
 * @author Alain Désandré
 * @date November 22th 2026
 * @brief SNTP synchronization implementation
 */
#include <time.h>
#include <sys/time.h>
#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "esp_sntp.h"
#include "sntp_synchro.h"  

static const char *TAG_NTP = "SNTP";

void init_and_wait_sntp(void) {
    ESP_LOGI(TAG_NTP, "Initialisation de SNTP...");

    // 1. Configuration with the French NTP server (or pool.ntp.org)
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG(SNTP_SERVER);
    esp_netif_sntp_init(&config);

    // 2. Blocking wait for synchronization (15-second timeout)
    int retry = 0;
    while (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(1000)) == ESP_ERR_TIMEOUT && ++retry < SNTP_RETRY_COUNT) {
        ESP_LOGI(TAG_NTP, "En attente de l'heure système... (%d/%d)", retry, SNTP_RETRY_COUNT);
    }

    if (retry >= SNTP_RETRY_COUNT) {
        ESP_LOGE(TAG_NTP, "Échec de la synchronisation NTP !");
        return;
    }

    // 3. Set the time zone (Mainland France: CET/CEST)
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
    tzset();

    // 4. Checking the logs
    time_t now;
    struct tm timeinfo;
    char strftime_buf[64];

    time(&now);
    localtime_r(&now, &timeinfo);
    strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
    ESP_LOGI(TAG_NTP, "Heure actuelle synchronisée : %s", strftime_buf);
}