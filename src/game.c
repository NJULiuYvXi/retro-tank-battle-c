#include "game.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static float approachf(float value, float target, float delta) {
    if (value < target) {
        value += delta;
        if (value > target) {
            value = target;
        }
    } else if (value > target) {
        value -= delta;
        if (value < target) {
            value = target;
        }
    }
    return value;
}

static float frand_range(float lo, float hi) {
    return lo + (hi - lo) * ((float) rand() / (float) RAND_MAX);
}

static int irand_range(int lo, int hi) {
    return lo + (rand() % (hi - lo + 1));
}

static RectF rect_from_center(float x, float y, float size) {
    RectF rect;
    rect.x = x - size * 0.5f;
    rect.y = y - size * 0.5f;
    rect.w = size;
    rect.h = size;
    return rect;
}

static int rects_overlap(RectF a, RectF b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

static int point_in_rect(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

static int title_stage_button_x(int index) {
    return TITLE_STAGE_X + index * (TITLE_STAGE_W + TITLE_STAGE_GAP);
}

static int settings_card_y(int theme_index) {
    return SETTINGS_CARD_Y + theme_index * (SETTINGS_CARD_H + SETTINGS_CARD_GAP);
}

static int world_to_col(float x) {
    return (int) floorf((x - BOARD_X) / TILE_SIZE);
}

static int world_to_row(float y) {
    return (int) floorf((y - BOARD_Y) / TILE_SIZE);
}

static float tile_center_x(int col) {
    return BOARD_X + col * TILE_SIZE + TILE_SIZE * 0.5f;
}

static float tile_center_y(int row) {
    return BOARD_Y + row * TILE_SIZE + TILE_SIZE * 0.5f;
}

static float nearest_center(float value, float origin) {
    float normalized = (value - origin - TILE_SIZE * 0.5f) / TILE_SIZE;
    int cell = (int) lroundf(normalized);
    return origin + TILE_SIZE * 0.5f + cell * TILE_SIZE;
}

static int tile_blocks_tank(TileType tile) {
    return tile == TILE_BRICK || tile == TILE_STEEL || tile == TILE_WATER;
}

static int count_active_enemies(const Game *game) {
    int i;
    int count = 0;
    for (i = 0; i < MAX_ENEMIES; ++i) {
        if (game->enemies[i].alive) {
            ++count;
        }
    }
    return count;
}

static void set_enemy_stats(Tank *enemy) {
    if (enemy->kind == ENEMY_ARMOR) {
        enemy->hp = 2;
        enemy->speed = 30.0f;
    } else if (enemy->kind == ENEMY_FAST) {
        enemy->hp = 1;
        enemy->speed = 44.0f;
    } else {
        enemy->hp = 1;
        enemy->speed = 34.0f;
    }
}

static EnemyKind choose_enemy_kind_for_spawn(Game *game) {
    if (stage_is_custom(game->stage_index)) {
        int remaining_basic = get_custom_enemy_count(ENEMY_BASIC) - game->enemy_kind_spawned[ENEMY_BASIC];
        int remaining_fast = get_custom_enemy_count(ENEMY_FAST) - game->enemy_kind_spawned[ENEMY_FAST];
        int remaining_armor = get_custom_enemy_count(ENEMY_ARMOR) - game->enemy_kind_spawned[ENEMY_ARMOR];
        int total = remaining_basic + remaining_fast + remaining_armor;
        int pick;

        if (total <= 0) {
            return ENEMY_BASIC;
        }

        pick = rand() % total;
        if (pick < remaining_basic) {
            return ENEMY_BASIC;
        }
        pick -= remaining_basic;
        if (pick < remaining_fast) {
            return ENEMY_FAST;
        }
        return ENEMY_ARMOR;
    }

    if (game->stage_index >= 2 && rand() % 100 < 35) {
        return ENEMY_ARMOR;
    }
    if (rand() % 100 < 35) {
        return ENEMY_FAST;
    }
    return ENEMY_BASIC;
}

static int clamp_stage_index(int stage_index) {
    if (stage_index < 0) {
        return 0;
    }
    if (stage_index >= get_stage_count()) {
        return get_stage_count() - 1;
    }
    return stage_index;
}

static void clear_entities(Game *game) {
    memset(&game->player, 0, sizeof(game->player));
    memset(game->enemies, 0, sizeof(game->enemies));
    memset(game->bullets, 0, sizeof(game->bullets));
    memset(game->explosions, 0, sizeof(game->explosions));
    memset(game->powerups, 0, sizeof(game->powerups));
}

static void spawn_explosion(Game *game, float x, float y, int big) {
    int i;
    for (i = 0; i < MAX_EXPLOSIONS; ++i) {
        if (!game->explosions[i].alive) {
            game->explosions[i].alive = 1;
            game->explosions[i].x = x;
            game->explosions[i].y = y;
            game->explosions[i].big = big;
            game->explosions[i].max_timer = big ? 0.45f : 0.22f;
            game->explosions[i].timer = game->explosions[i].max_timer;
            return;
        }
    }
}

static void spawn_powerup(Game *game, float x, float y) {
    int i;
    for (i = 0; i < MAX_POWERUPS; ++i) {
        if (!game->powerups[i].alive) {
            game->powerups[i].alive = 1;
            game->powerups[i].x = x;
            game->powerups[i].y = y;
            game->powerups[i].ttl = 10.0f;
            game->powerups[i].type = (PowerupType) irand_range(0, 2);
            return;
        }
    }
}

static int is_base_tile(int col, int row) {
    return col == 6 && row == 12;
}

static int rect_hits_solid_map(const Game *game, RectF rect) {
    int left = world_to_col(rect.x);
    int right = world_to_col(rect.x + rect.w - 0.01f);
    int top = world_to_row(rect.y);
    int bottom = world_to_row(rect.y + rect.h - 0.01f);
    int row;
    int col;

    if (rect.x < BOARD_X || rect.y < BOARD_Y ||
        rect.x + rect.w > BOARD_X + BOARD_W || rect.y + rect.h > BOARD_Y + BOARD_H) {
        return 1;
    }

    left = left < 0 ? 0 : left;
    right = right >= MAP_W ? MAP_W - 1 : right;
    top = top < 0 ? 0 : top;
    bottom = bottom >= MAP_H ? MAP_H - 1 : bottom;

    for (row = top; row <= bottom; ++row) {
        for (col = left; col <= right; ++col) {
            if (is_base_tile(col, row)) {
                if (game->base_alive) {
                    return 1;
                }
                continue;
            }
            if (tile_blocks_tank(game->map[row][col])) {
                return 1;
            }
        }
    }

    return 0;
}

static int tank_can_move_to(const Game *game, const Tank *self, float x, float y) {
    int i;
    RectF rect = rect_from_center(x, y, self->size);
    if (rect_hits_solid_map(game, rect)) {
        return 0;
    }

    if (game->player.alive && &game->player != self) {
        RectF other = rect_from_center(game->player.x, game->player.y, game->player.size);
        if (rects_overlap(rect, other)) {
            return 0;
        }
    }

    for (i = 0; i < MAX_ENEMIES; ++i) {
        if (!game->enemies[i].alive || &game->enemies[i] == self) {
            continue;
        }
        if (rects_overlap(rect, rect_from_center(game->enemies[i].x, game->enemies[i].y, game->enemies[i].size))) {
            return 0;
        }
    }

    return 1;
}

static int try_move_tank(Game *game, Tank *tank, float dt) {
    float dx = 0.0f;
    float dy = 0.0f;
    float aligned_x = tank->x;
    float aligned_y = tank->y;
    float move = tank->speed * dt;

    if (!tank->alive) {
        return 0;
    }

    if (tank->dir == DIR_UP) {
        dy = -move;
        aligned_x = approachf(tank->x, nearest_center(tank->x, BOARD_X), move);
    } else if (tank->dir == DIR_DOWN) {
        dy = move;
        aligned_x = approachf(tank->x, nearest_center(tank->x, BOARD_X), move);
    } else if (tank->dir == DIR_LEFT) {
        dx = -move;
        aligned_y = approachf(tank->y, nearest_center(tank->y, BOARD_Y), move);
    } else {
        dx = move;
        aligned_y = approachf(tank->y, nearest_center(tank->y, BOARD_Y), move);
    }

    if (tank_can_move_to(game, tank, aligned_x + dx, aligned_y + dy)) {
        tank->x = aligned_x + dx;
        tank->y = aligned_y + dy;
        return 1;
    }

    if (tank_can_move_to(game, tank, aligned_x, aligned_y)) {
        tank->x = aligned_x;
        tank->y = aligned_y;
    }

    return 0;
}

static Bullet *spawn_bullet(Game *game) {
    int i;
    for (i = 0; i < MAX_BULLETS; ++i) {
        if (!game->bullets[i].alive) {
            game->bullets[i].alive = 1;
            game->bullets[i].ttl = 3.0f;
            return &game->bullets[i];
        }
    }
    return NULL;
}

static float player_reload_time(const Game *game) {
    if (game->player_star >= 2) {
        return 0.14f;
    }
    if (game->player_star >= 1) {
        return 0.2f;
    }
    return 0.28f;
}

static void fire_tank(Game *game, Tank *tank, BulletOwner owner) {
    Bullet *bullet;
    float speed;

    if (tank->reload > 0.0f || !tank->alive || tank->spawn_flash > 0.0f) {
        return;
    }

    bullet = spawn_bullet(game);
    if (bullet == NULL) {
        return;
    }

    bullet->owner = owner;
    bullet->x = tank->x;
    bullet->y = tank->y;
    speed = owner == BULLET_PLAYER ? 130.0f + game->player_star * 12.0f : 112.0f;

    if (tank->dir == DIR_UP) {
        bullet->y -= tank->size * 0.5f + 3.0f;
        bullet->vx = 0.0f;
        bullet->vy = -speed;
    } else if (tank->dir == DIR_DOWN) {
        bullet->y += tank->size * 0.5f + 3.0f;
        bullet->vx = 0.0f;
        bullet->vy = speed;
    } else if (tank->dir == DIR_LEFT) {
        bullet->x -= tank->size * 0.5f + 3.0f;
        bullet->vx = -speed;
        bullet->vy = 0.0f;
    } else {
        bullet->x += tank->size * 0.5f + 3.0f;
        bullet->vx = speed;
        bullet->vy = 0.0f;
    }

    tank->reload = owner == BULLET_PLAYER ? player_reload_time(game) : frand_range(0.7f, 1.4f);
}

static void destroy_enemy(Game *game, Tank *enemy) {
    if (!enemy->alive) {
        return;
    }
    spawn_explosion(game, enemy->x, enemy->y, 1);
    if (enemy->drop_powerup) {
        spawn_powerup(game, enemy->x, enemy->y);
    }
    game->score += enemy->kind == ENEMY_ARMOR ? 250 : enemy->kind == ENEMY_FAST ? 180 : 100;
    game->enemies_destroyed += 1;
    enemy->alive = 0;
}

static void kill_player(Game *game) {
    if (!game->player.alive) {
        return;
    }
    spawn_explosion(game, game->player.x, game->player.y, 1);
    game->player.alive = 0;
    game->player_star = 0;
    game->lives -= 1;
    game->respawn_timer = game->lives > 0 ? 1.2f : 1.6f;
}

static int try_spawn_player(Game *game) {
    Tank player;
    player.alive = 1;
    player.is_player = 1;
    player.x = tile_center_x(6);
    player.y = tile_center_y(10);
    player.size = PLAYER_SIZE;
    player.speed = 52.0f + game->player_star * 4.0f;
    player.reload = 0.0f;
    player.invul_timer = 2.0f;
    player.spawn_flash = 0.8f;
    player.ai_timer = 0.0f;
    player.shoot_timer = 0.0f;
    player.dir = DIR_UP;
    player.kind = ENEMY_BASIC;
    player.hp = 1;
    player.drop_powerup = 0;

    if (!tank_can_move_to(game, &player, player.x, player.y)) {
        return 0;
    }

    game->player = player;
    return 1;
}

static void try_spawn_enemy(Game *game) {
    static const int spawn_cols[3] = {0, 6, 12};
    int slot = -1;
    int i;
    int pick;
    Tank enemy;

    if (count_active_enemies(game) >= MAX_ENEMIES || game->enemies_spawned >= game->total_enemies) {
        return;
    }

    for (i = 0; i < MAX_ENEMIES; ++i) {
        if (!game->enemies[i].alive) {
            slot = i;
            break;
        }
    }

    if (slot < 0) {
        return;
    }

    pick = spawn_cols[(game->enemies_spawned + irand_range(0, 2)) % 3];
    memset(&enemy, 0, sizeof(enemy));
    enemy.alive = 1;
    enemy.is_player = 0;
    enemy.x = tile_center_x(pick);
    enemy.y = tile_center_y(0);
    enemy.size = ENEMY_SIZE;
    enemy.dir = DIR_DOWN;
    enemy.spawn_flash = 0.8f;
    enemy.ai_timer = frand_range(0.3f, 0.8f);
    enemy.shoot_timer = frand_range(0.8f, 1.5f);
    enemy.drop_powerup = ((game->enemies_spawned + 1) % 5) == 0;
    enemy.kind = choose_enemy_kind_for_spawn(game);
    set_enemy_stats(&enemy);

    if (!tank_can_move_to(game, &enemy, enemy.x, enemy.y)) {
        return;
    }

    game->enemies[slot] = enemy;
    game->enemies_spawned += 1;
    game->enemy_kind_spawned[enemy.kind] += 1;
}

static void load_stage(Game *game, int stage_index) {
    const StageDefinition *stage;
    int row;
    int col;

    stage_index = clamp_stage_index(stage_index);
    stage = get_stage_definition(stage_index);
    clear_entities(game);
    game->stage_index = stage_index;
    game->selected_stage = stage_index;
    game->base_alive = 1;
    game->paused = 0;
    game->scene = SCENE_PLAYING;
    game->stage_timer = 0.0f;
    game->spawn_timer = 0.3f;
    game->respawn_timer = 0.0f;
    game->enemies_spawned = 0;
    game->enemies_destroyed = 0;
    memset(game->enemy_kind_spawned, 0, sizeof(game->enemy_kind_spawned));
    game->total_enemies = stage->enemy_count;

    for (row = 0; row < MAP_H; ++row) {
        for (col = 0; col < MAP_W; ++col) {
            char c = stage->rows[row][col];
            if (c == 'B') {
                game->map[row][col] = TILE_BRICK;
            } else if (c == 'S') {
                game->map[row][col] = TILE_STEEL;
            } else if (c == 'W') {
                game->map[row][col] = TILE_WATER;
            } else if (c == 'G') {
                game->map[row][col] = TILE_GRASS;
            } else {
                game->map[row][col] = TILE_EMPTY;
            }
        }
    }

    if (!try_spawn_player(game)) {
        game->respawn_timer = 0.5f;
    }
}

void return_to_title(Game *game) {
    clear_entities(game);
    game->scene = SCENE_TITLE;
    game->paused = 0;
    game->base_alive = 1;
}

void start_campaign(Game *game, int start_stage) {
    game->score = 0;
    game->lives = 3;
    game->player_star = 0;
    load_stage(game, clamp_stage_index(start_stage));
}

static void choose_enemy_direction(Game *game, Tank *enemy) {
    Direction options[4] = {DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT};
    int best_score = -100000;
    Direction best_dir = enemy->dir;
    int i;
    float target_x = game->base_alive ? tile_center_x(6) : game->player.x;
    float target_y = game->base_alive ? tile_center_y(12) : game->player.y;

    for (i = 0; i < 4; ++i) {
        int score = irand_range(0, 30);
        float nx = enemy->x;
        float ny = enemy->y;
        Tank probe = *enemy;

        if (options[i] == DIR_UP) {
            ny -= TILE_SIZE;
        } else if (options[i] == DIR_DOWN) {
            ny += TILE_SIZE;
        } else if (options[i] == DIR_LEFT) {
            nx -= TILE_SIZE;
        } else {
            nx += TILE_SIZE;
        }

        probe.dir = options[i];
        if (!tank_can_move_to(game, &probe, nx, ny)) {
            score -= 80;
        }

        if (options[i] == DIR_UP && target_y < enemy->y) {
            score += 30;
        }
        if (options[i] == DIR_DOWN && target_y > enemy->y) {
            score += 30;
        }
        if (options[i] == DIR_LEFT && target_x < enemy->x) {
            score += 30;
        }
        if (options[i] == DIR_RIGHT && target_x > enemy->x) {
            score += 30;
        }

        if ((enemy->dir == DIR_UP && options[i] == DIR_DOWN) ||
            (enemy->dir == DIR_DOWN && options[i] == DIR_UP) ||
            (enemy->dir == DIR_LEFT && options[i] == DIR_RIGHT) ||
            (enemy->dir == DIR_RIGHT && options[i] == DIR_LEFT)) {
            score -= 12;
        }

        if (score > best_score) {
            best_score = score;
            best_dir = options[i];
        }
    }

    enemy->dir = best_dir;
}

static void autoplayer_input(Game *game) {
    int i;
    float best_dist = 99999.0f;
    Tank *target = NULL;
    memset(&game->input, 0, sizeof(game->input));

    for (i = 0; i < MAX_ENEMIES; ++i) {
        if (!game->enemies[i].alive || game->enemies[i].spawn_flash > 0.0f) {
            continue;
        }
        {
            float dx = game->enemies[i].x - game->player.x;
            float dy = game->enemies[i].y - game->player.y;
            float dist = fabsf(dx) + fabsf(dy);
            if (dist < best_dist) {
                best_dist = dist;
                target = &game->enemies[i];
            }
        }
    }

    game->auto_move_timer -= FIXED_DT;
    game->auto_fire_timer -= FIXED_DT;
    if (game->auto_fire_timer <= 0.0f) {
        game->input.fire_down = 1;
        game->auto_fire_timer = 0.1f;
    }

    if (target != NULL) {
        float dx = target->x - game->player.x;
        float dy = target->y - game->player.y;
        if (fabsf(dx) > fabsf(dy)) {
            game->auto_dir = dx < 0 ? DIR_LEFT : DIR_RIGHT;
        } else {
            game->auto_dir = dy < 0 ? DIR_UP : DIR_DOWN;
        }
    } else if (game->auto_move_timer <= 0.0f) {
        game->auto_dir = (Direction) irand_range(0, 3);
        game->auto_move_timer = 0.7f;
    }

    if (game->auto_dir == DIR_UP) {
        game->input.up = 1;
    } else if (game->auto_dir == DIR_DOWN) {
        game->input.down = 1;
    } else if (game->auto_dir == DIR_LEFT) {
        game->input.left = 1;
    } else {
        game->input.right = 1;
    }
}

static void update_player(Game *game, float dt) {
    Direction wanted;
    Tank *player = &game->player;

    if (!player->alive) {
        return;
    }

    player->reload = player->reload > 0.0f ? player->reload - dt : 0.0f;
    player->invul_timer = player->invul_timer > 0.0f ? player->invul_timer - dt : 0.0f;
    player->spawn_flash = player->spawn_flash > 0.0f ? player->spawn_flash - dt : 0.0f;
    player->speed = 52.0f + game->player_star * 4.0f;

    wanted = player->dir;
    if (game->input.up) {
        wanted = DIR_UP;
    } else if (game->input.down) {
        wanted = DIR_DOWN;
    } else if (game->input.left) {
        wanted = DIR_LEFT;
    } else if (game->input.right) {
        wanted = DIR_RIGHT;
    }

    if (game->input.up || game->input.down || game->input.left || game->input.right) {
        if (player->dir != wanted) {
            player->dir = wanted;
        } else {
            try_move_tank(game, player, dt);
        }
    }

    if (game->input.fire_down) {
        fire_tank(game, player, BULLET_PLAYER);
    }
}

static void update_enemies(Game *game, float dt) {
    int i;
    for (i = 0; i < MAX_ENEMIES; ++i) {
        Tank *enemy = &game->enemies[i];
        if (!enemy->alive) {
            continue;
        }
        enemy->reload = enemy->reload > 0.0f ? enemy->reload - dt : 0.0f;
        enemy->spawn_flash = enemy->spawn_flash > 0.0f ? enemy->spawn_flash - dt : 0.0f;

        if (enemy->spawn_flash > 0.0f) {
            continue;
        }

        enemy->ai_timer -= dt;
        enemy->shoot_timer -= dt;
        if (enemy->ai_timer <= 0.0f) {
            choose_enemy_direction(game, enemy);
            enemy->ai_timer = frand_range(0.35f, 0.9f);
        }

        if (!try_move_tank(game, enemy, dt)) {
            choose_enemy_direction(game, enemy);
            enemy->ai_timer = frand_range(0.2f, 0.5f);
        }

        if (enemy->shoot_timer <= 0.0f) {
            int aligned_x = fabsf(enemy->x - game->player.x) < 6.0f;
            int aligned_y = fabsf(enemy->y - game->player.y) < 6.0f;
            if (aligned_x || aligned_y || rand() % 100 < 30) {
                fire_tank(game, enemy, BULLET_ENEMY);
            }
            enemy->shoot_timer = frand_range(0.5f, 1.25f);
        }
    }
}

static void handle_powerup_pickup(Game *game, Powerup *powerup) {
    if (powerup->type == POWER_SHIELD) {
        game->player.invul_timer = 8.0f;
    } else if (powerup->type == POWER_BOMB) {
        int i;
        for (i = 0; i < MAX_ENEMIES; ++i) {
            if (game->enemies[i].alive) {
                destroy_enemy(game, &game->enemies[i]);
            }
        }
    } else if (game->player_star < 2) {
        game->player_star += 1;
    }

    powerup->alive = 0;
    spawn_explosion(game, game->player.x, game->player.y, 0);
}

static void damage_enemy(Game *game, Tank *enemy) {
    enemy->hp -= 1;
    spawn_explosion(game, enemy->x, enemy->y, 0);
    if (enemy->hp <= 0) {
        destroy_enemy(game, enemy);
    }
}

static void destroy_brick_or_steel(Game *game, int row, int col, Bullet *bullet) {
    TileType tile = game->map[row][col];
    if (tile == TILE_BRICK) {
        game->map[row][col] = TILE_EMPTY;
        spawn_explosion(game, tile_center_x(col), tile_center_y(row), 0);
        bullet->alive = 0;
    } else if (tile == TILE_STEEL) {
        if (bullet->owner == BULLET_PLAYER && game->player_star >= 2) {
            game->map[row][col] = TILE_EMPTY;
            spawn_explosion(game, tile_center_x(col), tile_center_y(row), 0);
        } else {
            spawn_explosion(game, bullet->x, bullet->y, 0);
        }
        bullet->alive = 0;
    }
}

static void update_bullets(Game *game, float dt) {
    int i;

    for (i = 0; i < MAX_BULLETS; ++i) {
        Bullet *bullet = &game->bullets[i];
        int row;
        int col;

        if (!bullet->alive) {
            continue;
        }

        bullet->ttl -= dt;
        bullet->x += bullet->vx * dt;
        bullet->y += bullet->vy * dt;
        if (bullet->ttl <= 0.0f ||
            bullet->x < BOARD_X - 4 || bullet->y < BOARD_Y - 4 ||
            bullet->x > BOARD_X + BOARD_W + 4 || bullet->y > BOARD_Y + BOARD_H + 4) {
            bullet->alive = 0;
            continue;
        }

        row = world_to_row(bullet->y);
        col = world_to_col(bullet->x);
        if (row >= 0 && row < MAP_H && col >= 0 && col < MAP_W) {
            if (is_base_tile(col, row) && game->base_alive) {
                game->base_alive = 0;
                spawn_explosion(game, tile_center_x(col), tile_center_y(row), 1);
                bullet->alive = 0;
                continue;
            }
            if (game->map[row][col] == TILE_BRICK || game->map[row][col] == TILE_STEEL) {
                destroy_brick_or_steel(game, row, col, bullet);
                continue;
            }
        }

        if (bullet->owner == BULLET_PLAYER) {
            int e;
            for (e = 0; e < MAX_ENEMIES && bullet->alive; ++e) {
                Tank *enemy = &game->enemies[e];
                if (!enemy->alive || enemy->spawn_flash > 0.0f) {
                    continue;
                }
                if (rects_overlap(rect_from_center(bullet->x, bullet->y, BULLET_SIZE),
                                  rect_from_center(enemy->x, enemy->y, enemy->size))) {
                    damage_enemy(game, enemy);
                    bullet->alive = 0;
                }
            }
        } else if (game->player.alive && game->player.spawn_flash <= 0.0f) {
            if (rects_overlap(rect_from_center(bullet->x, bullet->y, BULLET_SIZE),
                              rect_from_center(game->player.x, game->player.y, game->player.size))) {
                if (game->player.invul_timer <= 0.0f) {
                    kill_player(game);
                } else {
                    spawn_explosion(game, bullet->x, bullet->y, 0);
                }
                bullet->alive = 0;
            }
        }
    }

    for (i = 0; i < MAX_BULLETS; ++i) {
        int j;
        if (!game->bullets[i].alive) {
            continue;
        }
        for (j = i + 1; j < MAX_BULLETS; ++j) {
            if (!game->bullets[j].alive || game->bullets[i].owner == game->bullets[j].owner) {
                continue;
            }
            if (rects_overlap(rect_from_center(game->bullets[i].x, game->bullets[i].y, BULLET_SIZE),
                              rect_from_center(game->bullets[j].x, game->bullets[j].y, BULLET_SIZE))) {
                spawn_explosion(game, (game->bullets[i].x + game->bullets[j].x) * 0.5f,
                                (game->bullets[i].y + game->bullets[j].y) * 0.5f, 0);
                game->bullets[i].alive = 0;
                game->bullets[j].alive = 0;
                break;
            }
        }
    }
}

static void update_powerups(Game *game, float dt) {
    int i;

    if (!game->player.alive) {
        for (i = 0; i < MAX_POWERUPS; ++i) {
            if (game->powerups[i].alive) {
                game->powerups[i].ttl -= dt;
                if (game->powerups[i].ttl <= 0.0f) {
                    game->powerups[i].alive = 0;
                }
            }
        }
        return;
    }

    for (i = 0; i < MAX_POWERUPS; ++i) {
        Powerup *powerup = &game->powerups[i];
        if (!powerup->alive) {
            continue;
        }
        powerup->ttl -= dt;
        if (powerup->ttl <= 0.0f) {
            powerup->alive = 0;
            continue;
        }
        if (rects_overlap(rect_from_center(powerup->x, powerup->y, 10.0f),
                          rect_from_center(game->player.x, game->player.y, game->player.size))) {
            handle_powerup_pickup(game, powerup);
        }
    }
}

static void update_explosions(Game *game, float dt) {
    int i;
    for (i = 0; i < MAX_EXPLOSIONS; ++i) {
        if (!game->explosions[i].alive) {
            continue;
        }
        game->explosions[i].timer -= dt;
        if (game->explosions[i].timer <= 0.0f) {
            game->explosions[i].alive = 0;
        }
    }
}

static TileType editor_brush_from_index(int index) {
    if (index == 1) {
        return TILE_BRICK;
    }
    if (index == 2) {
        return TILE_STEEL;
    }
    if (index == 3) {
        return TILE_GRASS;
    }
    if (index == 4) {
        return TILE_WATER;
    }
    return TILE_EMPTY;
}

static void paint_custom_stage_at(Game *game, int mouse_x, int mouse_y) {
    int col;
    int row;

    if (!point_in_rect(mouse_x, mouse_y, BOARD_X, BOARD_Y, BOARD_W, BOARD_H)) {
        return;
    }

    col = (mouse_x - BOARD_X) / TILE_SIZE;
    row = (mouse_y - BOARD_Y) / TILE_SIZE;
    set_custom_stage_tile(row, col, game->editor_brush);
}

static void update_editor(Game *game, float dt) {
    int i;
    static const EnemyKind ENEMY_ROWS[3] = {ENEMY_BASIC, ENEMY_FAST, ENEMY_ARMOR};

    game->global_time += dt;

    if (game->input.clear_pressed) {
        reset_custom_stage();
    }
    if (game->input.enter_pressed) {
        start_campaign(game, get_custom_stage_index());
        return;
    }

    if (game->input.mouse_left_pressed) {
        for (i = 0; i < 5; ++i) {
            int swatch_y = EDITOR_SWATCH_Y + i * EDITOR_SWATCH_GAP;
            if (point_in_rect(game->input.mouse_x,
                              game->input.mouse_y,
                              EDITOR_SWATCH_X,
                              swatch_y,
                              EDITOR_SWATCH_SIZE,
                              EDITOR_SWATCH_SIZE)) {
                game->editor_brush = editor_brush_from_index(i);
                return;
            }
        }

        for (i = 0; i < 3; ++i) {
            int enemy_y = EDITOR_ENEMY_Y + i * EDITOR_ENEMY_GAP;
            if (point_in_rect(game->input.mouse_x,
                              game->input.mouse_y,
                              EDITOR_ENEMY_MINUS_X,
                              enemy_y,
                              EDITOR_ENEMY_BUTTON_W,
                              EDITOR_ENEMY_BUTTON_H)) {
                adjust_custom_enemy_count(ENEMY_ROWS[i], -1);
                return;
            }
            if (point_in_rect(game->input.mouse_x,
                              game->input.mouse_y,
                              EDITOR_ENEMY_PLUS_X,
                              enemy_y,
                              EDITOR_ENEMY_BUTTON_W,
                              EDITOR_ENEMY_BUTTON_H)) {
                adjust_custom_enemy_count(ENEMY_ROWS[i], 1);
                return;
            }
        }

        if (point_in_rect(game->input.mouse_x,
                          game->input.mouse_y,
                          EDITOR_PLAY_X,
                          EDITOR_PLAY_Y,
                          EDITOR_PLAY_W,
                          EDITOR_BUTTON_H)) {
            start_campaign(game, get_custom_stage_index());
            return;
        }
        if (point_in_rect(game->input.mouse_x,
                          game->input.mouse_y,
                          EDITOR_CLEAR_X,
                          EDITOR_CLEAR_Y,
                          EDITOR_CLEAR_W,
                          EDITOR_BUTTON_H)) {
            reset_custom_stage();
            return;
        }
        if (point_in_rect(game->input.mouse_x,
                          game->input.mouse_y,
                          EDITOR_BACK_X,
                          EDITOR_BACK_Y,
                          EDITOR_BACK_W,
                          EDITOR_BUTTON_H)) {
            return_to_title(game);
            game->selected_stage = get_custom_stage_index();
            return;
        }
    }

    if (game->input.mouse_left_down) {
        paint_custom_stage_at(game, game->input.mouse_x, game->input.mouse_y);
    }
}

static void update_playing(Game *game, float dt) {
    game->global_time += dt;
    if (game->autoplay && game->player.alive) {
        autoplayer_input(game);
    }

    if (game->paused) {
        return;
    }

    if (game->player.alive) {
        update_player(game, dt);
    } else {
        game->respawn_timer -= dt;
        if (game->lives > 0) {
            if (game->respawn_timer <= 0.0f && !try_spawn_player(game)) {
                game->respawn_timer = 0.5f;
            }
        } else if (game->respawn_timer <= 0.0f) {
            game->scene = SCENE_GAME_OVER;
            game->stage_timer = 0.0f;
        }
    }

    game->spawn_timer -= dt;
    if (game->spawn_timer <= 0.0f) {
        try_spawn_enemy(game);
        game->spawn_timer = frand_range(1.0f, 1.8f);
    }

    update_enemies(game, dt);
    update_bullets(game, dt);
    update_powerups(game, dt);
    update_explosions(game, dt);

    if (!game->base_alive) {
        game->stage_timer += dt;
        if (game->stage_timer > 1.2f) {
            game->scene = SCENE_GAME_OVER;
            game->stage_timer = 0.0f;
        }
        return;
    }

    if (game->enemies_destroyed >= game->total_enemies && count_active_enemies(game) == 0) {
        game->scene = SCENE_STAGE_CLEAR;
        game->stage_timer = 1.8f;
    }
}

static void update_title(Game *game, float dt) {
    game->global_time += dt;
    if (game->input.mouse_left_pressed) {
        int stage_count = get_stage_count();
        int i;

        for (i = 0; i < stage_count; ++i) {
            if (point_in_rect(game->input.mouse_x,
                              game->input.mouse_y,
                              title_stage_button_x(i),
                              TITLE_STAGE_Y,
                              TITLE_STAGE_W,
                              TITLE_STAGE_H)) {
                game->selected_stage = i;
                return;
            }
        }

        if (point_in_rect(game->input.mouse_x,
                          game->input.mouse_y,
                          TITLE_PLAY_X,
                          TITLE_PLAY_Y,
                          TITLE_PLAY_W,
                          TITLE_BUTTON_H)) {
            start_campaign(game, game->selected_stage);
            return;
        }
        if (point_in_rect(game->input.mouse_x,
                          game->input.mouse_y,
                          TITLE_STYLE_X,
                          TITLE_STYLE_Y,
                          TITLE_STYLE_W,
                          TITLE_BUTTON_H)) {
            game->scene = SCENE_SETTINGS;
            return;
        }
        if (stage_is_custom(game->selected_stage) &&
            point_in_rect(game->input.mouse_x,
                          game->input.mouse_y,
                          TITLE_EDITOR_X,
                          TITLE_EDITOR_Y,
                          TITLE_EDITOR_W,
                          TITLE_BUTTON_H)) {
            game->scene = SCENE_EDITOR;
        }
    }
}

static void update_settings(Game *game, float dt) {
    int i;

    game->global_time += dt;

    if (!game->input.mouse_left_pressed) {
        return;
    }

    for (i = 0; i < THEME_TOTAL; ++i) {
        if (point_in_rect(game->input.mouse_x,
                          game->input.mouse_y,
                          SETTINGS_CARD_X,
                          settings_card_y(i),
                          SETTINGS_CARD_W,
                          SETTINGS_CARD_H)) {
            game->background_theme = (BackgroundTheme) i;
            return;
        }
    }

    if (point_in_rect(game->input.mouse_x,
                      game->input.mouse_y,
                      SETTINGS_BACK_X,
                      SETTINGS_BACK_Y,
                      SETTINGS_BACK_W,
                      TITLE_BUTTON_H)) {
        game->scene = SCENE_TITLE;
    }
}

static void update_stage_clear(Game *game, float dt) {
    update_explosions(game, dt);
    game->global_time += dt;
    game->stage_timer -= dt;
    if (game->stage_timer <= 0.0f) {
        if (stage_is_custom(game->stage_index) || game->stage_index + 1 >= get_custom_stage_index()) {
            game->scene = SCENE_WIN;
            game->stage_timer = 0.0f;
        } else {
            load_stage(game, game->stage_index + 1);
        }
    }
}

static void update_end_scene(Game *game, float dt) {
    update_explosions(game, dt);
    game->global_time += dt;
    game->stage_timer += dt;
}

void update_game(Game *game, float dt) {
    if (game->scene == SCENE_TITLE) {
        update_title(game, dt);
    } else if (game->scene == SCENE_SETTINGS) {
        update_settings(game, dt);
    } else if (game->scene == SCENE_EDITOR) {
        update_editor(game, dt);
    } else if (game->scene == SCENE_PLAYING) {
        update_playing(game, dt);
    } else if (game->scene == SCENE_STAGE_CLEAR) {
        update_stage_clear(game, dt);
    } else {
        update_end_scene(game, dt);
    }
}

void reset_edge_input(Game *game) {
    game->input.enter_pressed = 0;
    game->input.pause_pressed = 0;
    game->input.menu_prev_pressed = 0;
    game->input.menu_next_pressed = 0;
    game->input.editor_pressed = 0;
    game->input.clear_pressed = 0;
    game->input.mouse_left_pressed = 0;
}

void handle_key(Game *game, SDL_Keycode key, int down) {
    if (key == SDLK_UP || key == SDLK_w) {
        game->input.up = down;
    } else if (key == SDLK_DOWN || key == SDLK_s) {
        game->input.down = down;
    } else if (key == SDLK_LEFT || key == SDLK_a) {
        game->input.left = down;
        if (down) {
            game->input.menu_prev_pressed = 1;
        }
    } else if (key == SDLK_RIGHT || key == SDLK_d) {
        game->input.right = down;
        if (down) {
            game->input.menu_next_pressed = 1;
        }
    } else if (key == SDLK_SPACE || key == SDLK_j) {
        game->input.fire_down = down;
    } else if (down && key == SDLK_RETURN) {
        game->input.enter_pressed = 1;
    } else if (down && key == SDLK_e) {
        game->input.editor_pressed = 1;
    } else if (down && key == SDLK_c) {
        game->input.clear_pressed = 1;
    } else if (down && key == SDLK_p) {
        game->input.pause_pressed = 1;
    } else if (down && key == SDLK_ESCAPE) {
        if (game->scene == SCENE_EDITOR) {
            return_to_title(game);
            game->selected_stage = get_custom_stage_index();
        } else if (game->scene == SCENE_SETTINGS) {
            game->scene = SCENE_TITLE;
        } else {
            game->running = 0;
        }
    }
}

void init_game(Game *game, SDL_Window *window, SDL_Renderer *renderer, int smoke_test) {
    memset(game, 0, sizeof(*game));
    game->window = window;
    game->renderer = renderer;
    game->scene = SCENE_TITLE;
    game->running = 1;
    game->smoke_test = smoke_test;
    game->autoplay = smoke_test;
    game->selected_stage = 0;
    game->editor_brush = TILE_BRICK;
    game->background_theme = THEME_CLASSIC;
    game->auto_dir = DIR_UP;
    game->auto_move_timer = 0.4f;
    game->auto_fire_timer = 0.0f;
    reset_custom_stage();
}
