#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdio.h>

#define WIDTH 800
#define HEIGHT 600

#define TARGET_FPS 60
#define FRAME_TARGET_TIME (1000 / TARGET_FPS)

#define PADDLE_WIDTH 15
#define PADDLE_HEIGHT 90
#define PADDLE_MARGIN 30
#define PADDLE_SPEED 400.0f

#define BALL_SIZE 15
#define BALL_SPEED 350.0f

#define DIGIT_COLS 3
#define DIGIT_ROWS 5
#define DIGIT_PIXEL_SIZE 8
#define DIGIT_SPACING (DIGIT_PIXEL_SIZE * 4)

static const Uint8 DIGIT_BITMAPS[10][DIGIT_ROWS][DIGIT_COLS] = {
  {{1,1,1}, {1,0,1}, {1,0,1}, {1,0,1}, {1,1,1}},
  {{0,1,0}, {1,1,0}, {0,1,0}, {0,1,0}, {1,1,1}},
  {{1,1,1}, {0,0,1}, {1,1,1}, {1,0,0}, {1,1,1}},
  {{1,1,1}, {0,0,1}, {1,1,1}, {0,0,1}, {1,1,1}},
  {{1,1,1}, {1,0,0}, {1,1,1}, {0,0,1}, {1,1,1}},
  {{1,1,1}, {1,0,0}, {1,1,1}, {1,0,1}, {1,1,1}},
  {{1,1,1}, {0,0,1}, {0,0,1}, {0,0,1}, {0,0,1}},
  {{1,1,1}, {1,0,1}, {1,1,1}, {1,0,1}, {1,1,1}},
  {{1,1,1}, {1,0,1}, {1,1,1}, {0,0,1}, {1,1,1}}
};

typedef enum {
  GAME_STATE_RUNNING,
  GAME_STATE_PAUSED,
  GAME_STATE_QUIT
} GameState;

typedef struct {
  float x;
  float y;
  float vx;
  float vy;
  int width;
  int height;
} Entity;

typedef struct {
  SDL_Window* window;
  SDL_Surface* surface;
  GameState state;
  Entity left_paddle;
  Entity right_paddle;
  Entity ball;
  int left_score;
  int right_score;
} GameContext;

bool init_game(GameContext* ctx);
void reset_ball(GameContext* ctx, int direction);
void game_loop(GameContext* ctx);
void handle_input(GameContext* ctx);
void update_game(GameContext* ctx, float delta_time);
void render_game(const GameContext* ctx);
void cleanup_game(GameContext* ctx);
void render_digit(SDL_Surface* surface, int digit, int start_x, int start_y, Uint32 color);
void render_score(SDL_Surface* surface, int score, int right_edge_x, int start_y, Uint32 color);

int main(int argc, char* argv[]) {

  (void)argc;
  (void)argv;
  
  GameContext ctx = {0};

  if(!init_game(&ctx)) {
    cleanup_game(&ctx);
    return 1;
  }

  game_loop(&ctx);

  cleanup_game(&ctx);
  return 0;
}

bool init_game(GameContext* ctx) {
  if (SDL_Init(SDL_INIT_VIDEO) < 0) {
    fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return false;
  }

  ctx->window = SDL_CreateWindow("Pong Game", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, SDL_WINDOW_SHOWN);

  if (ctx->window == NULL) {
    fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
    return false;
  }

  ctx->surface = SDL_GetWindowSurface(ctx->window);
  if (ctx->surface == NULL) {
    fprintf(stderr, "SDL_GetWindowSurface failed: %s\n", SDL_GetError());
    return false;
  }

  ctx->state = GAME_STATE_RUNNING;
  ctx->left_score = 0;
  ctx->right_score = 0;

  ctx->left_paddle = (Entity) {
    .x = PADDLE_MARGIN,
    .y = (HEIGHT - PADDLE_HEIGHT) / 2.0f,
    .vx = 0.0f,
    .vy = 0.0f,
    .width = PADDLE_WIDTH,
    .height = PADDLE_HEIGHT
  };

   ctx->right_paddle = (Entity) {
    .x = WIDTH - PADDLE_MARGIN - PADDLE_WIDTH,
    .y = (HEIGHT - PADDLE_HEIGHT) / 2.0f,
    .vx = 0.0f,
    .vy = 0.0f,
    .width = PADDLE_WIDTH,
    .height = PADDLE_HEIGHT
  };
  
  ctx->ball.width = BALL_SIZE;
  ctx->ball.height = BALL_SIZE;
  reset_ball(ctx, 1);

  return true;
}

void reset_ball(GameContext* ctx, int direction) {
  ctx->ball.x = (WIDTH - BALL_SIZE) / 2.0f;
  ctx->ball.y = (HEIGHT - BALL_SIZE) / 2.0f;
  ctx->ball.vx = BALL_SPEED * (float)direction;
  ctx->ball.vy = BALL_SPEED * 0.5f;
}

void game_loop(GameContext* ctx) {
  Uint64 last_tick = SDL_GetTicks64();

  while (ctx->state != GAME_STATE_QUIT) {
    Uint64 frame_start = SDL_GetTicks64();
    float delta_time = (frame_start - last_tick) / 1000.0f;
    last_tick = frame_start;

    if (delta_time > 0.05f) delta_time = 0.05f;

    handle_input(ctx);

    if (ctx->state == GAME_STATE_RUNNING) update_game(ctx, delta_time);

    render_game(ctx);

    Uint64 frame_duration = SDL_GetTicks64() - frame_start;
    if (frame_duration < FRAME_TARGET_TIME) SDL_Delay((Uint32)(FRAME_TARGET_TIME - frame_duration));
  }
}

void handle_input(GameContext* ctx) {
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      ctx->state = GAME_STATE_QUIT;
    }
    else if (event.type == SDL_KEYDOWN) {
      if (event.key.keysym.sym == SDLK_ESCAPE) {
        ctx->state = GAME_STATE_QUIT;
      } else if (event.key.keysym.sym == SDLK_p) {
        ctx->state = (ctx->state == GAME_STATE_RUNNING)
          ? GAME_STATE_PAUSED
          : GAME_STATE_RUNNING;
      }
    }
  }
  
  const Uint8* keys = SDL_GetKeyboardState(NULL);

  ctx->left_paddle.vy = 0.0f;
  if (keys[SDL_SCANCODE_W]) ctx->left_paddle.vy -= PADDLE_SPEED;
  if (keys[SDL_SCANCODE_S]) ctx->left_paddle.vy += PADDLE_SPEED;

  ctx-> right_paddle.vy = 0.0f;
  if (keys[SDL_SCANCODE_UP]) ctx->right_paddle.vy -= PADDLE_SPEED;
  if (keys[SDL_SCANCODE_DOWN]) ctx->right_paddle.vy += PADDLE_SPEED;
}

void update_game(GameContext* ctx, float delta_time) {
  ctx->left_paddle.y += ctx->left_paddle.vy * delta_time;
  ctx->right_paddle.y += ctx->right_paddle.vy * delta_time;

  ctx->ball.x += ctx->ball.vx * delta_time;
  ctx->ball.y += ctx->ball.vy * delta_time;

  if (ctx->left_paddle.y < 0.0f) ctx->left_paddle.y = 0.0f;
  if (ctx->left_paddle.y > HEIGHT - PADDLE_HEIGHT) ctx->left_paddle.y = HEIGHT - PADDLE_HEIGHT;

  if (ctx->right_paddle.y < 0.0f) ctx->right_paddle.y = 0.0f;
  if (ctx->right_paddle.y > HEIGHT - PADDLE_HEIGHT) ctx->right_paddle.y = HEIGHT - PADDLE_HEIGHT;

  if (ctx->ball.y <= 0.0f) {
    ctx->ball.y = 0.0f;
    ctx->ball.vy = -ctx->ball.vy;
  } else if (ctx->ball.y + ctx->ball.height >= HEIGHT) {
    ctx->ball.y = HEIGHT - ctx->ball.height;
    ctx->ball.vy = -ctx->ball.vy;
  }

  SDL_Rect ball_rect = {
      (int)ctx->ball.x, (int)ctx->ball.y, ctx->ball.width, ctx->ball.height
  };
  SDL_Rect left_rect = {
      (int)ctx->left_paddle.x, (int)ctx->left_paddle.y,
      ctx->left_paddle.width, ctx->left_paddle.height
  };
  SDL_Rect right_rect = {
      (int)ctx->right_paddle.x, (int)ctx->right_paddle.y,
      ctx->right_paddle.width, ctx->right_paddle.height
  };

  if (SDL_HasIntersection(&ball_rect, &left_rect) && ctx->ball.vx < 0.0f) {
    ctx->ball.x = ctx->left_paddle.x + ctx->left_paddle.width;
    ctx->ball.vx = -ctx->ball.vx * 1.05f;
  } else if (SDL_HasIntersection(&ball_rect, &right_rect) && ctx->ball.vx > 0.0f) {
    ctx->ball.x = ctx->right_paddle.x - ctx->ball.width;
    ctx->ball.vx = -ctx->ball.vx * 1.05f;
  }

  if (ctx->ball.x + ctx->ball.width < 0.0f) {
    ctx->right_score++;
    printf("Score: %d x %d\n", ctx->left_score, ctx->right_score);
    reset_ball(ctx, 1);
  } else if (ctx->ball.x > WIDTH) {
    ctx->left_score++;
    printf("Score: %d x %d\n", ctx->left_score, ctx->right_score);
    reset_ball(ctx, -1);
  }
}

void render_game(const GameContext* ctx) {
  Uint32 bg_color = SDL_MapRGB(ctx->surface->format, 0, 0, 0);
  Uint32 fg_color = SDL_MapRGB(ctx->surface->format, 255, 255, 255);

  SDL_FillRect(ctx->surface, NULL, bg_color);
  
  for (int y = 0; y < HEIGHT; y += 20) {
    SDL_Rect net_dash = { (WIDTH / 2) - 2, y, 4, 10 };
    SDL_FillRect(ctx->surface, &net_dash, fg_color);
  }

  SDL_Rect left_rect = {
      (int)ctx->left_paddle.x,
      (int)ctx->left_paddle.y,
      ctx->left_paddle.width,
      ctx->left_paddle.height
  };

  SDL_Rect right_rect = {
      (int)ctx->right_paddle.x,
      (int)ctx->right_paddle.y,
      ctx->right_paddle.width,
      ctx->right_paddle.height
  };

  SDL_Rect ball_rect = {
      (int)ctx->ball.x,
      (int)ctx->ball.y,
      ctx->ball.width,
      ctx->ball.height
  };

  SDL_FillRect(ctx->surface, &left_rect, fg_color);
  SDL_FillRect(ctx->surface, &right_rect, fg_color);
  SDL_FillRect(ctx->surface, &ball_rect, fg_color);

  render_score(ctx->surface, ctx->left_score, (WIDTH / 2) - 40, 30, fg_color);
  render_score(ctx->surface, ctx->right_score, (WIDTH / 2) + 40 + (DIGIT_COLS * DIGIT_PIXEL_SIZE), 30, fg_color);

  SDL_UpdateWindowSurface(ctx->window);
}

void cleanup_game(GameContext* ctx) {
  if (ctx->window != NULL) {
    SDL_DestroyWindow(ctx->window);
    ctx->window = NULL;
  }

  SDL_Quit();
}

void render_digit(SDL_Surface* surface, int digit, int start_x, int start_y, Uint32 color) {
  if (digit < 0 || digit > 9) return;

  for (int row = 0; row < DIGIT_ROWS; row++) {
    for (int col = 0; col < DIGIT_COLS; col++) {
      if (DIGIT_BITMAPS[digit][row][col]) {
        SDL_Rect block = {
            start_x + (col * DIGIT_PIXEL_SIZE),
            start_y + (row * DIGIT_PIXEL_SIZE),
            DIGIT_PIXEL_SIZE,
            DIGIT_PIXEL_SIZE
        };
        SDL_FillRect(surface, &block, color);
      }
    }
  }
}

void render_score(SDL_Surface* surface, int score, int right_edge_x, int start_y, Uint32 color) {
  int current_x = right_edge_x - (DIGIT_COLS * DIGIT_PIXEL_SIZE);

  if (score == 0) {
    render_digit(surface, 0, current_x, start_y, color);
    return;
  }

  while (score > 0) {
    render_digit(surface, score % 10, current_x, start_y, color);
    score /= 10;
    current_x -= DIGIT_SPACING;
  }
}
