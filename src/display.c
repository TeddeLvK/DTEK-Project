// display.c - Theodor Laséen Kuhlström: VGA framebuffer, HUD, previews, game-over animation
// Jens Fochsen: 7-segment display driver, color palette, screen layout

#include "display.h"
#include "tetris.h"

#define VGA_BASE ((volatile uint8_t *)0x08000000)
#define HEX_BASE 0x04000050
#define SCREEN_W 320
#define SCREEN_H 240
#define CELL_SIZE 10
#define OFFSET_X 110
#define OFFSET_Y 20
#define HUD_X 224
#define LEFT_X 30
#define NEXT_Y 68
#define HOLD_Y 146

uint8_t display_buffer[32][128];

static uint32_t prev_score = 0xFFFFFFFF;
static uint32_t prev_high = 0xFFFFFFFF;
static int prev_level = -1;
static int prev_lines = -1;
static int prev_next = -2;
static int prev_held = -2;
static int prev_game_over = 0;
static uint32_t anim_seed = 0x12345678;

static const uint8_t piece_colors[9] = {
    0x00,
    0x1F,
    0xFC,
    0xE3,
    0x0B,
    0xEC,
    0x1C,
    0xE0,
    0x49
};

static const uint8_t hex_digits[10] = {
    0xC0, 0xF9, 0xA4, 0xB0, 0x99,
    0x92, 0x82, 0xF8, 0x80, 0x90
};

static uint32_t anim_rand(void) {
    anim_seed = anim_seed * 1103515245u + 12345u;
    return (anim_seed >> 16) & 0x7FFF;
}

static void anim_delay(int count) {
    while (count--) {
        __asm__ volatile("nop");
    }
}

static void update_seven_seg(uint32_t val) {
    for (int i = 0; i < 6; i++) {
        volatile uint32_t *reg = (volatile uint32_t *)(HEX_BASE + i * 0x10);
        *reg = hex_digits[val % 10];
        val /= 10;
    }
}

static void vga_plot(int x, int y, uint8_t color) {
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
    VGA_BASE[y * SCREEN_W + x] = color;
}

static void vga_fill_rect(int x, int y, int w, int h, uint8_t color) {
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            vga_plot(x + dx, y + dy, color);
        }
    }
}

static void vga_draw_box(int x, int y, int w, int h, uint8_t color) {
    for (int dx = 0; dx < w; dx++) {
        vga_plot(x + dx, y, color);
        vga_plot(x + dx, y + h - 1, color);
    }
    for (int dy = 0; dy < h; dy++) {
        vga_plot(x, y + dy, color);
        vga_plot(x + w - 1, y + dy, color);
    }
}

static const uint8_t *get_glyph(char c) {
    static const uint8_t digits[10][7] = {
        {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},
        {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
        {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},
        {0x0E, 0x11, 0x01, 0x06, 0x01, 0x11, 0x0E},
        {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},
        {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
        {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},
        {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
        {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},
        {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}
    };
    static const uint8_t g_A[7] = {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    static const uint8_t g_C[7] = {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E};
    static const uint8_t g_D[7] = {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E};
    static const uint8_t g_E[7] = {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
    static const uint8_t g_G[7] = {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F};
    static const uint8_t g_H[7] = {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    static const uint8_t g_I[7] = {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
    static const uint8_t g_L[7] = {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
    static const uint8_t g_M[7] = {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
    static const uint8_t g_N[7] = {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11};
    static const uint8_t g_O[7] = {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    static const uint8_t g_R[7] = {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
    static const uint8_t g_S[7] = {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
    static const uint8_t g_T[7] = {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
    static const uint8_t g_V[7] = {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04};
    static const uint8_t g_X[7] = {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11};
    if (c >= '0' && c <= '9') return digits[c - '0'];
    switch (c) {
        case 'A': return g_A;
        case 'C': return g_C;
        case 'D': return g_D;
        case 'E': return g_E;
        case 'G': return g_G;
        case 'H': return g_H;
        case 'I': return g_I;
        case 'L': return g_L;
        case 'M': return g_M;
        case 'N': return g_N;
        case 'O': return g_O;
        case 'R': return g_R;
        case 'S': return g_S;
        case 'T': return g_T;
        case 'V': return g_V;
        case 'X': return g_X;
        default: return 0;
    }
}

static void vga_draw_char(int x, int y, char c, uint8_t color) {
    const uint8_t *glyph = get_glyph(c);
    if (!glyph) return;
    for (int row = 0; row < 7; row++) {
        uint8_t bits = glyph[row];
        for (int col = 0; col < 5; col++) {
            if (bits & (1 << (4 - col))) {
                vga_plot(x + col, y + row, color);
            }
        }
    }
}

static void vga_draw_char_scaled(int x, int y, char c, uint8_t color, int scale) {
    const uint8_t *glyph = get_glyph(c);
    if (!glyph) return;
    for (int row = 0; row < 7; row++) {
        uint8_t bits = glyph[row];
        for (int col = 0; col < 5; col++) {
            if (bits & (1 << (4 - col))) {
                vga_fill_rect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

static void vga_draw_logo(void) {
    const char *word = "TETRIS";
    const uint8_t colors[6] = {0xE0, 0xEC, 0xFC, 0x1C, 0x1F, 0xE3};
    int x = 18;
    int y = 20;
    for (int i = 0; i < 6; i++) {
        vga_draw_char_scaled(x + i * 12, y, word[i], colors[i], 2);
    }
    vga_fill_rect(18, 37, 70, 1, 0x49);
}

static void vga_draw_text(int x, int y, const char *str, uint8_t color) {
    while (*str) {
        vga_draw_char(x, y, *str++, color);
        x += 6;
    }
}

static void vga_draw_number(int x, int y, uint32_t val, uint8_t color) {
    char buf[12];
    int len = 0;
    if (val == 0) {
        buf[len++] = '0';
    } else {
        while (val > 0 && len < 11) {
            buf[len++] = (char)('0' + (val % 10));
            val /= 10;
        }
    }
    vga_fill_rect(x, y, 84, 7, 0x00);
    for (int i = len - 1; i >= 0; i--) {
        vga_draw_char(x, y, buf[i], color);
        x += 6;
    }
}

static void vga_draw_preview(int x, int y, int piece_id) {
    vga_fill_rect(x + 1, y + 1, 44, 44, 0x00);
    if (piece_id < 0 || piece_id >= 7) return;
    uint16_t shape = pieces[piece_id][0];
    uint8_t color = piece_colors[piece_id + 1];

    int min_r = 4, max_r = -1, min_c = 4, max_c = -1;
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (shape & (1 << (15 - (r * 4 + c)))) {
                if (r < min_r) min_r = r;
                if (r > max_r) max_r = r;
                if (c < min_c) min_c = c;
                if (c > max_c) max_c = c;
            }
        }
    }

    int pw = (max_c - min_c + 1) * 10 - 1;
    int ph = (max_r - min_r + 1) * 10 - 1;
    int start_x = x + (46 - pw) / 2;
    int start_y = y + (46 - ph) / 2;

    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (shape & (1 << (15 - (r * 4 + c)))) {
                vga_fill_rect(start_x + (c - min_c) * 10, start_y + (r - min_r) * 10, 9, 9, color);
            }
        }
    }
}

static void display_draw_grid(uint8_t grid[BOARD_H][BOARD_W]) {
    for (int by = 0; by < 20; by++) {
        for (int bx = 0; bx < 10; bx++) {
            uint8_t cell = grid[by][bx];
            uint8_t color = (cell < 9) ? piece_colors[cell] : 0xFF;
            vga_fill_rect(OFFSET_X + bx * CELL_SIZE, OFFSET_Y + by * CELL_SIZE, CELL_SIZE - 1, CELL_SIZE - 1, color);
        }
    }
}

static void display_draw_board(void) {
    for (int by = 0; by < 20; by++) {
        for (int bx = 0; bx < 10; bx++) {
            uint8_t cell = display_buffer[by][bx * 2];
            uint8_t color = (cell < 9) ? piece_colors[cell] : 0xFF;

            int px = OFFSET_X + bx * CELL_SIZE;
            int py = OFFSET_Y + by * CELL_SIZE;
            for (int dy = 0; dy < CELL_SIZE - 1; dy++) {
                for (int dx = 0; dx < CELL_SIZE - 1; dx++) {
                    vga_plot(px + dx, py + dy, color);
                }
            }
        }
    }
}

static void play_game_over_anim(void) {
    uint8_t anim_board[BOARD_H][BOARD_W];
    anim_seed ^= (score + 1) * 2654435761u;

    for (int y = 0; y < BOARD_H; y++) {
        for (int x = 0; x < BOARD_W; x++) {
            if (board[y][x]) {
                anim_board[y][x] = board[y][x];
            } else {
                anim_board[y][x] = (uint8_t)((anim_rand() % 7) + 1);
            }
        }
    }

    for (int y = BOARD_H - 1; y >= 0; y--) {
        for (int x = 0; x < BOARD_W; x++) {
            uint8_t color = piece_colors[anim_board[y][x]];
            vga_fill_rect(OFFSET_X + x * CELL_SIZE, OFFSET_Y + y * CELL_SIZE, CELL_SIZE - 1, CELL_SIZE - 1, color);
        }
        anim_delay(300000);
    }

    anim_delay(1200000);

    for (int b = 0; b < 3; b++) {
        vga_fill_rect(OFFSET_X, OFFSET_Y, 10 * CELL_SIZE, 20 * CELL_SIZE, 0x00);
        anim_delay(2000000);
        display_draw_grid(anim_board);
        anim_delay(2000000);
    }

    for (int y = 0; y < BOARD_H; y++) {
        vga_fill_rect(OFFSET_X, OFFSET_Y + y * CELL_SIZE, 10 * CELL_SIZE, CELL_SIZE, 0x00);
        anim_delay(300000);
    }
}

static void display_draw_hud(void) {
    if (score != prev_score) {
        vga_draw_number(HUD_X, 38, score, 0xFF);
        update_seven_seg(score);
        prev_score = score;
    }
    if (high_score != prev_high) {
        vga_draw_number(HUD_X, 78, high_score, 0xFF);
        prev_high = high_score;
    }
    if (level != prev_level) {
        vga_draw_number(HUD_X, 118, (uint32_t)level, 0xFF);
        prev_level = level;
    }
    if (total_lines != prev_lines) {
        vga_draw_number(HUD_X, 158, (uint32_t)total_lines, 0xFF);
        prev_lines = total_lines;
    }
    if (next_piece != prev_next) {
        vga_draw_preview(LEFT_X, NEXT_Y, next_piece);
        prev_next = next_piece;
    }
    if (held_piece != prev_held) {
        vga_draw_preview(LEFT_X, HOLD_Y, held_piece);
        prev_held = held_piece;
    }
}

void display_init(void) {
    prev_score = 0xFFFFFFFF;
    prev_high = 0xFFFFFFFF;
    prev_level = -1;
    prev_lines = -1;
    prev_next = -2;
    prev_held = -2;
    prev_game_over = 0;

    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        VGA_BASE[i] = 0x00;
    }
    vga_draw_box(OFFSET_X - 2, OFFSET_Y - 2, 10 * CELL_SIZE + 4, 20 * CELL_SIZE + 4, 0xFF);

    vga_draw_logo();

    vga_draw_text(LEFT_X, NEXT_Y - 12, "NEXT", 0xFC);
    vga_draw_box(LEFT_X, NEXT_Y, 46, 46, 0xFF);

    vga_draw_text(LEFT_X, HOLD_Y - 12, "HOLD", 0xFC);
    vga_draw_box(LEFT_X, HOLD_Y, 46, 46, 0xFF);

    vga_draw_text(HUD_X, 26, "SCORE", 0xFC);
    vga_draw_text(HUD_X, 66, "HIGHSCORE", 0xFC);
    vga_draw_text(HUD_X, 106, "LEVEL", 0xFC);
    vga_draw_text(HUD_X, 146, "LINES", 0xFC);

    update_seven_seg(0);
}

void display_clear(void) {
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 128; x++) {
            display_buffer[y][x] = 0;
        }
    }
}

void display_draw_pixel(int x, int y, int color) {
    if (x < 0 || x >= 128 || y < 0 || y >= 32) return;
    display_buffer[y][x] = (uint8_t)color;
}

void display_update(void) {
    if (game_over) {
        if (!prev_game_over) {
            play_game_over_anim();
            vga_fill_rect(OFFSET_X + 6, OFFSET_Y + 86, 88, 26, 0x00);
            vga_draw_box(OFFSET_X + 6, OFFSET_Y + 86, 88, 26, 0xE0);
            vga_draw_text(OFFSET_X + 23, OFFSET_Y + 96, "GAME OVER", 0xE0);
            prev_game_over = 1;
        }
        display_draw_hud();
        return;
    }

    if (prev_game_over) {
        vga_fill_rect(OFFSET_X, OFFSET_Y, 10 * CELL_SIZE, 20 * CELL_SIZE, 0x00);
        prev_game_over = 0;
    }

    display_draw_board();
    display_draw_hud();
}
