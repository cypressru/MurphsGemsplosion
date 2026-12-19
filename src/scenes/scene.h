#ifndef GEMSPLOSION_SCENE_H
#define GEMSPLOSION_SCENE_H

#include <genesis.h>

typedef enum
{
    SCENE_SPLASH,
    SCENE_TITLE,
    SCENE_MENU,
    SCENE_GAME,
    SCENE_COUNT
} Scene;

void scene_init(Scene initial_scene);
void scene_update(void);
void scene_draw(void);
void scene_change(Scene new_scene);
#endif // GEMSPLOSION_SCENE_H
