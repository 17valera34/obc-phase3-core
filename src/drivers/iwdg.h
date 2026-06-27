#ifndef IWDG_H
#define IWDG_H

/**
 * @brief Initializes Independent Watchdog (IWDG) with a ~300ms timeout.
 */
void iwdg_init(void);

/**
 * @brief Refreshes IWDG counter to prevent system reset.
 */
void iwdg_kick(void);

#endif /* IWDG_H */