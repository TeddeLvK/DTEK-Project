// main.c - Theodor Laséen Kuhlström: game loop, input handling, lock delay, scoring
// Jens Fochsen: hardware register mapping (UART, switches, button), terminal output

#include <stdint.h>
#include "tetris.h"
#include "display.h"

#define UART_REG (*(volatile uint32_t *)0x04000040)
#define SW_REG (*(volatile uint32_t *)0x04000010)
#define BTN_REG (*(volatile uint32_t *)0x040000d0)

#define BTN_LEFT (1 << 0)
#define BTN_RIGHT (1 << 1)
#define BTN_ROTATE (1 << 2)
#define BTN_DOWN (1 << 3)
#define BTN_DROP (1 << 4)
#define BTN_HOLD (1 << 5)
#define BTN_START (1 << 6)

#define LOCK_DELAY_MAX 1000
#define LOCK_DELAY_STEP 100

static uint32_t ticks_ms = 0;

void print_credits_to_terminal(void)
{
    const char *str =
        "      _____  ___  _____  ___  ___  ___ \r\n"
        "     |_   _|| __||_   _|| _ \\|_ _|/ __|\r\n"
        "       | |  | _|   | |  |   / | | \\__ \\\r\n"
        "       |_|  |___|  |_|  |_|_\\|___||___/\r\n"
        "\r\n"
        "          By Theodor LvK and Jens F\r\n"
        "         [GAME IS RUNNING ON MONITOR]\r\n"
        "\r\n"
        "  --------------- CONTROLS ---------------\r\n"
        "  SW0 (1st right) : Move Left\r\n"
        "  SW1 (2nd right) : Move Right\r\n"
        "  SW2 / BUTTON    : Rotate\r\n"
        "  SW3 (4th right) : Soft Drop (1 row)\r\n"
        "  SW4 (5th right) : Hard Drop\r\n"
        "  SW5 (6th right) : Hold Piece\r\n"
        "  SW6 / BUTTON    : Restart (Game Over)\r\n"
        "  ----------------------------------------\r\n";
    while (*str)
    {
        UART_REG = *str++;
    }
}

uint32_t get_time_ms(void)
{
    return ticks_ms;
}

int main(void)
{
    volatile int *VGA_DMA = (volatile int *)0x04000100;
    VGA_DMA[3] = VGA_DMA[3] | (1 << 2);
    VGA_DMA[1] = 0x08000000;
    VGA_DMA[0] = 0;
    while (VGA_DMA[3] & 1);

    display_init();
    tetris_init();
    print_credits_to_terminal();

    uint32_t last_drop = get_time_ms();
    int lock_timer = 0;
    int current_lock_limit = LOCK_DELAY_MAX;
    uint32_t now;
    uint32_t last_sw = SW_REG;
    uint32_t last_btn = BTN_REG & 1;

    while (1)
    {
        uint32_t sw = SW_REG;
        uint32_t sw_changed = sw ^ last_sw;
        last_sw = sw;

        uint32_t btn = BTN_REG & 1;
        uint32_t btn_pressed = btn & ~last_btn;
        last_btn = btn;

        int dx = 0, dy = 0, rot = 0, hard_drop = 0, hold = 0;

        if (game_over)
        {
            if ((sw_changed & BTN_START) || btn_pressed)
            {
                tetris_seed(ticks_ms + 1);
                tetris_init();
                last_drop = get_time_ms();
                lock_timer = 0;
                current_lock_limit = LOCK_DELAY_MAX;
            }
            display_clear();
            tetris_draw();
            display_update();
            ticks_ms += 20;
            continue;
        }

        if (sw_changed & BTN_LEFT)
            dx = -1;
        if (sw_changed & BTN_RIGHT)
            dx = 1;
        if ((sw_changed & BTN_ROTATE) || btn_pressed)
            rot = 1;
        if (sw_changed & BTN_DOWN)
            dy = 1;
        if (sw_changed & BTN_DROP)
            hard_drop = 1;
        if (sw_changed & BTN_HOLD)
            hold = 1;

        int drop_delay = 550 - (level * 35);
        if (drop_delay < 60)
            drop_delay = 60;

        now = get_time_ms();

        int is_touching_bottom = check_collision(current_x, current_y + 1, current_rotation);

        if (is_touching_bottom)
        {
            lock_timer += 20;
            if (lock_timer >= current_lock_limit && dx == 0 && rot == 0)
            {
                dy = 1;
                lock_timer = 0;
            }
        }
        else
        {
            lock_timer = 0;
            current_lock_limit = LOCK_DELAY_MAX;
            if ((int)(now - last_drop) > drop_delay)
            {
                dy = 1;
                last_drop = now;
            }
        }

        if (dx != 0 || dy != 0 || rot != 0 || hard_drop != 0 || hold != 0)
        {
            int old_x = current_x;
            int old_rot = current_rotation;
            int old_piece = current_piece;

            int action_performed = 0;
            if (hold && can_hold)
            {
                if (held_piece == -1)
                {
                    held_piece = current_piece;
                    current_piece = next_piece;
                    next_piece = get_random_piece();
                }
                else
                {
                    int temp = current_piece;
                    current_piece = held_piece;
                    held_piece = temp;
                }
                current_x = 4;
                current_y = 0;
                current_rotation = 0;
                can_hold = 0;

                if (check_collision(current_x, current_y, current_rotation))
                {
                    game_over = 1;
                }
                action_performed = 1;
            }
            else
            {
                if (rot)
                {
                    try_rotation();
                }

                if (dx != 0)
                {
                    if (!check_collision(current_x + dx, current_y, current_rotation))
                    {
                        current_x += dx;
                    }
                }

                if (hard_drop)
                {
                    while (!check_collision(current_x, current_y + 1, current_rotation))
                    {
                        current_y++;
                    }
                    merge_piece();
                    score += 10;
                    clear_lines();
                    if (score > high_score)
                        high_score = score;

                    current_y = 0;
                    current_x = 4;
                    current_piece = next_piece;
                    next_piece = get_random_piece();
                    current_rotation = 0;
                    can_hold = 1;

                    if (check_collision(current_x, current_y, current_rotation))
                    {
                        game_over = 1;
                    }
                    action_performed = 1;
                }
                else if (dy != 0)
                {
                    if (!check_collision(current_x, current_y + 1, current_rotation))
                    {
                        current_y++;
                    }
                    else
                    {
                        merge_piece();
                        score += 10;
                        clear_lines();
                        if (score > high_score)
                            high_score = score;

                        current_y = 0;
                        current_x = 4;
                        current_piece = next_piece;
                        next_piece = get_random_piece();
                        current_rotation = 0;
                        can_hold = 1;

                        if (check_collision(current_x, current_y, current_rotation))
                        {
                            game_over = 1;
                        }
                        action_performed = 1;
                    }
                }
            }

            if (hard_drop || action_performed || current_piece != old_piece)
            {
                last_drop = now;
                lock_timer = 0;
                current_lock_limit = LOCK_DELAY_MAX;
            }
            else
            {
                int still_touching = check_collision(current_x, current_y + 1, current_rotation);
                if (!still_touching)
                {
                    lock_timer = 0;
                    current_lock_limit = LOCK_DELAY_MAX;
                    last_drop = now;
                }
                else if (is_touching_bottom && (current_x != old_x || current_rotation != old_rot))
                {
                    lock_timer = 0;
                    current_lock_limit -= LOCK_DELAY_STEP;
                    if (current_lock_limit < 0)
                    {
                        current_lock_limit = 0;
                    }
                }
            }
        }

        display_clear();
        tetris_draw();
        display_update();

        int delay = 20000;
        while (delay--)
            __asm__ volatile("nop");
        ticks_ms += 20;
    }
    return 0;
}
