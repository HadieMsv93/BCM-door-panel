idf_component_register( SRCS "lin_doorPanel.c" "gateway_doorPanel.c" "can_doorPanel.c"
                        INCLUDE_DIRS "include"
                        PRIV_REQUIRES driver esp_driver_twai LIN
                    )