#include "scene.h"
#include "splash_scene.h"
#include "title_scene.h"
#include "menu_scene.h"
#include "game_scene.h"

static Scene current_scene = SCENE_SPLASH;
static bool should_change_scene = FALSE;
static Scene next_scene = SCENE_SPLASH;

static void (*init_functions[SCENE_COUNT])(void) = {
    [SCENE_SPLASH] = splash_scene_init,
    [SCENE_TITLE] = title_scene_init,
    [SCENE_MENU] = menu_scene_init,
    [SCENE_GAME] = game_scene_init,
};

static void (*deinit_functions[SCENE_COUNT])(void) = {
    [SCENE_SPLASH] = splash_scene_deinit,
    [SCENE_TITLE] = title_scene_deinit,
    [SCENE_MENU] = menu_scene_deinit,
    [SCENE_GAME] = game_scene_deinit,
};

static void (*update_functions[SCENE_COUNT])(void) = {
    [SCENE_SPLASH] = splash_scene_update,
    [SCENE_TITLE] = title_scene_update,
    [SCENE_MENU] = menu_scene_update,
    [SCENE_GAME] = game_scene_update,
};

static void (*draw_functions[SCENE_COUNT])(void) = {
    [SCENE_SPLASH] = splash_scene_draw,
    [SCENE_TITLE] = title_scene_draw,
    [SCENE_MENU] = menu_scene_draw,
    [SCENE_GAME] = game_scene_draw,
};

static void scene_change_internal(Scene scene)
{
    if (deinit_functions[current_scene])
        deinit_functions[current_scene]();

    current_scene = scene;

    if (init_functions[current_scene])
        init_functions[current_scene]();
}

void scene_init(Scene initial_scene)
{
    current_scene = initial_scene;
    should_change_scene = FALSE;

    if (init_functions[current_scene])
        init_functions[current_scene]();
}

void scene_update(void)
{
    if (update_functions[current_scene])
        update_functions[current_scene]();

    if (should_change_scene)
    {
        should_change_scene = FALSE;
        scene_change_internal(next_scene);
    }
}

void scene_draw(void)
{
    if (draw_functions[current_scene])
        draw_functions[current_scene]();
}

void scene_change(Scene new_scene)
{
    // Applied after the current update finishes
    should_change_scene = TRUE;
    next_scene = new_scene;
}
