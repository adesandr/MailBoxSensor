/** 
 * @file smtp_client.c
 * @author Alain Désandré
 * @date November 22th 2026
 * @brief SMTP client implementation for sending emails via Orange's SMTP server
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_tls.h"
#include "esp_crt_bundle.h"
#include "mbedtls/base64.h"
#include "smtp_client.h"
#include "config_secrets.h"

static const char *TAG = "SMTP_ORANGE";

/** 
 * @brief Send a command to the SMTP server and read the response
 * @param tls The TLS connection handle
 * @param cmd The command to send
 * @param resp The buffer to store the response
 * @param resp_size The size of the response buffer
 * @return The number of bytes read, or -1 on error
 */
static int smtp_send_cmd(esp_tls_t *tls, const char *cmd, char *resp, size_t resp_size) {
    if (cmd != NULL) {
        ESP_LOGI(TAG, "C: %s", cmd);
        int written = esp_tls_conn_write(tls, cmd, strlen(cmd));
        if (written < 0) return -1;
    }

    memset(resp, 0, resp_size);
    int len = esp_tls_conn_read(tls, resp, resp_size - 1);
    if (len > 0) {
        ESP_LOGI(TAG, "S: %s", resp);
    }
    return len;
}

/** 
 * @brief Send an email via SMTP
 * @param battery_voltage The battery voltage
 * @param derniere_distance_mesuree_mm The last measured distance
 * @param distance_boite_vide_mm The distance when the box is empty
 * @param courrier_deja_signale Whether the mail has already been signed
 * @param reboot_counter The reboot counter
 */
void smtp_send_mail(float battery_voltage, uint16_t derniere_distance_mesuree_mm, uint16_t distance_boite_vide_mm, bool courrier_deja_signale, uint32_t reboot_counter) 
{
    char buf[128];
    char b64_buf[64];
    size_t b64_len = 0;

    // 1. TLS Configuration Using the ESP-IDF Certificate Bundle
    esp_tls_cfg_t cfg = {
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 10000,
    };

    esp_tls_t *tls = esp_tls_init();
    if (!tls) {
        ESP_LOGE(TAG, "Échec initialisation esp_tls");
    }
    else
        ESP_LOGI(TAG, "Initialisation esp_tls réussie");

    // 2. Direct SSL connection on port 465
    ESP_LOGI(TAG, "Connexion à %s:%d...", SMTP_SERVER, SMTP_PORT);
    if (esp_tls_conn_new_sync(SMTP_SERVER, strlen(SMTP_SERVER), SMTP_PORT, &cfg, tls) <= 0) {
        ESP_LOGE(TAG, "Échec connexion TLS (vérifiez l'heure SNTP et le Wi-Fi)");
        goto cleanup;
    }
    else
        ESP_LOGI(TAG, "Connexion TLS réussie");

    // Read banner 220 from the server
    smtp_send_cmd(tls, NULL, buf, sizeof(buf));

    // 3. Handshake EHLO
    smtp_send_cmd(tls, "EHLO esp32.local\r\n", buf, sizeof(buf));

    //AUTH LOGIN authentication (username and password in Base64)
    smtp_send_cmd(tls, "AUTH LOGIN\r\n", buf, sizeof(buf));

    mbedtls_base64_encode((unsigned char *)b64_buf, sizeof(b64_buf), &b64_len,
                          (const unsigned char *)SENDER_EMAIL, strlen(SENDER_EMAIL));
    snprintf(buf, sizeof(buf), "%s\r\n", b64_buf);
    smtp_send_cmd(tls, buf, buf, sizeof(buf));

    mbedtls_base64_encode((unsigned char *)b64_buf, sizeof(b64_buf), &b64_len,
                         (const unsigned char *)SENDER_PASS, strlen(SENDER_PASS));
    snprintf(buf, sizeof(buf), "%s\r\n", b64_buf);
    smtp_send_cmd(tls, buf, buf, sizeof(buf)); // Should return 235 Authentication successful
 
    // 5. Email body
    snprintf(buf, sizeof(buf), "MAIL FROM:<%s>\r\n", SENDER_EMAIL);
    smtp_send_cmd(tls, buf, buf, sizeof(buf));

    snprintf(buf, sizeof(buf), "RCPT TO:<%s>\r\n", RECIPIENT);
    smtp_send_cmd(tls, buf, buf, sizeof(buf));

    smtp_send_cmd(tls, "DATA\r\n", buf, sizeof(buf));

    // 6. Message headers and body (ended with \r\n.\r\n)
    static char email_body[400];
    snprintf(email_body, sizeof(email_body),
        "From: \"ESP32\" <" SENDER_EMAIL ">\r\n"
        "To: <" RECIPIENT ">\r\n"
        "Subject: Boite aux lettres Coumette - Etat\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "\r\n"
        "Etat de la boîte aux lettres :\r\n"
        "========================\r\n"
        " - Tension de la batterie : %.2f V\r\n"
        " - Dernière distance mesurée : %u mm\r\n"
        " - Distance boite vide : %u mm\r\n"
        " - Courrier présent : %s\r\n"
        " - Compteur de redémarrages : %u\r\n",
        battery_voltage,
        (unsigned int)derniere_distance_mesuree_mm,
        (unsigned int)distance_boite_vide_mm, 
        courrier_deja_signale ? "Oui" : "Non", 
        (unsigned int)reboot_counter);

    smtp_send_cmd(tls, email_body, buf, sizeof(buf));

    smtp_send_cmd(tls, "\r\n.\r\n", buf, sizeof(buf));

    // 7. Clean shutdown
    smtp_send_cmd(tls, "QUIT\r\n", buf, sizeof(buf));

cleanup:
    esp_tls_conn_destroy(tls);
}
