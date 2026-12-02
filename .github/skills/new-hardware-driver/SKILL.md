---
name: new-hardware-driver
description: Create an ESP-IDF HAL driver for a specified hardware component, following the project's embedded standards.
---

# New Hardware Driver

Create a complete HAL driver for the component specified by the user, such as
`hal_bme680` or `hal_stepper`. Ask for the component if it was not specified.

First inspect existing HAL drivers, project instructions, relevant skills,
datasheets and schematics. Follow the established public interfaces and avoid
duplicating existing drivers. If an existing driver would need to be replaced,
or hardware details needed for implementation are missing or unclear, ask the
user before proceeding.

## Generation Requirements

1. Create both the header file (`components/hal/include/<component>.h`) and
   source file (`components/hal/<component>.c`).
2. Keep the header file free of ESP-IDF hardware headers (`driver/gpio.h`,
   `driver/i2c_master.h`, etc.); use only `<stdint.h>`, `<stdbool.h>`, and
   `esp_err.h` so the application layer remains decoupled.
3. Add concise Doxygen comments (`@brief`, `@param`, `@return`) to all public
   functions in the header.
4. Use statically allocated state variables inside the source file (no
   `malloc`).
5. Use relevant datasheets in `docs/datasheets/` and schematics in
   `docs/schematics/` where available. Do not invent hardware details.
6. Create or update `components/hal/CMakeLists.txt` so the new files are
   registered in the ESP-IDF build system.
7. Run `pio run` and report the build result. Do not claim hardware behavior
   is verified without testing it on the device.
