#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include <time.h>
#include <windows.h>
#include <conio.h>
#include <ctype.h>

#define GAME_TITLE "SNAKE EATER GAME"

#define ZERO 0
#define ROWS 20
#define COLS 40

#define CELL_SYMBOL '.'
#define SNAKE_PART_BODY_SYMBOL '@'
#define EGG_SYMBOL '0'

#define SNAKE_HEAD 1
#define INITIAL_SNAKE_ROW (ROWS / 2)
#define INITIAL_SNAKE_COL (COLS / 2)

bool game_loop_is_running = true;

typedef enum
{
  DIRECTION_NONE,
  DIRECTION_UP,
  DIRECTION_DOWN,
  DIRECTION_LEFT,
  DIRECTION_RIGHT
} Direction;

typedef struct
{
  int row;
  int col;
} Position;

typedef struct
{
  bool eaten;
  Position position;
} Egg;

Egg egg = {
    .eaten = false,
    .position = {ZERO, ZERO}};

size_t eaten_eggs = 0;

/*
  Other way to do this are:
  typedef struct
  {
    Position position;
  } Snakepart;

  The current access is:
  snake_part.row (or .col)

  but with that form can be:
  snake_part.position.row (or .position.col)
*/
typedef struct
{
  Position position;
  Direction direction;
} SnakePart;

typedef struct
{
  Direction direction;
  size_t length;
  SnakePart body[ROWS * COLS];
} Snake;

typedef Position InititalSnakePosition;

Snake snake = {.direction = DIRECTION_NONE, .length = 1, .body = {{.position = {INITIAL_SNAKE_ROW, INITIAL_SNAKE_COL}, .direction = DIRECTION_NONE}}};

void hide_cursor(void)
{
  HANDLE console_handle = GetStdHandle(STD_OUTPUT_HANDLE);
  CONSOLE_CURSOR_INFO info;

  info.dwSize = 100;
  info.bVisible = FALSE;
  SetConsoleCursorInfo(console_handle, &info);
}

void reset_cursor(void)
{
  HANDLE console_handle = GetStdHandle(STD_OUTPUT_HANDLE);
  COORD top_left = {0, 0};
  SetConsoleCursorPosition(console_handle, top_left);
}

bool is_current_some_snake_body_part_position(int row, int col)
{
  bool current_snake_position = false;

  for (size_t snake_part_index = 0; snake_part_index < snake.length; snake_part_index++)
  {
    if (snake.body[snake_part_index].position.row == row && snake.body[snake_part_index].position.col == col)
    {
      current_snake_position = true;
      break;
    }
  }

  return current_snake_position;
}

bool is_current_snake_head_position(int row, int col)
{
  return snake.body[0].position.row == row && snake.body[0].position.col == col;
}

bool is_current_egg_position(size_t row, size_t col)
{
  return egg.position.row == row && egg.position.col == col;
}

void egg_was_eaten()
{
  egg.eaten = true;
  eaten_eggs++;
}

void snake_grew()
{
  snake.length++;
}

void set_cell_content(char *buffer, size_t *index, int row)
{
  for (size_t col = 0; col < COLS; col++)
  {
    if (is_current_some_snake_body_part_position(row, col))
    {
      if (is_current_snake_head_position(row, col) && is_current_egg_position(row, col))
      {
        egg_was_eaten();
        snake_grew();
      }

      buffer[(*index)++] = SNAKE_PART_BODY_SYMBOL;
    }
    else if (is_current_egg_position(row, col))
    {
      buffer[(*index)++] = EGG_SYMBOL;
    }
    else
    {
      buffer[(*index)++] = CELL_SYMBOL;
    }
  }
}

void set_grid_frame(char *buffer, size_t *index)
{
  for (size_t row = 0; row < ROWS; row++)
  {
    set_cell_content(buffer, index, row);
    buffer[(*index)++] = '\n';
  }

  buffer[*index] = '\0';
}

bool is_invalid_egg_position(size_t row, size_t col)
{
  if (is_current_egg_position(row, col))
  {
    return true;
  }

  if (is_current_some_snake_body_part_position(row, col))
  {
    return true;
  }

  return false;
}

void generate_egg(void)
{
  if (!egg.eaten && egg.position.row != ZERO && egg.position.col != ZERO)
  {
    return;
  }

  bool invalid_egg_position = true;
  size_t new_row = ZERO;
  size_t new_col = ZERO;

  do
  {
    size_t min_row = ZERO + 1;
    size_t max_row = ROWS - 2;
    size_t min_col = ZERO + 1;
    size_t max_col = COLS - 2;

    new_row = (rand() % max_row) + min_row;
    new_col = (rand() % max_col) + min_col;

    invalid_egg_position = is_invalid_egg_position(new_row, new_col);
  } while (invalid_egg_position);

  egg.eaten = false;
  egg.position.row = new_row;
  egg.position.col = new_col;
}

void generate_snake_body_part(size_t snake_length)
{
  if (snake_length == SNAKE_HEAD)
  {
    return;
  }

  size_t current_snake_body_part_index = snake_length - 1;
  size_t previous_snake_body_part_index = current_snake_body_part_index - 1;

  snake.body[current_snake_body_part_index] = snake.body[previous_snake_body_part_index];
}

void generate_snake_head_part()
{
  switch (snake.direction)
  {
  case DIRECTION_UP:
    snake.body[0].position.row -= 1;

    if (snake.body[0].position.row < 0)
    {
      snake.body[0].position.row = ROWS - 1;
    }

    break;
  case DIRECTION_DOWN:
    snake.body[0].position.row += 1;

    if (snake.body[0].position.row > (ROWS - 1))
    {
      snake.body[0].position.row = ZERO;
    }

    break;
  case DIRECTION_LEFT:
    snake.body[0].position.col -= 1;

    if (snake.body[0].position.col < 0)
    {
      snake.body[0].position.col = COLS - 1;
    }

    break;
  case DIRECTION_RIGHT:
    snake.body[0].position.col += 1;

    if (snake.body[0].position.col > (COLS - 1))
    {
      snake.body[0].position.col = ZERO;
    }

    break;
  }
}

void generate_snake()
{
  for (size_t snake_length = snake.length; snake_length > 0; snake_length--)
  {
    if (snake_length == SNAKE_HEAD)
    {
      generate_snake_head_part();
    }
    else
    {
      generate_snake_body_part(snake_length);
    }
  }
}

bool has_snake_collide_yourself()
{
  bool snake_was_collided = false;
  size_t snake_head_index = SNAKE_HEAD - 1;
  SnakePart snake_head = snake.body[snake_head_index];

  for (size_t snake_body_part_verifing = 1; snake_body_part_verifing < snake.length; snake_body_part_verifing++)
  {
    SnakePart snake_body_part = snake.body[snake_body_part_verifing];

    if (snake_head.position.row == snake_body_part.position.row && snake_head.position.col == snake_body_part.position.col)
    {
      snake_was_collided = true;
      break;
    }
  }

  return snake_was_collided;
}

bool has_player_won_the_game()
{
  size_t cells_quantity = ROWS * COLS;
  return cells_quantity == snake.length;
}

void render_frame(void)
{
  char buffer[ROWS * (COLS + 1) + 1];
  size_t index = 0;

  generate_snake();
  generate_egg();

  set_grid_frame(buffer, &index);

  reset_cursor();

  bool is_snake_collided = has_snake_collide_yourself();
  bool player_won = has_player_won_the_game();

  printf("\n=========== %s ===========\n\n", GAME_TITLE);
  printf("%s", buffer);
  printf("\nEaten eggs: %i\n", eaten_eggs);
  printf("Snake length: %i\n", snake.length);

  if (player_won)
  {
    printf("\n GAME OVER! YOU WIN THE GAME.\n");
    printf("\nPress 'Q' to exit.\n");
    game_loop_is_running = false;
  }
  else if (is_snake_collided)
  {
    printf("\n GAME OVER! THE SNAKE WAS COLLIDED.\n");
    printf("\nPress 'Q' to exit.\n");
    game_loop_is_running = false;
  }
  else
  {
    printf("\nPress 'Q' to exit.\n");
  }
}

void keyboard_actions()
{
  if (!_kbhit())
  {
    return;
  }

  char key = _getch();

  switch (toupper(key))
  {
  case 'Q':
    game_loop_is_running = false;
    break;
  case 'W':
    if (snake.direction == DIRECTION_DOWN)
      return;
    snake.direction = DIRECTION_UP;
    break;
  case 'S':
    if (snake.direction == DIRECTION_UP)
      return;
    snake.direction = DIRECTION_DOWN;
    break;
  case 'A':
    if (snake.direction == DIRECTION_RIGHT)
      return;
    snake.direction = DIRECTION_LEFT;
    break;
  case 'D':
    if (snake.direction == DIRECTION_LEFT)
      return;
    snake.direction = DIRECTION_RIGHT;
    break;
  }
}

void run_game_loop(void)
{
  while (game_loop_is_running)
  {
    keyboard_actions();
    render_frame();
    Sleep(100);
  }
}

int main(void)
{
  srand((unsigned int)time(NULL));

  system("cls");
  hide_cursor();
  run_game_loop();

  return 0;
}
