#include "game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void poll_events(Game *game) {
    SDL_Event event;
    reset_edge_input(game);
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            game->running = 0;
        } else if (event.type == SDL_KEYDOWN && !event.key.repeat) {
            handle_key(game, event.key.keysym.sym, 1);
        } else if (event.type == SDL_KEYUP) {
            handle_key(game, event.key.keysym.sym, 0);
        } else if (event.type == SDL_MOUSEMOTION) {
            game->input.mouse_x = event.motion.x;
            game->input.mouse_y = event.motion.y;
        } else if (event.type == SDL_MOUSEBUTTONDOWN) {
            game->input.mouse_x = event.button.x;
            game->input.mouse_y = event.button.y;
            if (event.button.button == SDL_BUTTON_LEFT) {
                game->input.mouse_left_down = 1;
                game->input.mouse_left_pressed = 1;
            }
        } else if (event.type == SDL_MOUSEBUTTONUP) {
            game->input.mouse_x = event.button.x;
            game->input.mouse_y = event.button.y;
            if (event.button.button == SDL_BUTTON_LEFT) {
                game->input.mouse_left_down = 0;
            }
        }
    }
}

static void print_usage(const char *exe) {
    printf("Usage: %s [--smoke-test]\n", exe);
}

int main(int argc, char **argv) {
    SDL_Window *window;
    SDL_Renderer *renderer;
    Game game;
    Uint32 previous_ticks;
    float accumulator = 0.0f;
    int smoke_test = 0;
    int i;

    srand((unsigned int) time(NULL));

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--smoke-test") == 0) {
            smoke_test = 1;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Unknown argument: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if (smoke_test) {
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    } else {
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    window = SDL_CreateWindow("Retro Tank Battle (C / SDL2)",
                              SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED,
                              WINDOW_W,
                              WINDOW_H,
                              SDL_WINDOW_ALLOW_HIGHDPI | (smoke_test ? SDL_WINDOW_HIDDEN : 0));
    if (window == NULL) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    renderer = SDL_CreateRenderer(window,
                                  -1,
                                  smoke_test ? SDL_RENDERER_SOFTWARE : (SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC));
    if (renderer == NULL) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_RenderSetLogicalSize(renderer, LOGICAL_W, LOGICAL_H);
    SDL_RenderSetIntegerScale(renderer, SDL_TRUE);
    SDL_ShowCursor(smoke_test ? SDL_DISABLE : SDL_ENABLE);

    init_game(&game, window, renderer, smoke_test);
    if (smoke_test) {
        start_campaign(&game, 0);
    }

    previous_ticks = SDL_GetTicks();
    while (game.running) {
        Uint32 current_ticks = SDL_GetTicks();
        float frame_time = (current_ticks - previous_ticks) / 1000.0f;
        int stage_count = get_stage_count();

        if (frame_time > 0.05f) {
            frame_time = 0.05f;
        }
        previous_ticks = current_ticks;
        accumulator += frame_time;

        poll_events(&game);

        if (game.scene == SCENE_TITLE) {
            if (game.input.menu_prev_pressed) {
                game.selected_stage = (game.selected_stage + stage_count - 1) % stage_count;
            }
            if (game.input.menu_next_pressed) {
                game.selected_stage = (game.selected_stage + 1) % stage_count;
            }
            if (stage_is_custom(game.selected_stage) && game.input.editor_pressed) {
                game.scene = SCENE_EDITOR;
            }
        }

        if (game.input.enter_pressed) {
            if (game.scene == SCENE_TITLE) {
                start_campaign(&game, game.selected_stage);
            } else if (game.scene == SCENE_EDITOR) {
                start_campaign(&game, get_custom_stage_index());
            } else if (game.scene == SCENE_GAME_OVER || game.scene == SCENE_WIN) {
                return_to_title(&game);
            }
        }
        if (game.input.pause_pressed && game.scene == SCENE_PLAYING) {
            game.paused = !game.paused;
        }

        while (accumulator >= FIXED_DT) {
            update_game(&game, FIXED_DT);
            accumulator -= FIXED_DT;
            if (smoke_test) {
                game.smoke_time += FIXED_DT;
                if (game.smoke_time >= 8.0f) {
                    printf("SMOKE TEST PASS\n");
                    game.running = 0;
                    break;
                }
            }
        }

        render_game(&game);
        SDL_Delay(1);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
