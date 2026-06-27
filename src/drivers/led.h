#ifndef LED_H
#define LED_H

/**
 * @brief Initializes GPIOC Pins 13, 14, and 15 as Push-Pull Outputs.
 */
void led_init(void);

void led_c13_on(void);
void led_c13_off(void);
void led_c13_toggle(void);

void led_c14_on(void);
void led_c14_off(void);
void led_c14_toggle(void);

void led_c15_on(void);
void led_c15_off(void);
void led_c15_toggle(void);

#endif /* LED_H */