# MailBoxSensor

This project is designed to survey a letterbox - the basic algorithm is as follows : wake up the ESP32 from deep sleep each 24h, connect to Wi-Fi, synchronize time using SNTP, and send an email via SMTP if a postmail is detected. A mail is also sent each N reboot,
if no mail has been sent previously to check if the ESP32 is still alive. 

The ESP32 is powered by a 2900 mAh battery and is designed to operate for several months without recharging.

For Initializing the system, the ESP32 wakes up more frequently to measure the distance and determine the empty letterbox distance.

The ESP32 uses the VL53L0X sensor to measure the distance, with a mediane filter to stabilize the readings.
 
If you not use a **Lolin wemos D32 board**, and if you want measure the battery voltage, you must use a voltage divider circuit
to reduce the battery voltage to a level that can be read by the ESP32 ADC pin (two resistors in series, for example 100k and 100k,
to divide the voltage by 2).

The code is compiled using the ESP-IDF v6.1 environment
 
Components : 

* Lolin wemos ESP32 D32 (with an MDE6211 regulator with a low deep sleep current between 30 µA and 50 µA)
* Module VL53L0X with XSHUT pin connected to GPIO 4
* Batterie NCR18650PF 2900 mAh
* smtp.orange.fr:465 (use your own smtp provider)
* Measuring Battery Voltage with a Voltage Divider Circuit 100k/100k (included into Lolin ESP32 D32 model
* pkolt/vL530LX library for VL53L0X sensor
