/*
 * Snowy - main loop.
 *
 * Every frame: wait for the 60 Hz vertical sync, read the keyboard, then walk through the list of
 * entities in order, letting each one update its own state and draw itself. main() neither knows
 * nor cares what the entities are or what they are doing; see entity.h.
 */
#include "config.h"
#include "level.h"
#include "gfx.h"
#include "gfx_data.h"
#include "input.h"
#include "entity.h"
#include "snowy.h"
#if DEMO_PATROL
#include "patrol.h"
#endif

#define MAX_ENTITIES 8

static Snowy snowy;
#if DEMO_PATROL
static Patrol patrol;
#endif

static Entity *entities[MAX_ENTITIES];   /* processed in this order every frame */
static unsigned char entity_count;

int main(void)
{
    unsigned char i;
    Entity *e;

    gfx_init(game_palette);

    /* The background: the floor and the platforms from the level map. Drawn once here; after that,
       sprite_draw() repaints parts of it on demand when something walks in front of it. */
    level_draw();

    /* Create the entities and put them in the list. Snowy goes first. */
    snowy_init(&snowy);
    entities[entity_count++] = &snowy.base;
#if DEMO_PATROL
    patrol_init(&patrol, 16);
    entities[entity_count++] = &patrol.base;
#endif

    for (;;) {
        gfx_wait_vsync();
        input_update();

        for (i = 0; i < entity_count; ++i) {
            e = entities[i];
            e->update(e);
            e->draw(e);
        }
    }
    return 0;
}
