/** 
 * @file sntp_synchro.h
 * @author Alain Désandré
 * @date November 22th 2026
 * @brief SNTP synchronization header file
 */
#ifndef SNTP_SYNCHRO_H
#define SNTP_SYNCHRO_H

#define SNTP_RETRY_COUNT 15
#define SNTP_SERVER "pool.ntp.org"

void init_and_wait_sntp(void);

#endif