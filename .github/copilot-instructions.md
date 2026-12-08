# Projekt-instruktioner: ESP32 Analogt Barometer

## Arkitektur & Stack
- **Hardware:** ESP32, Bosch BME680 (I2C sensor), Toshiba TB6612FNG (Dual H-bridge), Bipolar stepmotor.
- **Framework:** ESP-IDF v5.x og FreeRTOS (C11).
- **Udviklingsmiljø:** VS Code med PlatformIO på Windows 11 (PowerShell). Projektet bygges med `pio run`.

## Kravspecifikation
- Læs altid `docs/project-specification.md`, før du ændrer projektets funktionalitet, domænelogik eller hardwareadfærd.
- Behandl krav som markeret **pending validation** eller **TBD** som uafklarede. Gæt ikke på værdier eller hardwareadfærd; spørg brugeren, eller undlad at implementere den afhængige funktionalitet, indtil kravet er afklaret.
- Når et bekræftet krav ændres, skal kravspecifikationen opdateres sammen med den relevante kode og dokumentation.

## Software-arkitektur (Streng HAL-separation)
- Projektet skal være skarpt opdelt i et **Applikationslag** (`main/`) og et **Hardware Abstraction Layer** (`components/hal_drivers/`). Navnet `hal` er reserveret af en intern ESP-IDF-komponent og må ikke bruges som komponentnavn.
- **Applikationslaget** (FreeRTOS tasks, barometer-logik, hPa-til-step beregning) må **ALDRIG** inkludere `driver/gpio.h`, `driver/i2c_master.h` eller kende til konkrete GPIO-numre.
- Al direkte hardware-kommunikation skal indkapsles i rene C-interfaces med tydelige header-filer:
  - `hal_bme680.h` / `.c` (udstiller kun `hal_bme680_init()` og `hal_bme680_read_pressure(float *hpa)`)
  - `hal_stepper.h` / `.c` udstiller `hal_stepper_init()`, `hal_stepper_step(int8_t direction)`, `hal_stepper_sleep()` og den godkendte bounded-move funktion `hal_stepper_move(int8_t direction, uint32_t steps, uint32_t *completed_steps)`. HAL ejer acceleration, deceleration og standby; applikationen ejer position og hPa-skalering. Commissioning bruger desuden en separat abort-callback-wrapper.
- Alle HAL-funktioner skal returnere `esp_err_t`.

## Embedded Kodestandard (Ufravigelig)
- ESP-IDF må allokere ressourcer til I2C-bus og -enhed under opstartsinitialisering; oprydning ved initialiseringsfejl er også tilladt. Efter opstart må applikation og HAL **aldrig** allokere eller frigøre dynamisk hukommelse.
- Brug faste typer fra `<stdint.h>` (`uint8_t`, `int32_t`, `float`).
- Brug `ESP_LOGI`, `ESP_LOGW` og `ESP_LOGE` til logning (aldrig `printf`).
- Kontrollér alle ESP-IDF driver-kald. For sensorfejl, som skal kunne håndteres, returnér `esp_err_t` og log fejlen i stedet for at bruge den aborterende `ESP_ERROR_CHECK(...)`. Brug `ESP_ERROR_CHECK(...)` til øvrige driver-kald.
- Brug **aldrig** blokerende `ets_delay_us` til lange pauser; brug `vTaskDelay(pdMS_TO_TICKS(...))`.

## Hardware Pin-Mapping (Kun til brug inde i HAL!)
- **I2C (BME680):** `SDA` = GPIO 21, `SCL` = GPIO 22 (I2C_NUM_0, 100 kHz).
- **TB6612FNG Motordriver:**
  - `AIN1` = GPIO 25, `AIN2` = GPIO 26
  - `BIN1` = GPIO 27, `BIN2` = GPIO 14
  - `STBY` = GPIO 32 (`1` = aktiv, `0` = standby/strømbesparelse)
- **Reserveret:** GPIO 33 = 3-pins header med 4,7 kΩ pull-up (fremtidig DS18B20 / 1-Wire); må ikke bruges til andet.

## Test & Kvalitet (Unit Testing)
- Al domænelogik i `main/` (hPa-til-step skalering, clamping og step-tælling) skal kunne kompileres og testes på host (Windows 11 PC med `gcc`) ved brug af **Unity** test-frameworket og mocks af `hal_bme680.h` og `hal_stepper.h`.
- Mål for test coverage på domænelogik: **> 85 % line & branch coverage** (inkl. boundary-værdier som `< 960 hPa`, `> 1040 hPa` og I2C-læsefejl).
