#ifndef FDIR_H
#define FDIR_H

/**
 * @brief System reset cause enumeration.
 */
typedef enum
{
    RESET_UNKNOWN  = 0U,  /**< Undetermined or generic reset source */
    RESET_POWER_ON = 1U,  /**< Power-On Reset / Brown-Out Reset (POR/BOR) */
    RESET_FDIR     = 2U,  /**< Software reset triggered by FDIR logic */
    RESET_IWDG     = 3U   /**< Watchdog timeout reset (IWDG) */
} reset_system_t;

/**
 * @brief Evaluates and latches the MCU hardware reset source from the RCC CSR register.
 */
void reset_system_cause(void);

/**
 * @brief Retrieves the latched system reset cause.
 * @return reset_system_t Latched cause code.
 */
reset_system_t os_get_reset_cause(void);

#endif /* FDIR_H */