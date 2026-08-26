idf_component_register(
    SRCS "src/app.c" "src/app_policy.c"
    INCLUDE_DIRS "include"
    REQUIRES core game platform ui esp_hw_support esp_timer)
