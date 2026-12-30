#include "game.h"
#include <stdlib.h>
#include <string.h>

const int lines[LINES][3] = {
    {0,1,2}, {2,3,4}, {4,5,6}, {6,7,0},
    {8,9,10}, {10,11,12}, {12,13,14}, {14,15,8},
    {16,17,18}, {18,19,20}, {20,21,22}, {22,23,16},
    {1,9,17}, {3,11,19}, {5,13,21}, {7,15,23}
};

void start(Game *g)
{
    memset(g, 0, sizeof *g);
    g->pos.hand[WHITE] = g->pos.hand[BLACK] = 9;
    g->pos.turn = WHITE;
    g->history[0] = g->pos;
}

int count(const Position *p, int side)
{
    int n = 0;
    for (int i = 0; i < POINTS; i++)
        n += p->board[i] == side;
    return n;
}

static int mill(const Position *p, int point)
{
    int side = p->board[point];
    for (int i = 0; i < LINES; i++) {
        const int *l = lines[i];
        if ((point == l[0] || point == l[1] || point == l[2]) &&
            p->board[l[0]] == side && p->board[l[1]] == side &&
            p->board[l[2]] == side)
            return 1;
    }
    return 0;
}

int moves(const Position *p, Move *out)
{
    int n = 0, side = p->turn;
    if (p->capture) {
        for (int i = 0; i < POINTS; i++)
            if (p->board[i] == 3-side && !mill(p, i))
                out[n++] = (Move){-1, i};
        if (!n)
            for (int i = 0; i < POINTS; i++)
                if (p->board[i] == 3-side)
                    out[n++] = (Move){-1, i};
    } else if (p->hand[side]) {
        for (int i = 0; i < POINTS; i++)
            if (!p->board[i])
                out[n++] = (Move){-1, i};
    } else if (count(p, side) == 3) {
        for (int i = 0; i < POINTS; i++)
            if (p->board[i] == side)
                for (int j = 0; j < POINTS; j++)
                    if (!p->board[j])
                        out[n++] = (Move){i, j};
    } else if (count(p, side) > 3) {
        for (int i = 0; i < LINES; i++)
            for (int j = 0; j < 2; j++) {
                int a = lines[i][j], b = lines[i][j+1];
                if (p->board[a] == side && !p->board[b])
                    out[n++] = (Move){a, b};
                if (p->board[b] == side && !p->board[a])
                    out[n++] = (Move){b, a};
            }
    }
    return n;
}

static void apply(Position *p, Move m)
{
    if (p->capture) {
        p->board[m.to] = EMPTY;
        p->capture = 0;
    } else {
        if (m.from < 0) p->hand[p->turn]--;
        else p->board[m.from] = EMPTY;
        p->board[m.to] = p->turn;
        if (mill(p, m.to) && count(p, 3-p->turn)) {
            p->capture = 1;
            return;
        }
    }
    p->turn = 3-p->turn;
}

void play(Game *g, Move m)
{
    Move legal[MAX_MOVES];
    Position *p = &g->pos;
    apply(p, m);
    if (p->capture) return;
    if (!moves(p, legal)) {
        g->result = 3-p->turn;
        return;
    }
    g->quiet = m.from < 0 ? 0 : g->quiet+1;
    g->history[g->quiet] = *p;
    int repeats = 1;
    for (int i = 0; i < g->quiet; i++)
        if (g->history[i].turn == p->turn &&
            !memcmp(g->history[i].board, p->board, POINTS))
            repeats++;
    if (repeats >= 3 || g->quiet == 100) g->result = DRAW;
}

static int value(const Position *p, int side)
{
    static const int line_score[] = {0, 1, 10, 5};
    int score = 100 * (count(p, side) + p->hand[side]);
    for (int i = 0; i < LINES; i++) {
        int own = 0, other = 0;
        for (int j = 0; j < 3; j++) {
            int at = p->board[lines[i][j]];
            own += at == side;
            other += at == 3-side;
        }
        if (!other) score += line_score[own];
    }
    return score;
}

static int search(const Position *p, int depth, int alpha, int beta, Move *choice)
{
    Move list[MAX_MOVES];
    int n = moves(p, list), best = -20000, ties = 0;
    if (!n) return -10000-depth;
    if (!depth) return value(p, p->turn) - value(p, 3-p->turn);
    for (int i = 0; i < n; i++) {
        Position next = *p;
        apply(&next, list[i]);
        int score = next.capture ? search(&next, depth, alpha, beta, NULL)
                                 : -search(&next, depth-1, -beta, -alpha, NULL);
        if (score > best) {
            best = score;
            ties = 0;
        }
        if (choice && score == best && rand() % ++ties == 0)
            *choice = list[i];
        if (best >= beta) break;
        int bound = choice ? best-1 : best;
        if (bound > alpha) alpha = bound;
    }
    return best;
}

Move computer(const Position *p)
{
    Move choice = {-1,-1};
    search(p, 3, -20000, 20000, &choice);
    return choice;
}
