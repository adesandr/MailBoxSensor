/**
 * @file    smtp_client.h
 * @author  Alain Désandré
 * @date    November 22th 2026
 * @brief   smtp_clien.c header file
 * 
 */
#ifndef SMTP_CLIENT_H
#define SMTP_CLIENT_H

void smtp_send_mail(float battery_voltage,uint16_t derniere_distance_mesuree_mm, uint16_t distance_boite_vide_mm, bool courrier_deja_signale, uint32_t reboot_counter);

#endif