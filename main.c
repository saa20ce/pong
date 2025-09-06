// src/pong_interactive.c
// Компиляция: gcc -std=c11 -Wall -Wextra -Werror src/pong_interactive.c -lncurses -o pong

#include <ncurses.h>

#define W 80
#define H 25
#define PADDLE_HALF 1
#define MIN_CY (1 + PADDLE_HALF)
#define MAX_CY (H - 2 - PADDLE_HALF)
#define LEFT_X 2
#define RIGHT_X (W - 3)
#define WIN_SCORE 21

typedef struct {
  int ball_x, ball_y, vel_x, vel_y, point; // point: 0=нет, 1=левый забил, 2=правый забил
} BallState;

typedef struct { int left, right; } Paddles;

static void nc_init(void) {
  initscr(); cbreak(); noecho(); curs_set(0);
  nodelay(stdscr, TRUE); keypad(stdscr, FALSE); timeout(0);
}

static void nc_done(void) { nodelay(stdscr, FALSE); echo(); endwin(); }

static int clamp_cy(int cy) {
  if (cy < MIN_CY) cy = MIN_CY;
  if (cy > MAX_CY) cy = MAX_CY;
  return cy;
}

static void draw_border(void) {
  int x = 0, y = 0;
  for (x = 0; x < W; x++) { mvaddch(0, x, '-'); mvaddch(H - 1, x, '-'); }
  for (y = 1; y < H - 1; y++) { mvaddch(y, 0, '|'); mvaddch(y, W - 1, '|'); }
  mvaddch(0, 0, '+'); mvaddch(0, W - 1, '+'); mvaddch(H - 1, 0, '+'); mvaddch(H - 1, W - 1, '+');
}

static void draw_centerline(void) {
  int y = 0, cx = W / 2;
  for (y = 1; y < H - 1; y++) mvaddch(y, cx, (y % 2 == 0) ? '|' : ' ');
}

static void draw_paddle(int x, int cy) {
  mvaddch(cy - 1, x, '|'); mvaddch(cy, x, '|'); mvaddch(cy + 1, x, '|');
}

static void draw_ball(int x, int y) { mvaddch(y, x, 'O'); }

static void draw_score(int ls, int rs) { mvprintw(0, (W / 2) - 10, " P1:%2d  |  P2:%2d ", ls, rs); }

static int seg_dir(int y, int cy) { return (y < cy) ? -1 : (y > cy) ? 1 : 0; }

static BallState step_ball(int bx, int by, int vx, int vy, int lcy, int rcy) {
  BallState s = {bx, by, vx, vy, 0};
  int nx = bx + vx, ny = by + vy;

  if (ny <= 1) { ny = 1; s.vel_y = -s.vel_y; }
  else if (ny >= H - 2) { ny = H - 2; s.vel_y = -s.vel_y; }

  if (nx == LEFT_X) {
    int hit = (ny >= lcy - PADDLE_HALF && ny <= lcy + PADDLE_HALF);
    if (hit) { s.vel_x = 1; s.vel_y = seg_dir(ny, lcy); nx = bx + s.vel_x; ny = by + s.vel_y; }
  } else if (nx == RIGHT_X) {
    int hit = (ny >= rcy - PADDLE_HALF && ny <= rcy + PADDLE_HALF);
    if (hit) { s.vel_x = -1; s.vel_y = seg_dir(ny, rcy); nx = bx + s.vel_x; ny = by + s.vel_y; }
  }

  if (nx <= 1) s.point = 2;
  else if (nx >= W - 2) s.point = 1;
  else { s.ball_x = nx; s.ball_y = ny; }
  return s;
}

static Paddles update_paddles(int lcy, int rcy) {
  int ch = getch();
  while (ch != ERR) {
    if (ch == 'A' || ch == 'a') lcy--;
    else if (ch == 'Z' || ch == 'z') lcy++;
    else if (ch == 'K' || ch == 'k') rcy--;
    else if (ch == 'M' || ch == 'm') rcy++;
    ch = getch();
  }
  Paddles p = {clamp_cy(lcy), clamp_cy(rcy)};
  return p;
}

static void render_frame(int ls, int rs, int lcy, int rcy, int bx, int by) {
  clear(); draw_border(); draw_centerline(); draw_score(ls, rs);
  draw_paddle(LEFT_X, lcy); draw_paddle(RIGHT_X, rcy); draw_ball(bx, by); refresh();
}

static int someone_won(int ls, int rs) { return (ls >= WIN_SCORE || rs >= WIN_SCORE); }

int main(void) {
  int left_cy = H / 2, right_cy = H / 2;
  int ball_x = W / 2, ball_y = H / 2;
  int vel_x = -1, vel_y = 0;
  int left_score = 0, right_score = 0;
  int running = 1;

  nc_init();
  while (running) {
    Paddles p = update_paddles(left_cy, right_cy);
    left_cy = p.left; right_cy = p.right;

    BallState s = step_ball(ball_x, ball_y, vel_x, vel_y, left_cy, right_cy);
    ball_x = s.ball_x; ball_y = s.ball_y; vel_x = s.vel_x; vel_y = s.vel_y;

    if (s.point == 1) { left_score++; ball_x = W / 2; ball_y = H / 2; vel_x = 1; vel_y = 0; }
    else if (s.point == 2) { right_score++; ball_x = W / 2; ball_y = H / 2; vel_x = -1; vel_y = 0; }

    render_frame(left_score, right_score, left_cy, right_cy, ball_x, ball_y);

    if (someone_won(left_score, right_score)) running = 0;
    else napms(16);
  }

  clear(); draw_border();
  if (left_score >= WIN_SCORE) mvprintw(H / 2, (W / 2) - 12, "Поздравляем! Победил Игрок 1");
  else mvprintw(H / 2, (W / 2) - 12, "Поздравляем! Победил Игрок 2");
  mvprintw(H / 2 + 2, (W / 2) - 17, "Нажмите любую клавишу для выхода");
  refresh(); nodelay(stdscr, FALSE); getch();

  nc_done();
  return 0;
}
