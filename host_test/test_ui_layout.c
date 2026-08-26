#include "haunted/ui_layout.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

static bool inside(haunted_rect_t outer, haunted_rect_t inner)
{
    return inner.x >= outer.x && inner.y >= outer.y
        && inner.x + inner.w <= outer.x + outer.w
        && inner.y + inner.h <= outer.y + outer.h;
}

int main(void)
{
    const haunted_ui_layout_t layout = haunted_ui_layout_make();
    assert(layout.safe.x >= 8 && layout.safe.y >= 8);
    assert(layout.safe.x + layout.safe.w <= 232);
    assert(layout.safe.y + layout.safe.h <= 312);
    assert(inside(layout.safe, layout.hud));
    assert(inside(layout.safe, layout.luigi));
    assert(inside(layout.safe, layout.event));
    assert(inside(layout.safe, layout.prompt));
    assert(inside(layout.safe, layout.modal));
    assert(layout.luigi.x + layout.luigi.w < layout.event.x + 12);
    puts("ui layout tests passed");
    return 0;
}
