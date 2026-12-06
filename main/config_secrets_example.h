/**
 * @file config_secrets_example.h
 * @author Alain Désandré
 * @date November 22th 2026
 * @brief configuration file for the MailBoxSensor project
 *        Caution : Depending your provider (orange for example) the primary password for your Orange account is being rejected by the SMTP server. 
 *        Go to your Orange Customer Portal > Personal Information > Login and Security 
 *        > Password for Third-Party Email Software and Apps to generate this key.
 * 
 * @details This file is given for example. You need to fill it with your proper vlaues and to rename it in config_secrets.h 
 * 
 */
#ifndef CONFIG_SECRETS_H
#define CONFIG_SECRETS_H

#define WIFI_SSID      <Your WIFI SSID>
#define WIFI_PASSWORD  <Your WIFI_PASSWORD>

#define SMTP_SERVER    <YOUR SMTP URL SERVER>
#define SMTP_PORT      <YOUR SSL PORT SERVER - GENERALY 465>

#define SMTP_LOGIN     <YOUR SMTP LOGIN>
#define SMTP_PASSWORD  <YOUR SMTP PASSWORD>

#define SENDER_EMAIL  <YOUR SENDER ADRESS>
#define SENDER_PASS   <YOUR SPECIFIQUE SENDER PASSWORD>     // See above for details on generating this key
#define RECIPIENT     <YOUR RECIPIENT ADRESS>

#define WAKEUP_PERIOD_MINUTES_INIT 1                        // 1 minute recommended during Init Phase
#define WAKEUP_PERIOD_MINUTES_NORMAL 1440                   // 1440 minutes = 1 day recommended during Normal Phase to reduce consumption   
#define NB_REBOOT_WITHOUT_MAIL 10                           // each 10 day, a mail is sent to check if the ESP32 is still alive. This is to avoid the case where the ESP32 is stuck in a loop and does not send any mail.   

#endif