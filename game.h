#ifndef GAME_H
#define GAME_H

enum { EMPTY, WHITE, BLACK, DRAW };
enum { POINTS = 24, LINES = 16, MAX_MOVES = 64 };

typedef struct {
    unsigned char board[POINTS];
    int hand[3], turn, capture;
} Position;

typedef struct { int from, to; } Move;

typedef struct {
    Position pos;
    int result, quiet;
    Position history[101];
} Game;

extern const int lines[LINES][3];
void start(Game *g);
int count(const Position *p, int side);
int moves(const Position *p, Move *out);
void play(Game *g, Move m);
Move computer(const Position *p);

#endif
