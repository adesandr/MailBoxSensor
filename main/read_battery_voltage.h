/**
 * @file read_battery_voltage.h
 * @author Alain Désandré
 * @date Novembre 29th 2026
 * @brief LOLI 32D Specific GPIO 35 is wired to a Voltage Divider Circuit 100k/100k and 
 *        in input to ADC_UNIT_1, ADC_CHANNEL_7
 *  
 */
#ifndef READ_BATTERY_VOLTAGE_H
#define READ_BATTERY_VOLTAGE_H

#define VBAT_ADC_UNIT     ADC_UNIT_1
#define VBAT_ADC_CHANNEL  ADC_CHANNEL_7
#define VBAT_ADC_ATTEN    ADC_ATTEN_DB_12

float read_battery_voltage(void);

#endif // READ_BATTERY_VOLTAGE_H