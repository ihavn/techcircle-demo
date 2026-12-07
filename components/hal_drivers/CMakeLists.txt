idf_component_register(SRCS "hal_bme680.c"
                            "hal_stepper.c"
                            "bme68x/bme68x.c"
                       INCLUDE_DIRS "include"
                       PRIV_INCLUDE_DIRS "bme68x"
                       PRIV_REQUIRES esp_driver_i2c esp_driver_gpio)
