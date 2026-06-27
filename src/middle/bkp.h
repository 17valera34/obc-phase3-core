#ifndef BKP_H
#define BKP_H

#define BKP_HSE_FAIL     0xDEADU
#define BKP_MAGIC_NUMBER 0xA5A5U

/**
 * @brief Initializes the Backup Domain interface.
 */
void bkp_init(void);

#endif /* BKP_H */