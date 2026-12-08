#define F_CPU 16000000UL

#include "ssd1306_8bit.h"
#include "blocks.h"
#include <time.h>

#define LCD_RST_PIN 18   /* Arduino pin numbering: PB0 */
#define LCD_DC_PIN  17   /* Arduino pin numbering: PB1 */
#define LCD_CS_PIN  16   /* Arduino pin numbering: PB2 */

#define BOARD_HEIGHT    s_displayHeight
#define BOARD_WIDTH             160
#define BOARD_START_OFFSET_X    80
#define BOARD_START_OFFSET_Y    0
#define BOARD_GRID_HEIGHT       15
#define BOARD_GRID_WIDTH        10
#define NEXT_PIECE_OFFSET_X     250
#define NEXT_PIECE_OFFSET_Y     60
#define GRID_TO_ABS_X(x) (BOARD_START_OFFSET_X + TILE_SIZE * x)
#define GRID_TO_ABS_Y(y) (BOARD_START_OFFSET_Y + TILE_SIZE * y)

#define CLEAR_LCD_SCREEN() ssd1306_fillScreen8(RGB_COLOR8(0, 0, 0))

enum mcu_state{
    POWER_ON,
    IN_MENU,
    GAME_RUNNING
};

// MCU Context
enum mcu_state current_mcu_state;

enum game_state{
    RUNNING,
    PAUSED,
    PENDING_NEXT_PIECE,
    CLEARING_ROW,
    SHIFTING_ROW
};

// TETRIS Context
enum game_state current_game_state;
enum block_type board_buffer[10][15];
struct game_piece next_piece, current_piece;
int8_t row_found, col_found;

static void init_lcd(void){
    // Initialize ILI9341 over SPI
    ili9341_240x320_spi_init(LCD_RST_PIN, LCD_CS_PIN, LCD_DC_PIN);
    // ILI9341 drawing API works in normal RGB mode
    ssd1306_setMode(LCD_MODE_NORMAL);
    ili9341_setRotation(0);
    CLEAR_LCD_SCREEN();
}

// GRID DRAWING FUNCTIONS

static void draw_tile_grid(int8_t x, int8_t y, struct rgb_color color){
    // return on invalid board tile
    if ((x >= BOARD_GRID_WIDTH) || (y >= BOARD_GRID_HEIGHT) || (x < 0) || (y < 0)){
        return;
    }
    draw_tile_absolute(GRID_TO_ABS_X(x), GRID_TO_ABS_Y(y), color);
}

static void clear_tile_grid(int8_t x, int8_t y){
    // return on invalid board tile
    if ((x >= BOARD_GRID_WIDTH) || (y >= BOARD_GRID_HEIGHT) || (x < 0) || (y < 0)){
        return;
    }
    // TODO: VERIFY CLEAR COLOR
    ssd1306_setRgbColor8(RGB8_WHITE);
    ssd1306_fillsquare8(GRID_TO_ABS_X(x), GRID_TO_ABS_Y(y), TILE_SIZE);
}

static void draw_row_grid(int8_t y){
    if ((y >= BOARD_GRID_HEIGHT) || (y < 0)){
        return;
    }
    for (uint8_t index_x = 0; index_x < BOARD_GRID_WIDTH; index_x++){
        enum block_type type = board_buffer[index_x][y];
        if (type){ // No need to rerender empty square
            draw_tile_grid(index_x, y, BLOCK_TYPE_TO_RGB_COLOR(type));
        }
    }
}

static void clear_row_grid(int8_t y){
    if ((y >= BOARD_GRID_HEIGHT) || (y < 0)){
        return;
    }
    ssd1306_setRgbColor8(RGB8_WHITE);
    ssd1306_fillRect8(
        GRID_TO_ABS_X(0),
        GRID_TO_ABS_Y(y),
        GRID_TO_ABS_X(BOARD_GRID_WIDTH) - 1,
        GRID_TO_ABS_Y(y + 1) - 1
    );
}

static void draw_game_piece_grid(struct game_piece piece){
    if ((piece.x >= BOARD_GRID_WIDTH) || (piece.y >= BOARD_GRID_HEIGHT) || (piece.x < 0) || (piece.y < 0)){
        return;
    }

    // DRAW BLOCK
    draw_game_piece_absolute(
        GRID_TO_ABS_X(piece.x), GRID_TO_ABS_Y(piece.y),
        BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(piece.type, piece.orientation),
        BLOCK_TYPE_TO_RGB_COLOR(piece.type)
    );
}

static void clear_game_piece_grid(struct game_piece piece){
    if ((piece.x >= BOARD_GRID_WIDTH) || (piece.y >= BOARD_GRID_HEIGHT) || (piece.x < 0) || (piece.y < 0)){
        return;
    }

    // CLEAR BLOCK
    clear_game_piece_absolute(
        GRID_TO_ABS_X(piece.x), GRID_TO_ABS_Y(piece.y),
        BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(piece.type, piece.orientation),
        (struct rgb_color)RGB_WHITE
    );
}

// GAME FUNCTIONS

static void draw_game_screen(void){
    ssd1306_clearScreen8();

    // ssd1306_setRgbColor8(RGB8_WHITE);
    // ssd1306_printFixed8(1, 1, "ILI9341", STYLE_NORMAL);

    // Draw Left Bar
    ssd1306_setRgbColor8(RGB8_BLUE_GREY);
    ssd1306_fillRect8(0, 0, 79, LCD_HEIGHT - 1);

    // Draw Center Column
    ssd1306_setRgbColor8(RGB8_WHITE);
    ssd1306_fillRect8(80, 0, 239, LCD_HEIGHT - 1);

    // Draw Right Bar
    ssd1306_setRgbColor8(RGB8_BLUE_GREY);
    ssd1306_fillRect8(240, 0, 359, LCD_HEIGHT - 1);
}

// Update game state machine
static void set_game_state(enum game_state state){
    current_game_state = state;
}

static inline void init_random_piece(struct game_piece *piece){
    piece->type = (enum block_type)((rand() % L_BLOCK) + 1);
    piece->orientation = 0;
    piece->x = 4;
    piece->y = BOARD_HEIGHT - 1;
}

// Set current piece to next piece. Generate and render random next piece.
static void get_next_piece(void){
    current_piece = next_piece;
    clear_game_piece_absolute(
        NEXT_PIECE_OFFSET_X, NEXT_PIECE_OFFSET_Y,
        BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(next_piece.type, 0),
        (struct rgb_color)RGB_BLUE_GREY
    );
    init_random_piece(&next_piece);
    draw_game_piece_absolute(
        NEXT_PIECE_OFFSET_X, NEXT_PIECE_OFFSET_Y,
        BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(next_piece.type, 0),
        BLOCK_TYPE_TO_RGB_COLOR(next_piece.type)
    );
}

// Adds current piece to board buffer
static void update_board_buffer(void){
    uint16_t block = BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(current_piece.type, current_piece.orientation);
    for (uint8_t index_x = 0; index_x < 4; index_x++){
        for (uint8_t index_y = 0; index_y < 4; index_y++){
            uint8_t bit = index_x + index_y * 4;
            if (block & ((uint16_t)1 << bit)){
                uint8_t board_x = current_piece.x + (3 - index_x);
                uint8_t board_y = current_piece.y - index_y;
                board_buffer[board_x][board_y] = current_piece.type;
            }
        }
    }
}

static bool piece_can_move(enum adposition direction){
    if (direction == DOWN && current_piece.y == 0){
        return false;
    }
    if (direction == LEFT && current_piece.x == 0){
        return false;
    }
    uint16_t block;
    uint8_t orientation = current_piece.orientation;
    int8_t check_offset_x = 0, check_offset_y = 0;
    switch(direction){
        case LEFT:
            check_offset_x = -1;
            break;
        case RIGHT:
            check_offset_x = 1;
            break;
        case DOWN:
            check_offset_y = 1;
            break;
        case AROUND:
            orientation = (current_piece.orientation + 1) % 4;
            break;
    }
    block = BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(current_piece.type, orientation);
    for (uint8_t index_x = 0; index_x < 4; index_x++){
        for (uint8_t index_y = 0; index_y < 4; index_y++){
            uint8_t bit = index_x + index_y * 4;
            if (block & ((uint16_t)1 << bit)){ // we want tile at location
                uint8_t board_x = current_piece.x + (3 - index_x);
                uint8_t board_y = current_piece.y - index_y;
                // check if another tile already at location  
                int8_t checking_x = board_x + check_offset_x;
                int8_t checking_y = board_y + check_offset_y;
                if ((checking_x < 0) ||
                    (checking_y < 0 ) ||
                    (checking_x > BOARD_GRID_WIDTH - 1) ||
                    (checking_y > BOARD_GRID_HEIGHT - 1)){
                    return false;
                }
                else if (board_buffer[checking_x][checking_y] != 0){
                    return false;
                }
            }
        }
    }
    return true;
}

// Determines the symmetric difference between frames to render only whats necessary. 
static void update_and_render_piece_position(enum adposition direction){
    struct rgb_color color = BLOCK_TYPE_TO_RGB_COLOR(current_piece.type);
    uint16_t b2, b1 = BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(current_piece.type, current_piece.orientation);
    switch(direction){
        case UP:
            break;
        case DOWN:
            b2 = BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(current_piece.type, current_piece.orientation);
            b2 = b2 << 4; // Shift Up
            clear_game_piece_absolute(
                GRID_TO_ABS_X(current_piece.x), GRID_TO_ABS_Y(current_piece.y + 1), // Virtual Shift Down
                b2 & ~b1, // Blocks to clear
                (struct rgb_color)RGB_WHITE
            );
            draw_game_piece_absolute(
                GRID_TO_ABS_X(current_piece.x), GRID_TO_ABS_Y(current_piece.y + 1), // Virtual Shift Down
                b1 & ~b2, // Blocks to redraw
                color
            );
            current_piece.y += 1; // Update Position
            break;
        case LEFT:
            b2 = BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(current_piece.type, current_piece.orientation);
            b2 = ((b2 & 0xF000) > 1) | ((b2 & 0x0F00) > 1) | ((b2 & 0x00F0) > 1) | ((b2 & 0x000F) > 1); // Shift Right
            clear_game_piece_absolute(
                GRID_TO_ABS_X(current_piece.x - 1), GRID_TO_ABS_Y(current_piece.y), // Virtual Shift Left
                b2 & ~b1, // Blocks to clear
                (struct rgb_color)RGB_WHITE
            );
            draw_game_piece_absolute(
                GRID_TO_ABS_X(current_piece.x - 1), GRID_TO_ABS_Y(current_piece.y), // Virtual Shift Left
                b1 & ~b2, // Blocks to redraw
                color
            );
            current_piece.x -= 1; // Update Position
            break;
        case RIGHT:
            b2 = BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(current_piece.type, current_piece.orientation);
            b2 = ((b2 & 0xF000) > 1) | ((b2 & 0x0F00) > 1) | ((b2 & 0x00F0) > 1) | ((b2 & 0x000F) > 1); // Shift Right (Desired Position)
            clear_game_piece_absolute(
                GRID_TO_ABS_X(current_piece.x), GRID_TO_ABS_Y(current_piece.y),
                b1 & ~b2, // blocks to clear
                (struct rgb_color)RGB_WHITE
            );
            draw_game_piece_absolute(
                GRID_TO_ABS_X(current_piece.x), GRID_TO_ABS_Y(current_piece.y),
                b2 & ~b1, // blocks to redraw
                color
            );
            current_piece.x += 1;
            break;
        case AROUND:
            b2 = BLOCK_TYPE_AND_ORIENTATION_TO_UINT16(current_piece.type, (current_piece.orientation + 1) % 4); // Rotate (Desired Position)
            clear_game_piece_absolute(
                GRID_TO_ABS_X(current_piece.x), GRID_TO_ABS_Y(current_piece.y),
                b1 & ~b2, // blocks to clear
                (struct rgb_color)RGB_WHITE
            );
            draw_game_piece_absolute(
                GRID_TO_ABS_X(current_piece.x), GRID_TO_ABS_Y(current_piece.y),
                b2 & ~b1, // blocks to redraw
                color
            );
            current_piece.orientation = (current_piece.orientation + 1) % 4; // Update Position
            break;
    }
}

// Returns the row number of the highest full row. Returns -1 if no full row exists.
static int scan_board_for_full_row(void){
    row_found = -1;
    for (uint8_t index_y = 0; index_y < BOARD_GRID_HEIGHT; index_y++){
        for (uint8_t index_x = 0; index_x < BOARD_GRID_WIDTH; index_x++){
            if (board_buffer[index_x][index_y] == 0){ // Cant be a full row
                break;
            }
            if (index_x == BOARD_WIDTH - 1){ // Found a full row
                row_found = index_y;
                return row_found;
            }
        }
    }
    return row_found;
}

// Clear the current row, and shift blocks down. Re-render changes.
static void shift_row_down(uint8_t row){
    clear_row_grid(row);
    bool requires_render = false;
    for (uint8_t index_x = 0; index_x < BOARD_WIDTH; index_x++){
        enum block_type block_above = board_buffer[index_x][row];
        if (block_above){
            requires_render = true;
        }
        board_buffer[index_x][row + 1] = board_buffer[index_x][row];
        board_buffer[index_x][row] = 0; 
    }
    if (requires_render){
        draw_row_grid(row + 1);
    }
}

static void tetris_main(void){
    // INIT NEW GAME

    srand(time(NULL));
    // Clear Board Buffer
    for (uint8_t index_x = 0; index_x < BOARD_GRID_WIDTH; index_x++){
        memset(board_buffer[index_x], NULL_BLOCK, sizeof(enum block_type) * BOARD_GRID_HEIGHT);
    }
    next_piece.type = NULL_BLOCK;
    current_piece.type = NULL_BLOCK;
    row_found = 0;
    col_found = 0;
    init_random_piece(&next_piece);
    get_next_piece();
    draw_game_screen();
    set_game_state(RUNNING);

    // GAME LOOP
    while(1){
        switch(current_game_state){
            case RUNNING:
                break;
            case PAUSED:
                break;
            case PENDING_NEXT_PIECE:
                break;
            case CLEARING_ROW:
                break;
            case SHIFTING_ROW:
                break;
        }
    }
}

int main(void){
    // MAIN LOOP
    while(1){
        switch(current_game_state){
            case POWER_ON:
                break;
            case IN_MENU:
                break;
            case GAME_RUNNING:
                break;
        }
    }
}