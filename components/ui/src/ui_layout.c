#include "haunted/ui_layout.h"

haunted_ui_layout_t haunted_ui_layout_make(void)
{
    return (haunted_ui_layout_t){
        .safe = {8, 8, 224, 304},
        .hud = {16, 14, 208, 28},
        .luigi = {22, 126, 82, 124},
        .event = {132, 118, 88, 116},
        .prompt = {16, 270, 208, 34},
        .modal = {18, 62, 204, 224},
    };
}
