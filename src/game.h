#ifndef TANK_BATTLE_GAME_H
#define TANK_BATTLE_GAME_H

#include <SDL.h>

#define LOGICAL_W 320
#define LOGICAL_H 240
#define WINDOW_SCALE 3
#define WINDOW_W (LOGICAL_W * WINDOW_SCALE)
#define WINDOW_H (LOGICAL_H * WINDOW_SCALE)

#define MAP_W 13
#define MAP_H 13
#define TILE_SIZE 16
#define BOARD_X 16
#define BOARD_Y 16
#define BOARD_W (MAP_W * TILE_SIZE)
#define BOARD_H (MAP_H * TILE_SIZE)
#define HUD_X (BOARD_X + BOARD_W + 16)

#define EDITOR_PANEL_X (HUD_X - 8)
#define EDITOR_SWATCH_X (HUD_X)
#define EDITOR_SWATCH_Y 54
#define EDITOR_SWATCH_SIZE 16
#define EDITOR_SWATCH_GAP 18
#define EDITOR_ENEMY_Y 166
#define EDITOR_ENEMY_GAP 12
#define EDITOR_ENEMY_MINUS_X (HUD_X + 42)
#define EDITOR_ENEMY_PLUS_X (HUD_X + 56)
#define EDITOR_ENEMY_BUTTON_W 10
#define EDITOR_ENEMY_BUTTON_H 10
#define EDITOR_PLAY_X (HUD_X)
#define EDITOR_PLAY_Y 198
#define EDITOR_PLAY_W 26
#define EDITOR_CLEAR_X (HUD_X + 30)
#define EDITOR_CLEAR_Y 198
#define EDITOR_CLEAR_W 26
#define EDITOR_BACK_X (HUD_X)
#define EDITOR_BACK_Y 214
#define EDITOR_BACK_W 56
#define EDITOR_BUTTON_H 14

#define TITLE_PLAY_X 128
#define TITLE_PLAY_Y 168
#define TITLE_PLAY_W 48
#define TITLE_STYLE_X 184
#define TITLE_STYLE_Y 168
#define TITLE_STYLE_W 54
#define TITLE_EDITOR_X 246
#define TITLE_EDITOR_Y 168
#define TITLE_EDITOR_W 58
#define TITLE_BUTTON_H 16
#define TITLE_STAGE_X 10
#define TITLE_STAGE_Y 214
#define TITLE_STAGE_W 30
#define TITLE_STAGE_H 16
#define TITLE_STAGE_GAP 4

#define SETTINGS_CARD_X 28
#define SETTINGS_CARD_Y 72
#define SETTINGS_CARD_W 264
#define SETTINGS_CARD_H 36
#define SETTINGS_CARD_GAP 14
#define SETTINGS_BACK_X 108
#define SETTINGS_BACK_Y 214
#define SETTINGS_BACK_W 104

#define PLAYER_SIZE 12.0f
#define ENEMY_SIZE 12.0f
#define BULLET_SIZE 4.0f

#define MAX_ENEMIES 4
#define MAX_BULLETS 64
#define MAX_EXPLOSIONS 32
#define MAX_POWERUPS 8

#define FIXED_DT (1.0f / 60.0f)

typedef enum {
    SCENE_TITLE,
    SCENE_SETTINGS,
    SCENE_EDITOR,
    SCENE_PLAYING,
    SCENE_STAGE_CLEAR,
    SCENE_GAME_OVER,
    SCENE_WIN
} Scene;

typedef enum {
    DIR_UP,
    DIR_RIGHT,
    DIR_DOWN,
    DIR_LEFT
} Direction;

typedef enum {
    TILE_EMPTY,
    TILE_BRICK,
    TILE_STEEL,
    TILE_WATER,
    TILE_GRASS
} TileType;

typedef enum {
    ENEMY_BASIC,
    ENEMY_FAST,
    ENEMY_ARMOR
} EnemyKind;

typedef enum {
    BULLET_PLAYER,
    BULLET_ENEMY
} BulletOwner;

typedef enum {
    POWER_SHIELD,
    POWER_BOMB,
    POWER_STAR
} PowerupType;

typedef enum {
    THEME_CLASSIC,
    THEME_BLUE,
    THEME_WHITE,
    THEME_TOTAL
} BackgroundTheme;

typedef struct {
    float x;
    float y;
    float w;
    float h;
} RectF;

typedef struct {
    int up;
    int down;
    int left;
    int right;
    int fire_down;
    int enter_pressed;
    int pause_pressed;
    int menu_prev_pressed;
    int menu_next_pressed;
    int editor_pressed;
    int clear_pressed;
    int mouse_x;
    int mouse_y;
    int mouse_left_down;
    int mouse_left_pressed;
} InputState;

typedef struct {
    int alive;
    int is_player;
    float x;
    float y;
    float size;
    float speed;
    float reload;
    float invul_timer;
    float spawn_flash;
    float ai_timer;
    float shoot_timer;
    Direction dir;
    EnemyKind kind;
    int hp;
    int drop_powerup;
} Tank;

typedef struct {
    int alive;
    float x;
    float y;
    float vx;
    float vy;
    BulletOwner owner;
    float ttl;
} Bullet;

typedef struct {
    int alive;
    float x;
    float y;
    float timer;
    float max_timer;
    int big;
} Explosion;

typedef struct {
    int alive;
    float x;
    float y;
    float ttl;
    PowerupType type;
} Powerup;

typedef struct {
    const char *name;
    int enemy_count;
    const char *rows[MAP_H];
} StageDefinition;

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    Scene scene;
    InputState input;
    TileType map[MAP_H][MAP_W];
    Tank player;
    Tank enemies[MAX_ENEMIES];
    Bullet bullets[MAX_BULLETS];
    Explosion explosions[MAX_EXPLOSIONS];
    Powerup powerups[MAX_POWERUPS];
    int running;
    int paused;
    int smoke_test;
    int autoplay;
    int stage_index;
    int selected_stage;
    int total_enemies;
    int enemies_spawned;
    int enemies_destroyed;
    int enemy_kind_spawned[3];
    int lives;
    int score;
    int player_star;
    int base_alive;
    float stage_timer;
    float respawn_timer;
    float spawn_timer;
    float global_time;
    float smoke_time;
    float auto_move_timer;
    float auto_fire_timer;
    Direction auto_dir;
    TileType editor_brush;
    BackgroundTheme background_theme;
} Game;

const StageDefinition *get_stage_definition(int stage_index);
int get_stage_count(void);
int get_custom_stage_index(void);
int stage_is_custom(int stage_index);
void reset_custom_stage(void);
void set_custom_stage_tile(int row, int col, TileType tile);
TileType get_custom_stage_tile(int row, int col);
int custom_stage_cell_is_locked(int row, int col);
int get_custom_enemy_count(EnemyKind kind);
int get_custom_enemy_total(void);
void adjust_custom_enemy_count(EnemyKind kind, int delta);

void init_game(Game *game, SDL_Window *window, SDL_Renderer *renderer, int smoke_test);
void reset_edge_input(Game *game);
void handle_key(Game *game, SDL_Keycode key, int down);
void start_campaign(Game *game, int start_stage);
void return_to_title(Game *game);
void update_game(Game *game, float dt);
void render_game(Game *game);

#endif
