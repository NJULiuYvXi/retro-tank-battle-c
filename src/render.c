#include "game.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    char ch;
    unsigned char rows[7];
} Glyph;

typedef struct {
    SDL_Color backdrop;
    SDL_Color panel;
    SDL_Color panel_alt;
    SDL_Color floor;
    SDL_Color floor_line;
    SDL_Color text;
    SDL_Color muted;
    SDL_Color accent;
    SDL_Color accent_alt;
    SDL_Color border;
    SDL_Color title_a;
    SDL_Color title_b;
} ThemePalette;

static const Glyph GLYPHS[] = {
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x01, 0x01, 0x01, 0x01, 0x11, 0x11, 0x0E}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1E, 0x01, 0x01, 0x06, 0x01, 0x01, 0x1E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x10, 0x1E, 0x01, 0x01, 0x1E}},
    {'6', {0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E}},
    {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {':', {0x00, 0x04, 0x00, 0x00, 0x04, 0x00, 0x00}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04}},
    {'/', {0x01, 0x02, 0x04, 0x08, 0x10, 0x00, 0x00}},
    {'*', {0x00, 0x0A, 0x04, 0x1F, 0x04, 0x0A, 0x00}},
};

static SDL_Color rgb(unsigned char r, unsigned char g, unsigned char b) {
    SDL_Color color = {r, g, b, 255};
    return color;
}

static ThemePalette get_theme_palette_by_id(BackgroundTheme theme) {
    ThemePalette palette;

    if (theme == THEME_BLUE) {
        palette.backdrop = rgb(14, 37, 68);
        palette.panel = rgb(27, 58, 94);
        palette.panel_alt = rgb(41, 78, 122);
        palette.floor = rgb(53, 95, 145);
        palette.floor_line = rgb(103, 160, 219);
        palette.text = rgb(240, 247, 255);
        palette.muted = rgb(192, 221, 246);
        palette.accent = rgb(137, 229, 255);
        palette.accent_alt = rgb(255, 229, 138);
        palette.border = rgb(169, 212, 255);
        palette.title_a = rgb(176, 227, 255);
        palette.title_b = rgb(110, 177, 255);
        return palette;
    }

    if (theme == THEME_WHITE) {
        palette.backdrop = rgb(236, 239, 243);
        palette.panel = rgb(248, 250, 252);
        palette.panel_alt = rgb(222, 228, 236);
        palette.floor = rgb(214, 221, 230);
        palette.floor_line = rgb(246, 248, 250);
        palette.text = rgb(42, 50, 63);
        palette.muted = rgb(94, 103, 120);
        palette.accent = rgb(63, 126, 214);
        palette.accent_alt = rgb(216, 166, 47);
        palette.border = rgb(132, 144, 166);
        palette.title_a = rgb(63, 126, 214);
        palette.title_b = rgb(75, 166, 145);
        return palette;
    }

    palette.backdrop = rgb(23, 25, 29);
    palette.panel = rgb(32, 35, 40);
    palette.panel_alt = rgb(41, 45, 50);
    palette.floor = rgb(41, 45, 50);
    palette.floor_line = rgb(48, 52, 58);
    palette.text = rgb(235, 235, 235);
    palette.muted = rgb(180, 188, 196);
    palette.accent = rgb(89, 232, 255);
    palette.accent_alt = rgb(255, 226, 87);
    palette.border = rgb(184, 188, 193);
    palette.title_a = rgb(236, 204, 94);
    palette.title_b = rgb(255, 114, 80);
    return palette;
}

static ThemePalette get_theme_palette(const Game *game) {
    return get_theme_palette_by_id(game->background_theme);
}

static const char *theme_name(BackgroundTheme theme) {
    if (theme == THEME_BLUE) {
        return "BLUE";
    }
    if (theme == THEME_WHITE) {
        return "WHITE";
    }
    return "CLASSIC";
}

static int point_in_rect_i(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

static int title_stage_button_x(int index) {
    return TITLE_STAGE_X + index * (TITLE_STAGE_W + TITLE_STAGE_GAP);
}

static int settings_card_y(int theme_index) {
    return SETTINGS_CARD_Y + theme_index * (SETTINGS_CARD_H + SETTINGS_CARD_GAP);
}

static void set_color(SDL_Renderer *renderer, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

static void fill_rect(SDL_Renderer *renderer, int x, int y, int w, int h, SDL_Color color) {
    SDL_Rect rect = {x, y, w, h};
    set_color(renderer, color);
    SDL_RenderFillRect(renderer, &rect);
}

static void draw_rect(SDL_Renderer *renderer, int x, int y, int w, int h, SDL_Color color) {
    SDL_Rect rect = {x, y, w, h};
    set_color(renderer, color);
    SDL_RenderDrawRect(renderer, &rect);
}

static TileType tile_from_stage_char(char ch) {
    if (ch == 'B') {
        return TILE_BRICK;
    }
    if (ch == 'S') {
        return TILE_STEEL;
    }
    if (ch == 'W') {
        return TILE_WATER;
    }
    if (ch == 'G') {
        return TILE_GRASS;
    }
    return TILE_EMPTY;
}

static const Glyph *find_glyph(char ch) {
    size_t i;
    char upper = (char) toupper((unsigned char) ch);
    if (upper == ' ') {
        return NULL;
    }
    for (i = 0; i < sizeof(GLYPHS) / sizeof(GLYPHS[0]); ++i) {
        if (GLYPHS[i].ch == upper) {
            return &GLYPHS[i];
        }
    }
    return NULL;
}

static int text_width(const char *text, int scale) {
    int width = 0;
    int line = 0;
    const char *p = text;
    while (*p) {
        if (*p == '\n') {
            if (line > width) {
                width = line;
            }
            line = 0;
        } else {
            line += 6 * scale;
        }
        ++p;
    }
    if (line > width) {
        width = line;
    }
    return width > 0 ? width - scale : 0;
}

static void draw_text(SDL_Renderer *renderer, int x, int y, int scale, SDL_Color color, const char *text) {
    int cursor_x = x;
    int cursor_y = y;
    const char *p = text;
    while (*p) {
        const Glyph *glyph;
        int row;
        if (*p == '\n') {
            cursor_x = x;
            cursor_y += 8 * scale;
            ++p;
            continue;
        }
        glyph = find_glyph(*p);
        if (glyph != NULL) {
            for (row = 0; row < 7; ++row) {
                int col;
                for (col = 0; col < 5; ++col) {
                    if (glyph->rows[row] & (1 << (4 - col))) {
                        fill_rect(renderer,
                                  cursor_x + col * scale,
                                  cursor_y + row * scale,
                                  scale,
                                  scale,
                                  color);
                    }
                }
            }
        }
        cursor_x += 6 * scale;
        ++p;
    }
}

static void draw_text_shadow(SDL_Renderer *renderer, int x, int y, int scale, SDL_Color color, const char *text) {
    draw_text(renderer, x + scale, y + scale, scale, rgb(20, 20, 20), text);
    draw_text(renderer, x, y, scale, color, text);
}

static void draw_text_centered(SDL_Renderer *renderer, int center_x, int y, int scale, SDL_Color color, const char *text) {
    int width = text_width(text, scale);
    draw_text_shadow(renderer, center_x - width / 2, y, scale, color, text);
}

static void draw_floor(const ThemePalette *palette, SDL_Renderer *renderer, int x, int y, int w, int h) {
    int py;
    fill_rect(renderer, x, y, w, h, palette->floor);
    for (py = y; py < y + h; py += 8) {
        fill_rect(renderer, x, py, w, 1, palette->floor_line);
    }
}

static void draw_brick(SDL_Renderer *renderer, int x, int y) {
    fill_rect(renderer, x, y, TILE_SIZE, TILE_SIZE, rgb(120, 42, 30));
    fill_rect(renderer, x + 1, y + 3, TILE_SIZE - 2, 3, rgb(166, 83, 60));
    fill_rect(renderer, x + 1, y + 10, TILE_SIZE - 2, 3, rgb(166, 83, 60));
    fill_rect(renderer, x + 7, y + 1, 2, 6, rgb(120, 42, 30));
    fill_rect(renderer, x + 4, y + 8, 2, 7, rgb(120, 42, 30));
    fill_rect(renderer, x + 11, y + 8, 2, 7, rgb(120, 42, 30));
}

static void draw_steel(SDL_Renderer *renderer, int x, int y) {
    fill_rect(renderer, x, y, TILE_SIZE, TILE_SIZE, rgb(107, 112, 124));
    fill_rect(renderer, x + 2, y + 2, TILE_SIZE - 4, TILE_SIZE - 4, rgb(154, 160, 172));
    fill_rect(renderer, x + 3, y + 7, TILE_SIZE - 6, 2, rgb(107, 112, 124));
    fill_rect(renderer, x + 7, y + 3, 2, TILE_SIZE - 6, rgb(107, 112, 124));
    fill_rect(renderer, x + 3, y + 3, 2, 2, rgb(66, 71, 80));
    fill_rect(renderer, x + 11, y + 3, 2, 2, rgb(66, 71, 80));
    fill_rect(renderer, x + 3, y + 11, 2, 2, rgb(66, 71, 80));
    fill_rect(renderer, x + 11, y + 11, 2, 2, rgb(66, 71, 80));
}

static void draw_water(Game *game, SDL_Renderer *renderer, int x, int y) {
    int wave = ((int) (game->global_time * 10.0f) % 4);
    fill_rect(renderer, x, y, TILE_SIZE, TILE_SIZE, rgb(30, 93, 166));
    fill_rect(renderer, x, y + wave, TILE_SIZE, 2, rgb(95, 182, 255));
    fill_rect(renderer, x, y + 6 + wave, TILE_SIZE, 2, rgb(95, 182, 255));
    fill_rect(renderer, x, y + 12 + wave, TILE_SIZE, 2, rgb(60, 135, 220));
}

static void draw_grass_overlay(SDL_Renderer *renderer, int x, int y) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    fill_rect(renderer, x, y, TILE_SIZE, TILE_SIZE, (SDL_Color) {58, 134, 76, 160});
    fill_rect(renderer, x + 2, y + 3, 2, 8, (SDL_Color) {119, 199, 112, 210});
    fill_rect(renderer, x + 6, y + 1, 2, 10, (SDL_Color) {119, 199, 112, 210});
    fill_rect(renderer, x + 10, y + 5, 2, 8, (SDL_Color) {119, 199, 112, 210});
    fill_rect(renderer, x + 13, y + 2, 1, 9, (SDL_Color) {82, 170, 88, 210});
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

static void draw_base(SDL_Renderer *renderer, int alive) {
    int x = BOARD_X + 6 * TILE_SIZE;
    int y = BOARD_Y + 12 * TILE_SIZE;
    fill_rect(renderer, x, y, TILE_SIZE, TILE_SIZE, alive ? rgb(74, 42, 26) : rgb(54, 22, 22));
    if (alive) {
        fill_rect(renderer, x + 5, y + 4, 6, 7, rgb(238, 191, 69));
        fill_rect(renderer, x + 3, y + 7, 10, 4, rgb(238, 191, 69));
        fill_rect(renderer, x + 4, y + 11, 8, 2, rgb(238, 191, 69));
        fill_rect(renderer, x + 6, y + 5, 4, 6, rgb(92, 58, 18));
    } else {
        fill_rect(renderer, x + 2, y + 5, 12, 3, rgb(174, 76, 59));
        fill_rect(renderer, x + 5, y + 2, 4, 12, rgb(174, 76, 59));
    }
    draw_rect(renderer, x, y, TILE_SIZE, TILE_SIZE, rgb(20, 20, 20));
}

static SDL_Color enemy_color(const Tank *tank) {
    if (tank->kind == ENEMY_ARMOR) {
        return rgb(133, 141, 154);
    }
    if (tank->kind == ENEMY_FAST) {
        return rgb(189, 91, 63);
    }
    return rgb(154, 168, 89);
}

static void draw_tank(SDL_Renderer *renderer, const Tank *tank) {
    int x = (int) lroundf(tank->x - tank->size * 0.5f);
    int y = (int) lroundf(tank->y - tank->size * 0.5f);
    int size = (int) lroundf(tank->size);
    SDL_Color body = tank->is_player ? rgb(236, 204, 94) : enemy_color(tank);
    SDL_Color treads = rgb(47, 50, 51);
    SDL_Color barrel = rgb(29, 32, 36);
    SDL_Color turret = tank->is_player ? rgb(255, 238, 160) : rgb(232, 232, 232);

    if (tank->spawn_flash > 0.0f && ((int) (tank->spawn_flash * 12.0f) % 2 == 0)) {
        body = rgb(255, 255, 255);
        turret = rgb(255, 255, 255);
    }

    fill_rect(renderer, x + 1, y + 1, size - 2, size - 2, body);
    if (tank->dir == DIR_UP || tank->dir == DIR_DOWN) {
        fill_rect(renderer, x, y, 2, size, treads);
        fill_rect(renderer, x + size - 2, y, 2, size, treads);
        fill_rect(renderer, x + 4, y + 3, size - 8, size - 6, turret);
        if (tank->dir == DIR_UP) {
            fill_rect(renderer, x + size / 2 - 1, y - 4, 2, 6, barrel);
        } else {
            fill_rect(renderer, x + size / 2 - 1, y + size - 2, 2, 6, barrel);
        }
    } else {
        fill_rect(renderer, x, y, size, 2, treads);
        fill_rect(renderer, x, y + size - 2, size, 2, treads);
        fill_rect(renderer, x + 3, y + 4, size - 6, size - 8, turret);
        if (tank->dir == DIR_LEFT) {
            fill_rect(renderer, x - 4, y + size / 2 - 1, 6, 2, barrel);
        } else {
            fill_rect(renderer, x + size - 2, y + size / 2 - 1, 6, 2, barrel);
        }
    }

    fill_rect(renderer, x + size / 2 - 1, y + size / 2 - 1, 3, 3, rgb(41, 43, 47));
    if (!tank->is_player && tank->kind == ENEMY_ARMOR && tank->hp > 1) {
        fill_rect(renderer, x + 2, y + 2, size - 4, 2, rgb(240, 240, 240));
    }
    if (!tank->is_player && tank->drop_powerup && ((int) (SDL_GetTicks() / 120U) % 2 == 0)) {
        fill_rect(renderer, x + size - 4, y + 2, 2, 2, rgb(255, 68, 68));
    }
    if (tank->invul_timer > 0.0f && ((int) (tank->invul_timer * 12.0f) % 2 == 0)) {
        draw_rect(renderer, x - 2, y - 2, size + 4, size + 4, rgb(89, 232, 255));
    }
}

static void draw_bullet(SDL_Renderer *renderer, const Bullet *bullet) {
    SDL_Color color = bullet->owner == BULLET_PLAYER ? rgb(255, 247, 212) : rgb(255, 111, 76);
    fill_rect(renderer,
              (int) lroundf(bullet->x - BULLET_SIZE * 0.5f),
              (int) lroundf(bullet->y - BULLET_SIZE * 0.5f),
              (int) BULLET_SIZE,
              (int) BULLET_SIZE,
              color);
}

static void draw_explosions(SDL_Renderer *renderer, const Game *game) {
    int i;
    for (i = 0; i < MAX_EXPLOSIONS; ++i) {
        const Explosion *explosion = &game->explosions[i];
        float t;
        int radius;
        int cx;
        int cy;
        if (!explosion->alive) {
            continue;
        }
        t = 1.0f - explosion->timer / explosion->max_timer;
        radius = (int) lroundf((explosion->big ? 12.0f : 6.0f) * t + 2.0f);
        cx = (int) lroundf(explosion->x);
        cy = (int) lroundf(explosion->y);
        fill_rect(renderer, cx - radius, cy - 1, radius * 2, 2, rgb(255, 208, 89));
        fill_rect(renderer, cx - 1, cy - radius, 2, radius * 2, rgb(255, 136, 64));
        fill_rect(renderer, cx - radius / 2, cy - radius / 2, radius, radius, rgb(255, 241, 160));
    }
}

static void draw_powerups(SDL_Renderer *renderer, const Game *game) {
    int i;
    for (i = 0; i < MAX_POWERUPS; ++i) {
        const Powerup *powerup = &game->powerups[i];
        char icon[2] = {'S', '\0'};
        SDL_Color frame = rgb(255, 255, 255);
        if (!powerup->alive) {
            continue;
        }
        if (powerup->type == POWER_BOMB) {
            icon[0] = 'B';
            frame = rgb(255, 100, 80);
        } else if (powerup->type == POWER_STAR) {
            icon[0] = '*';
            frame = rgb(255, 226, 87);
        } else {
            frame = rgb(89, 232, 255);
        }
        fill_rect(renderer, (int) powerup->x - 6, (int) powerup->y - 6, 12, 12, rgb(30, 33, 38));
        draw_rect(renderer, (int) powerup->x - 6, (int) powerup->y - 6, 12, 12, frame);
        draw_text(renderer, (int) powerup->x - 3, (int) powerup->y - 4, 1, frame, icon);
    }
}

static void draw_remaining_enemies(SDL_Renderer *renderer, const Game *game) {
    int remaining = game->total_enemies - game->enemies_destroyed;
    int i;
    int cols = 2;
    int icon_x = HUD_X;
    int icon_y = 94;
    for (i = 0; i < remaining; ++i) {
        int x = icon_x + (i % cols) * 12;
        int y = icon_y + (i / cols) * 10;
        fill_rect(renderer, x + 1, y + 1, 8, 6, rgb(158, 165, 174));
        fill_rect(renderer, x + 4, y - 1, 2, 4, rgb(55, 60, 64));
        fill_rect(renderer, x, y + 2, 2, 6, rgb(39, 43, 46));
        fill_rect(renderer, x + 8, y + 2, 2, 6, rgb(39, 43, 46));
    }
}

static void render_board(Game *game) {
    int row;
    int col;
    SDL_Renderer *renderer = game->renderer;
    ThemePalette palette = get_theme_palette(game);
    draw_floor(&palette, renderer, BOARD_X, BOARD_Y, BOARD_W, BOARD_H);
    for (row = 0; row < MAP_H; ++row) {
        for (col = 0; col < MAP_W; ++col) {
            int x = BOARD_X + col * TILE_SIZE;
            int y = BOARD_Y + row * TILE_SIZE;
            TileType tile = game->map[row][col];
            if (tile == TILE_BRICK) {
                draw_brick(renderer, x, y);
            } else if (tile == TILE_STEEL) {
                draw_steel(renderer, x, y);
            } else if (tile == TILE_WATER) {
                draw_water(game, renderer, x, y);
            }
        }
    }
    draw_base(renderer, game->base_alive);
    for (col = 0; col < MAX_BULLETS; ++col) {
        if (game->bullets[col].alive) {
            draw_bullet(renderer, &game->bullets[col]);
        }
    }
    if (game->player.alive) {
        draw_tank(renderer, &game->player);
    }
    for (col = 0; col < MAX_ENEMIES; ++col) {
        if (game->enemies[col].alive) {
            draw_tank(renderer, &game->enemies[col]);
        }
    }
    draw_powerups(renderer, game);
    for (row = 0; row < MAP_H; ++row) {
        for (col = 0; col < MAP_W; ++col) {
            if (game->map[row][col] == TILE_GRASS) {
                draw_grass_overlay(renderer, BOARD_X + col * TILE_SIZE, BOARD_Y + row * TILE_SIZE);
            }
        }
    }
    draw_explosions(renderer, game);
    draw_rect(renderer, BOARD_X - 2, BOARD_Y - 2, BOARD_W + 4, BOARD_H + 4, palette.border);
}

static void render_hud(Game *game) {
    char buffer[64];
    SDL_Renderer *renderer = game->renderer;
    ThemePalette palette = get_theme_palette(game);
    fill_rect(renderer, HUD_X - 8, 16, LOGICAL_W - HUD_X, LOGICAL_H - 32, palette.panel);
    draw_text_shadow(renderer, HUD_X, 20, 2, palette.title_a, "TANK\nBATTLE");
    snprintf(buffer, sizeof(buffer), "STAGE %d", game->stage_index + 1);
    draw_text_shadow(renderer, HUD_X, 54, 1, palette.text, buffer);
    draw_text_shadow(renderer, HUD_X, 68, 1, palette.text, "ENEMIES");
    draw_remaining_enemies(renderer, game);
    draw_text_shadow(renderer, HUD_X, 154, 1, palette.text, "SCORE");
    snprintf(buffer, sizeof(buffer), "%05d", game->score);
    draw_text_shadow(renderer, HUD_X, 166, 1, palette.text, buffer);
    draw_text_shadow(renderer, HUD_X, 182, 1, palette.text, "LIVES");
    snprintf(buffer, sizeof(buffer), "%d", game->lives);
    draw_text_shadow(renderer, HUD_X, 194, 2, palette.text, buffer);
    draw_text_shadow(renderer, HUD_X + 34, 182, 1, palette.text, "POWER");
    snprintf(buffer, sizeof(buffer), "%d", game->player_star);
    draw_text_shadow(renderer, HUD_X + 34, 194, 2, palette.accent_alt, buffer);
    draw_text_shadow(renderer, HUD_X, 220, 1, palette.muted, "ARROWS MOVE");
    draw_text_shadow(renderer, HUD_X, 229, 1, palette.muted, "SPACE OR J");
}

static void draw_button(SDL_Renderer *renderer,
                        int x,
                        int y,
                        int w,
                        int h,
                        SDL_Color fill,
                        SDL_Color outline,
                        SDL_Color text_color,
                        const char *label,
                        int emphasized) {
    fill_rect(renderer, x, y, w, h, fill);
    draw_rect(renderer, x, y, w, h, outline);
    if (emphasized) {
        draw_rect(renderer, x - 1, y - 1, w + 2, h + 2, outline);
    }
    draw_text_centered(renderer, x + w / 2, y + 4, 1, text_color, label);
}

static void stage_button_label(int stage_index, char *buffer, size_t buffer_size) {
    if (stage_is_custom(stage_index)) {
        snprintf(buffer, buffer_size, "CUST");
    } else {
        snprintf(buffer, buffer_size, "%02d", stage_index + 1);
    }
}

static void draw_stage_preview(SDL_Renderer *renderer, const ThemePalette *palette, int stage_index, int x, int y, int tile) {
    const StageDefinition *stage = get_stage_definition(stage_index);
    int row;
    int col;
    int w = MAP_W * tile;
    int h = MAP_H * tile;
    fill_rect(renderer, x - 4, y - 4, w + 8, h + 8, palette->panel);
    fill_rect(renderer, x, y, w, h, palette->panel_alt);

    for (row = 0; row < MAP_H; ++row) {
        for (col = 0; col < MAP_W; ++col) {
            TileType tile_type = tile_from_stage_char(stage->rows[row][col]);
            int px = x + col * tile;
            int py = y + row * tile;
            if (tile_type == TILE_BRICK) {
                fill_rect(renderer, px, py, tile, tile, rgb(145, 72, 52));
            } else if (tile_type == TILE_STEEL) {
                fill_rect(renderer, px, py, tile, tile, rgb(145, 152, 164));
            } else if (tile_type == TILE_WATER) {
                fill_rect(renderer, px, py, tile, tile, rgb(44, 110, 194));
            } else if (tile_type == TILE_GRASS) {
                fill_rect(renderer, px, py, tile, tile, rgb(76, 148, 78));
            }
        }
    }

    fill_rect(renderer, x + 6 * tile, y + 12 * tile, tile, tile, rgb(236, 191, 69));
    fill_rect(renderer, x + 6 * tile - tile, y + 11 * tile, tile * 3, tile, rgb(120, 42, 30));
    draw_rect(renderer, x - 4, y - 4, w + 8, h + 8, palette->border);
}

static void render_title(Game *game) {
    const StageDefinition *stage = get_stage_definition(game->selected_stage);
    SDL_Renderer *renderer = game->renderer;
    ThemePalette palette = get_theme_palette(game);
    char buffer[64];
    char stars[8];
    char theme_buffer[32];
    int bob = (int) lroundf(sinf(game->global_time * 2.2f) * 3.0f);
    int difficulty = 1 + game->selected_stage / 2;
    int i;

    memset(stars, 0, sizeof(stars));
    for (i = 0; i < difficulty && i < 5; ++i) {
        stars[i] = '*';
    }

    fill_rect(renderer, 0, 0, LOGICAL_W, LOGICAL_H, palette.backdrop);
    fill_rect(renderer, 0, 0, LOGICAL_W, 96, palette.panel_alt);
    draw_floor(&palette, renderer, BOARD_X, 18, BOARD_W, 72);
    draw_text_centered(renderer, LOGICAL_W / 2, 24, 4, palette.title_a, "TANK");
    draw_text_centered(renderer, LOGICAL_W / 2, 58, 4, palette.title_b, "BATTLE");
    {
        Tank demo = {1, 1, 68.0f, 84.0f + bob, PLAYER_SIZE, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, DIR_RIGHT, ENEMY_BASIC, 1, 0};
        Tank foe = {1, 0, 252.0f, 84.0f - bob, ENEMY_SIZE, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, DIR_LEFT, ENEMY_FAST, 1, 1};
        draw_tank(renderer, &demo);
        draw_tank(renderer, &foe);
        fill_rect(renderer, 148, 82, 24, 2, rgb(255, 238, 160));
    }

    draw_text_centered(renderer, LOGICAL_W / 2, 108, 2, palette.accent, "CLICK STAGE");
    snprintf(buffer, sizeof(buffer), "STAGE %d / %d", game->selected_stage + 1, get_stage_count());
    draw_text_centered(renderer, LOGICAL_W / 2, 126, 1, palette.text, buffer);
    draw_text_centered(renderer, LOGICAL_W / 2, 138, 1, palette.accent_alt, stage->name);

    draw_stage_preview(renderer, &palette, game->selected_stage, 24, 144, 5);

    fill_rect(renderer, 112, 144, 192, 62, palette.panel);
    draw_rect(renderer, 112, 144, 192, 62, palette.border);
    draw_text_shadow(renderer, 122, 152, 1, palette.text, "MISSION");
    draw_text_shadow(renderer, 122, 164, 1, palette.muted, "PROTECT BASE");
    draw_text_shadow(renderer, 122, 178, 1, palette.text, "ENEMIES");
    snprintf(buffer, sizeof(buffer), "%d", stage->enemy_count);
    draw_text_shadow(renderer, 122, 190, 2, palette.text, buffer);
    draw_text_shadow(renderer, 176, 178, 1, palette.text, "LEVEL");
    draw_text_shadow(renderer, 176, 190, 2, palette.accent_alt, stars);
    snprintf(theme_buffer, sizeof(theme_buffer), "STYLE %s", theme_name(game->background_theme));
    draw_text_shadow(renderer, 236, 178, 1, palette.text, theme_buffer);

    draw_button(renderer,
                TITLE_PLAY_X,
                TITLE_PLAY_Y,
                TITLE_PLAY_W,
                TITLE_BUTTON_H,
                rgb(50, 103, 66),
                rgb(104, 224, 127),
                rgb(245, 245, 245),
                "PLAY",
                point_in_rect_i(game->input.mouse_x, game->input.mouse_y, TITLE_PLAY_X, TITLE_PLAY_Y, TITLE_PLAY_W, TITLE_BUTTON_H));
    draw_button(renderer,
                TITLE_STYLE_X,
                TITLE_STYLE_Y,
                TITLE_STYLE_W,
                TITLE_BUTTON_H,
                rgb(52, 88, 126),
                palette.accent,
                rgb(245, 245, 245),
                "STYLE",
                point_in_rect_i(game->input.mouse_x, game->input.mouse_y, TITLE_STYLE_X, TITLE_STYLE_Y, TITLE_STYLE_W, TITLE_BUTTON_H));
    if (stage_is_custom(game->selected_stage)) {
        draw_button(renderer,
                    TITLE_EDITOR_X,
                    TITLE_EDITOR_Y,
                    TITLE_EDITOR_W,
                    TITLE_BUTTON_H,
                    rgb(101, 70, 36),
                    palette.accent_alt,
                    rgb(245, 245, 245),
                    "EDITOR",
                    point_in_rect_i(game->input.mouse_x, game->input.mouse_y, TITLE_EDITOR_X, TITLE_EDITOR_Y, TITLE_EDITOR_W, TITLE_BUTTON_H));
        draw_text_centered(renderer, LOGICAL_W / 2, 196, 1, palette.muted, "CLICK EDITOR TO BUILD");
    } else {
        draw_text_centered(renderer, LOGICAL_W / 2, 196, 1, palette.muted, "CLICK PLAY TO START");
    }

    for (i = 0; i < get_stage_count(); ++i) {
        char stage_label[8];
        int x = title_stage_button_x(i);
        int hovered = point_in_rect_i(game->input.mouse_x, game->input.mouse_y, x, TITLE_STAGE_Y, TITLE_STAGE_W, TITLE_STAGE_H);
        stage_button_label(i, stage_label, sizeof(stage_label));
        draw_button(renderer,
                    x,
                    TITLE_STAGE_Y,
                    TITLE_STAGE_W,
                    TITLE_STAGE_H,
                    i == game->selected_stage ? palette.accent : palette.panel,
                    i == game->selected_stage ? palette.accent_alt : palette.border,
                    i == game->selected_stage ? rgb(18, 24, 28) : palette.text,
                    stage_label,
                    hovered || i == game->selected_stage);
    }
}

static void draw_theme_preview(SDL_Renderer *renderer, BackgroundTheme theme, int x, int y) {
    ThemePalette palette = get_theme_palette_by_id(theme);
    fill_rect(renderer, x, y, 44, 24, palette.backdrop);
    fill_rect(renderer, x + 2, y + 2, 40, 10, palette.floor);
    fill_rect(renderer, x + 2, y + 14, 40, 8, palette.panel);
    fill_rect(renderer, x + 5, y + 4, 10, 6, palette.accent);
    fill_rect(renderer, x + 28, y + 15, 8, 4, palette.accent_alt);
    draw_rect(renderer, x, y, 44, 24, palette.border);
}

static void render_settings(Game *game) {
    static const char *const THEME_NAMES[THEME_TOTAL] = {"CLASSIC", "BLUE", "WHITE"};
    static const char *const THEME_LINES[THEME_TOTAL] = {"DARK METAL", "COOL OCEAN", "ARCADE LIGHT"};
    SDL_Renderer *renderer = game->renderer;
    ThemePalette palette = get_theme_palette(game);
    int i;

    fill_rect(renderer, 0, 0, LOGICAL_W, LOGICAL_H, palette.backdrop);
    fill_rect(renderer, 16, 20, LOGICAL_W - 32, 182, palette.panel);
    draw_rect(renderer, 16, 20, LOGICAL_W - 32, 182, palette.border);
    draw_text_centered(renderer, LOGICAL_W / 2, 30, 3, palette.accent, "SETTINGS");
    draw_text_centered(renderer, LOGICAL_W / 2, 58, 1, palette.text, "CLICK A STYLE TO APPLY");

    for (i = 0; i < THEME_TOTAL; ++i) {
        int y = settings_card_y(i);
        int hovered = point_in_rect_i(game->input.mouse_x, game->input.mouse_y, SETTINGS_CARD_X, y, SETTINGS_CARD_W, SETTINGS_CARD_H);
        int selected = game->background_theme == (BackgroundTheme) i;
        draw_button(renderer,
                    SETTINGS_CARD_X,
                    y,
                    SETTINGS_CARD_W,
                    SETTINGS_CARD_H,
                    selected ? palette.panel_alt : palette.backdrop,
                    selected ? palette.accent : palette.border,
                    palette.text,
                    "",
                    hovered || selected);
        draw_theme_preview(renderer, (BackgroundTheme) i, SETTINGS_CARD_X + 10, y + 6);
        draw_text_shadow(renderer, SETTINGS_CARD_X + 62, y + 7, 1, palette.text, THEME_NAMES[i]);
        draw_text_shadow(renderer, SETTINGS_CARD_X + 62, y + 19, 1, palette.muted, THEME_LINES[i]);
    }

    draw_button(renderer,
                SETTINGS_BACK_X,
                SETTINGS_BACK_Y,
                SETTINGS_BACK_W,
                TITLE_BUTTON_H,
                rgb(68, 71, 78),
                palette.border,
                rgb(245, 245, 245),
                "BACK",
                point_in_rect_i(game->input.mouse_x, game->input.mouse_y, SETTINGS_BACK_X, SETTINGS_BACK_Y, SETTINGS_BACK_W, TITLE_BUTTON_H));
}

static void draw_editor_swatch(SDL_Renderer *renderer, TileType tile, int x, int y, int selected) {
    fill_rect(renderer, x, y, EDITOR_SWATCH_SIZE, EDITOR_SWATCH_SIZE, rgb(30, 33, 38));
    draw_rect(renderer, x, y, EDITOR_SWATCH_SIZE, EDITOR_SWATCH_SIZE, selected ? rgb(89, 232, 255) : rgb(138, 144, 154));
    if (selected) {
        draw_rect(renderer, x - 1, y - 1, EDITOR_SWATCH_SIZE + 2, EDITOR_SWATCH_SIZE + 2, rgb(89, 232, 255));
    }

    if (tile == TILE_BRICK) {
        fill_rect(renderer, x + 2, y + 2, EDITOR_SWATCH_SIZE - 4, EDITOR_SWATCH_SIZE - 4, rgb(145, 72, 52));
        fill_rect(renderer, x + 2, y + 7, EDITOR_SWATCH_SIZE - 4, 3, rgb(190, 98, 68));
    } else if (tile == TILE_STEEL) {
        fill_rect(renderer, x + 2, y + 2, EDITOR_SWATCH_SIZE - 4, EDITOR_SWATCH_SIZE - 4, rgb(175, 182, 194));
        fill_rect(renderer, x + 4, y + 4, EDITOR_SWATCH_SIZE - 8, 2, rgb(245, 245, 245));
        fill_rect(renderer, x + 4, y + 8, EDITOR_SWATCH_SIZE - 8, 2, rgb(128, 136, 148));
    } else if (tile == TILE_GRASS) {
        fill_rect(renderer, x + 2, y + 2, EDITOR_SWATCH_SIZE - 4, EDITOR_SWATCH_SIZE - 4, rgb(76, 148, 78));
        fill_rect(renderer, x + 5, y + 4, 2, 10, rgb(146, 213, 126));
        fill_rect(renderer, x + 10, y + 3, 2, 11, rgb(146, 213, 126));
    } else if (tile == TILE_WATER) {
        fill_rect(renderer, x + 2, y + 2, EDITOR_SWATCH_SIZE - 4, EDITOR_SWATCH_SIZE - 4, rgb(44, 110, 194));
        fill_rect(renderer, x + 2, y + 6, EDITOR_SWATCH_SIZE - 4, 2, rgb(119, 202, 255));
        fill_rect(renderer, x + 2, y + 11, EDITOR_SWATCH_SIZE - 4, 2, rgb(119, 202, 255));
    } else {
        fill_rect(renderer, x + 2, y + 2, EDITOR_SWATCH_SIZE - 4, EDITOR_SWATCH_SIZE - 4, rgb(53, 57, 63));
        draw_text(renderer, x + 6, y + 5, 1, rgb(230, 230, 230), "X");
    }
}

static void draw_small_button(SDL_Renderer *renderer, int x, int y, const char *text, SDL_Color fill, SDL_Color outline) {
    fill_rect(renderer, x, y, EDITOR_ENEMY_BUTTON_W, EDITOR_ENEMY_BUTTON_H, fill);
    draw_rect(renderer, x, y, EDITOR_ENEMY_BUTTON_W, EDITOR_ENEMY_BUTTON_H, outline);
    draw_text_centered(renderer, x + EDITOR_ENEMY_BUTTON_W / 2, y + 2, 1, rgb(245, 245, 245), text);
}

static void render_editor(Game *game) {
    int row;
    int col;
    SDL_Renderer *renderer = game->renderer;
    ThemePalette palette = get_theme_palette(game);
    const int custom_stage_index = get_custom_stage_index();
    const StageDefinition *stage = get_stage_definition(custom_stage_index);
    static const TileType BRUSHES[5] = {TILE_EMPTY, TILE_BRICK, TILE_STEEL, TILE_GRASS, TILE_WATER};
    static const char *const BRUSH_NAMES[5] = {"ERASE", "BRICK", "STEEL", "GRASS", "WATER"};
    static const EnemyKind ENEMY_ROWS[3] = {ENEMY_BASIC, ENEMY_FAST, ENEMY_ARMOR};
    static const char *const ENEMY_NAMES[3] = {"BASIC", "FAST", "ARMOR"};
    const char *current_brush = "BRICK";

    fill_rect(renderer, 0, 0, LOGICAL_W, LOGICAL_H, palette.backdrop);
    draw_text_shadow(renderer, 18, 12, 2, palette.accent, "CUSTOM MAP");
    draw_text_shadow(renderer, 18, 28, 1, palette.text, "MOUSE DRAG TO PAINT");
    draw_floor(&palette, renderer, BOARD_X, BOARD_Y, BOARD_W, BOARD_H);

    for (row = 0; row < MAP_H; ++row) {
        for (col = 0; col < MAP_W; ++col) {
            int x = BOARD_X + col * TILE_SIZE;
            int y = BOARD_Y + row * TILE_SIZE;
            TileType tile = tile_from_stage_char(stage->rows[row][col]);
            if (tile == TILE_BRICK) {
                draw_brick(renderer, x, y);
            } else if (tile == TILE_STEEL) {
                draw_steel(renderer, x, y);
            } else if (tile == TILE_WATER) {
                draw_water(game, renderer, x, y);
            } else if (tile == TILE_GRASS) {
                fill_rect(renderer, x, y, TILE_SIZE, TILE_SIZE, rgb(61, 118, 66));
            }
        }
    }

    draw_base(renderer, 1);

    for (row = 0; row < MAP_H; ++row) {
        for (col = 0; col < MAP_W; ++col) {
            int x = BOARD_X + col * TILE_SIZE;
            int y = BOARD_Y + row * TILE_SIZE;
            if (get_custom_stage_tile(row, col) == TILE_GRASS) {
                draw_grass_overlay(renderer, x, y);
            }
            if (custom_stage_cell_is_locked(row, col)) {
                draw_rect(renderer, x + 1, y + 1, TILE_SIZE - 2, TILE_SIZE - 2, palette.accent);
                if (row == 12 && col == 6) {
                    draw_text(renderer, x + 5, y + 4, 1, palette.accent, "B");
                } else if (row == 10 && col == 6) {
                    draw_text(renderer, x + 5, y + 4, 1, palette.accent, "P");
                } else {
                    draw_text(renderer, x + 5, y + 4, 1, palette.accent, "E");
                }
            }
        }
    }

    if (game->input.mouse_x >= BOARD_X && game->input.mouse_x < BOARD_X + BOARD_W &&
        game->input.mouse_y >= BOARD_Y && game->input.mouse_y < BOARD_Y + BOARD_H) {
        int hover_col = (game->input.mouse_x - BOARD_X) / TILE_SIZE;
        int hover_row = (game->input.mouse_y - BOARD_Y) / TILE_SIZE;
        draw_rect(renderer,
                  BOARD_X + hover_col * TILE_SIZE,
                  BOARD_Y + hover_row * TILE_SIZE,
                  TILE_SIZE,
                  TILE_SIZE,
                  palette.accent_alt);
    }

    draw_rect(renderer, BOARD_X - 2, BOARD_Y - 2, BOARD_W + 4, BOARD_H + 4, palette.border);
    fill_rect(renderer, EDITOR_PANEL_X, 16, LOGICAL_W - EDITOR_PANEL_X - 8, LOGICAL_H - 32, palette.panel);
    draw_text_shadow(renderer, EDITOR_SWATCH_X, 30, 1, palette.text, "BRUSH");

    for (row = 0; row < 5; ++row) {
        if (game->editor_brush == BRUSHES[row]) {
            current_brush = BRUSH_NAMES[row];
        }
        draw_editor_swatch(renderer,
                           BRUSHES[row],
                           EDITOR_SWATCH_X,
                           EDITOR_SWATCH_Y + row * EDITOR_SWATCH_GAP,
                           game->editor_brush == BRUSHES[row]);
        draw_text_shadow(renderer,
                         EDITOR_SWATCH_X + 24,
                         EDITOR_SWATCH_Y + 5 + row * EDITOR_SWATCH_GAP,
                         1,
                         palette.text,
                         BRUSH_NAMES[row]);
    }

    draw_text_shadow(renderer, EDITOR_SWATCH_X, 142, 1, palette.text, "ACTIVE");
    draw_text_shadow(renderer, EDITOR_SWATCH_X, 150, 1, palette.accent_alt, current_brush);

    draw_text_shadow(renderer, EDITOR_SWATCH_X, 156, 1, palette.text, "ENEMIES");
    {
        char total_buffer[8];
        snprintf(total_buffer, sizeof(total_buffer), "%d", get_custom_enemy_total());
        draw_text_shadow(renderer, HUD_X + 42, 156, 1, palette.accent_alt, total_buffer);
    }
    for (row = 0; row < 3; ++row) {
        char count_buffer[8];
        int enemy_y = EDITOR_ENEMY_Y + row * EDITOR_ENEMY_GAP;
        snprintf(count_buffer, sizeof(count_buffer), "%d", get_custom_enemy_count(ENEMY_ROWS[row]));
        draw_text_shadow(renderer, EDITOR_SWATCH_X, enemy_y + 1, 1, palette.text, ENEMY_NAMES[row]);
        draw_text_shadow(renderer, HUD_X + 28, enemy_y + 1, 1, palette.accent_alt, count_buffer);
        draw_small_button(renderer, EDITOR_ENEMY_MINUS_X, enemy_y, "-", rgb(92, 62, 62), rgb(212, 124, 124));
        draw_small_button(renderer, EDITOR_ENEMY_PLUS_X, enemy_y, "+", rgb(56, 96, 66), rgb(104, 224, 127));
    }

    fill_rect(renderer, EDITOR_PLAY_X, EDITOR_PLAY_Y, EDITOR_PLAY_W, EDITOR_BUTTON_H, rgb(50, 103, 66));
    draw_rect(renderer, EDITOR_PLAY_X, EDITOR_PLAY_Y, EDITOR_PLAY_W, EDITOR_BUTTON_H, rgb(104, 224, 127));
    draw_text_centered(renderer, EDITOR_PLAY_X + EDITOR_PLAY_W / 2, EDITOR_PLAY_Y + 4, 1, rgb(245, 245, 245), "PLAY");
    fill_rect(renderer, EDITOR_CLEAR_X, EDITOR_CLEAR_Y, EDITOR_CLEAR_W, EDITOR_BUTTON_H, rgb(101, 70, 36));
    draw_rect(renderer, EDITOR_CLEAR_X, EDITOR_CLEAR_Y, EDITOR_CLEAR_W, EDITOR_BUTTON_H, rgb(255, 226, 87));
    draw_text_centered(renderer, EDITOR_CLEAR_X + EDITOR_CLEAR_W / 2, EDITOR_CLEAR_Y + 4, 1, rgb(245, 245, 245), "CLR");
    fill_rect(renderer, EDITOR_BACK_X, EDITOR_BACK_Y, EDITOR_BACK_W, EDITOR_BUTTON_H, rgb(68, 71, 78));
    draw_rect(renderer, EDITOR_BACK_X, EDITOR_BACK_Y, EDITOR_BACK_W, EDITOR_BUTTON_H, palette.border);
    draw_text_centered(renderer, EDITOR_BACK_X + EDITOR_BACK_W / 2, EDITOR_BACK_Y + 4, 1, rgb(245, 245, 245), "BACK");

    draw_text_shadow(renderer, EDITOR_SWATCH_X, 232, 1, palette.muted, "ESC MENU");
}

static void render_overlay_message(Game *game, const char *title, const char *subtitle, SDL_Color color) {
    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
    fill_rect(game->renderer, 36, 88, 248, 64, (SDL_Color) {18, 18, 18, 180});
    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_NONE);
    draw_text_centered(game->renderer, LOGICAL_W / 2, 98, 3, color, title);
    draw_text_centered(game->renderer, LOGICAL_W / 2, 126, 1, rgb(228, 228, 228), subtitle);
}

void render_game(Game *game) {
    SDL_Renderer *renderer = game->renderer;
    ThemePalette palette = get_theme_palette(game);
    fill_rect(renderer, 0, 0, LOGICAL_W, LOGICAL_H, palette.backdrop);

    if (game->scene == SCENE_TITLE) {
        render_title(game);
    } else if (game->scene == SCENE_SETTINGS) {
        render_settings(game);
    } else if (game->scene == SCENE_EDITOR) {
        render_editor(game);
    } else {
        render_board(game);
        render_hud(game);
        if (game->paused && game->scene == SCENE_PLAYING) {
            render_overlay_message(game, "PAUSED", "PRESS P TO RESUME", rgb(255, 226, 87));
        } else if (game->scene == SCENE_STAGE_CLEAR) {
            render_overlay_message(game, "STAGE CLEAR", "GET READY FOR NEXT MAP", rgb(89, 232, 255));
        } else if (game->scene == SCENE_GAME_OVER) {
            render_overlay_message(game, "GAME OVER", "PRESS ENTER FOR MENU", rgb(255, 114, 80));
        } else if (game->scene == SCENE_WIN) {
            render_overlay_message(game, "YOU WIN!", "PRESS ENTER FOR MENU", rgb(104, 224, 127));
        }
    }

    SDL_RenderPresent(renderer);
}
