# CubeSat On-Board Computer - Phase 3

This is the flight software for a CubeSat satellite. 
In Phase 3, I focused on gathering real hardware telemetry, optimizing power consumption, and implementing end-to-end system monitoring.

## What I improved:

1. **Hardware Telemetry via ADC & DMA:**
   * Integrated background reading of the real power bus voltage (`DATA` output in the log), which updates via DMA with zero CPU overhead.
   * Optimized the power monitoring task (`task_eps`): data collection and profiler execution now take only 2164 cycles (down from 2949 cycles in Phase 2).

2. **Core Load Monitoring (CPU Load):**
   * Added a built-in algorithm for dynamic calculation of the total processor load (`CPU_LOAD`).
   * Due to shifting data pipelines to DMA channels and scheduler optimizations, the CPU load during telemetry loops drops practically to **0%**.

3. **End-to-End Reset & BKP Error Tracking:**
   * Exposed the `RESET` flag to the logger to track hot or cold system restart cycles.
   * Implemented an automatic hardware memory fault tracker (`BKP_ERR`) to monitor data integrity in the Backup Domain registers during core reboots.

4. **Task Schedule & Performance:**
   * Tasks are configured with deterministic periods:
     * `task_eps` (Power Monitor & ADC/DMA Telemetry): **100 ms** period

### Real-time DWT Profiling Log (Worst-Case Peak Load):

```text
RESET:1 | BKP_ERR:0 | CPU_LOAD: 0 | DATA:3.311 | WCET_EPS:2164
RESET:1 | BKP_ERR:0 | CPU_LOAD: 0 | DATA:3.307 | WCET_EPS:2164

Note: All execution time values (WCET_EPS) are in CPU clock cycles measured directly by the hardware DWT unit. At 72 MHz (STM32F103), processing the 3.3V power telemetry and checking error flags is executed instantly, showing a zero core load (CPU_LOAD: 0) and guaranteeing a massive performance margin for the on-board computer.