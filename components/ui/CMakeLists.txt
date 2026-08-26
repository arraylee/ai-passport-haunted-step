idf_component_register(
    SRCS "src/ui.c" "src/ui_layout.c" "src/ui_feedback.c" "src/haunted_font.c"
    INCLUDE_DIRS "include"
    REQUIRES game lvgl)
