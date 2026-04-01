#include "../game.h"

extern const StageDefinition stage_01_definition;
extern const StageDefinition stage_02_definition;
extern const StageDefinition stage_03_definition;
extern const StageDefinition stage_04_definition;
extern const StageDefinition stage_05_definition;
extern const StageDefinition stage_06_definition;
extern const StageDefinition stage_07_definition;
extern const StageDefinition stage_08_definition;

static const StageDefinition *const BUILTIN_STAGE_TABLE[] = {
    &stage_01_definition,
    &stage_02_definition,
    &stage_03_definition,
    &stage_04_definition,
    &stage_05_definition,
    &stage_06_definition,
    &stage_07_definition,
    &stage_08_definition
};

static char custom_stage_rows[MAP_H][MAP_W + 1];
static int custom_enemy_counts[3];
static StageDefinition custom_stage_definition = {
    "CUSTOM MAP",
    18,
    {NULL}
};
static int custom_stage_initialized = 0;

static int builtin_stage_count(void) {
    return (int) (sizeof(BUILTIN_STAGE_TABLE) / sizeof(BUILTIN_STAGE_TABLE[0]));
}

static int clamp_enemy_total(void) {
    return custom_enemy_counts[0] + custom_enemy_counts[1] + custom_enemy_counts[2];
}

static char tile_to_stage_char(TileType tile) {
    if (tile == TILE_BRICK) {
        return 'B';
    }
    if (tile == TILE_STEEL) {
        return 'S';
    }
    if (tile == TILE_WATER) {
        return 'W';
    }
    if (tile == TILE_GRASS) {
        return 'G';
    }
    return '.';
}

static TileType stage_char_to_tile(char ch) {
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

int custom_stage_cell_is_locked(int row, int col) {
    if (row == 12 && col == 6) {
        return 1;
    }
    if (row == 10 && col == 6) {
        return 1;
    }
    if (row == 0 && (col == 0 || col == 6 || col == 12)) {
        return 1;
    }
    return 0;
}

void reset_custom_stage(void) {
    static const char *const DEFAULT_CUSTOM_STAGE[MAP_H] = {
        ".............",
        ".............",
        ".............",
        ".............",
        "...G.....G...",
        ".............",
        ".....WWW.....",
        ".............",
        "...B.....B...",
        ".............",
        ".............",
        ".....BBB.....",
        ".....B.B....."
    };
    int row;
    int col;

    if (!custom_stage_initialized) {
        for (row = 0; row < MAP_H; ++row) {
            custom_stage_definition.rows[row] = custom_stage_rows[row];
        }
        custom_stage_initialized = 1;
    }

    for (row = 0; row < MAP_H; ++row) {
        for (col = 0; col < MAP_W; ++col) {
            custom_stage_rows[row][col] = DEFAULT_CUSTOM_STAGE[row][col];
        }
        custom_stage_rows[row][MAP_W] = '\0';
    }

    custom_stage_rows[0][0] = '.';
    custom_stage_rows[0][6] = '.';
    custom_stage_rows[0][12] = '.';
    custom_stage_rows[10][6] = '.';
    custom_stage_rows[12][6] = '.';
    custom_enemy_counts[ENEMY_BASIC] = 10;
    custom_enemy_counts[ENEMY_FAST] = 4;
    custom_enemy_counts[ENEMY_ARMOR] = 4;
    custom_stage_definition.enemy_count = clamp_enemy_total();
}

static void ensure_custom_stage_initialized(void) {
    if (!custom_stage_initialized) {
        reset_custom_stage();
    }
}

int get_stage_count(void) {
    return builtin_stage_count() + 1;
}

int get_custom_stage_index(void) {
    return builtin_stage_count();
}

int stage_is_custom(int stage_index) {
    return stage_index == get_custom_stage_index();
}

const StageDefinition *get_stage_definition(int stage_index) {
    if (stage_index < 0 || stage_index >= get_stage_count()) {
        return BUILTIN_STAGE_TABLE[0];
    }
    if (stage_is_custom(stage_index)) {
        ensure_custom_stage_initialized();
        return &custom_stage_definition;
    }
    return BUILTIN_STAGE_TABLE[stage_index];
}

void set_custom_stage_tile(int row, int col, TileType tile) {
    ensure_custom_stage_initialized();
    if (row < 0 || row >= MAP_H || col < 0 || col >= MAP_W || custom_stage_cell_is_locked(row, col)) {
        return;
    }
    custom_stage_rows[row][col] = tile_to_stage_char(tile);
}

TileType get_custom_stage_tile(int row, int col) {
    ensure_custom_stage_initialized();
    if (row < 0 || row >= MAP_H || col < 0 || col >= MAP_W) {
        return TILE_EMPTY;
    }
    return stage_char_to_tile(custom_stage_rows[row][col]);
}

int get_custom_enemy_count(EnemyKind kind) {
    ensure_custom_stage_initialized();
    if (kind < ENEMY_BASIC || kind > ENEMY_ARMOR) {
        return 0;
    }
    return custom_enemy_counts[kind];
}

int get_custom_enemy_total(void) {
    ensure_custom_stage_initialized();
    return clamp_enemy_total();
}

void adjust_custom_enemy_count(EnemyKind kind, int delta) {
    int total;
    int next_value;

    ensure_custom_stage_initialized();
    if (kind < ENEMY_BASIC || kind > ENEMY_ARMOR || delta == 0) {
        return;
    }

    total = clamp_enemy_total();
    next_value = custom_enemy_counts[kind] + delta;
    if (next_value < 0) {
        return;
    }
    if (delta > 0 && total >= 40) {
        return;
    }
    if (delta < 0 && total <= 1) {
        return;
    }

    custom_enemy_counts[kind] = next_value;
    custom_stage_definition.enemy_count = clamp_enemy_total();
}
