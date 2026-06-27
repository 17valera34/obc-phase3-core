#ifndef TASK_EPS_H
#define TASK_EPS_H

/**
 * @brief Electrical Power System (EPS) task.
 */
void task_eps(void);

/**
 * @brief Gets calculated battery voltage.
 * @return Voltage value in Volts.
 */
double eps_get_voltage(void);

#endif /* TASK_EPS_H */