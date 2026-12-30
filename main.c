#include "game.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { WIDTH = 600, HEIGHT = 720, STEP = 80 };
enum { PAPER = 0xf5f1e7, INK = 0x263331, TEAL = 0x00796b };

static SDL_Renderer *renderer;
static Game game;
static int bot, selected, last;
static Uint64 think_at;
static const char *names[] = {"", "White", "Black"};

static const struct {
    SDL_FRect rect;
    const char *label;
    int opponent;
} modes[] = {
    {{110, 654, 120, 48}, "White", BLACK},
    {{240, 654, 120, 48}, "Black", WHITE},
    {{370, 654, 190, 48}, "2 players", EMPTY}
};

static void restart(int opponent)
{
    start(&game);
    bot = opponent;
    selected = last = -1;
    think_at = SDL_GetTicks() + 420;
}

static void commit(Move m)
{
    if (!game.pos.capture) last = m.to;
    play(&game, m);
    selected = -1;
    think_at = SDL_GetTicks() + 420;
}

static void choose(int i)
{
    if (game.result || game.pos.turn == bot) return;
    Move list[MAX_MOVES];
    int n = moves(&game.pos, list);
    for (int j = 0; j < n; j++) {
        if (list[j].from == selected && list[j].to == i) {
            commit(list[j]);
            return;
        }
        if (list[j].from == i) {
            selected = selected == i ? -1 : i;
            return;
        }
    }
}

static SDL_Point point(int i)
{
    static const int dx[] = {-1,0,1,1,1,0,-1,-1};
    static const int dy[] = {-1,-1,-1,0,1,1,1,0};
    int r = (3-i/8)*STEP;
    return (SDL_Point){WIDTH/2 + dx[i%8]*r, HEIGHT/2 + dy[i%8]*r};
}

static void click(float x, float y)
{
    SDL_FPoint mouse;
    SDL_RenderCoordinatesFromWindow(renderer, x, y, &mouse.x, &mouse.y);
    for (size_t i = 0; i < SDL_arraysize(modes); i++)
        if (SDL_PointInRectFloat(&mouse, &modes[i].rect)) {
            restart(modes[i].opponent);
            return;
        }
    for (int i = 0; i < POINTS; i++) {
        SDL_Point p = point(i);
        float dx = mouse.x-p.x, dy = mouse.y-p.y;
        if (dx*dx + dy*dy < 34*34) {
            choose(i);
            return;
        }
    }
}

static void color(int rgb)
{
    SDL_SetRenderDrawColor(renderer, rgb>>16, (rgb>>8)&255, rgb&255, 255);
}

static void disc(SDL_Point p, int r, int rgb)
{
    color(rgb);
    for (int y = -r; y <= r; y++) {
        int x = SDL_sqrtf(r*r - y*y);
        SDL_RenderLine(renderer, p.x-x, p.y+y, p.x+x, p.y+y);
    }
}

static void draw_board(void)
{
    Position *p = &game.pos;
    Move list[MAX_MOVES];
    int n = game.result || p->turn == bot ? 0 : moves(p, list);
    int target[POINTS] = {0};
    for (int i = 0; i < n; i++)
        if (list[i].from == selected) target[list[i].to] = 1;

    color(0x566560);
    for (int i = 0; i < LINES; i++) {
        SDL_Point a = point(lines[i][0]), b = point(lines[i][2]);
        SDL_FRect line = {SDL_min(a.x,b.x)-1, SDL_min(a.y,b.y)-1,
                          abs(a.x-b.x)+3, abs(a.y-b.y)+3};
        SDL_RenderFillRect(renderer, &line);
    }
    for (int i = 0; i < POINTS; i++) {
        SDL_Point pos = point(i);
        if (p->board[i]) {
            if (i == selected || (target[i] && p->capture)) {
                disc(pos, 30, i == selected ? TEAL : 0xc14a2c);
                disc(pos, 26, PAPER);
            }
            disc(pos, 22, INK);
            if (p->board[i] == WHITE) disc(pos, 19, 0xffffff);
            if (i == last) disc(pos, 5, 0x41bda6);
        } else if (target[i] && selected >= 0) {
            disc(pos, 13, PAPER);
            disc(pos, 9, TEAL);
        } else {
            disc(pos, 6, INK);
        }
    }
}

static void label(int x, int y, int rgb, const char *text)
{
    color(rgb);
    SDL_SetRenderScale(renderer, 2, 2);
    SDL_RenderDebugText(renderer, x/2.f - 4*(int)strlen(text), y/2.f - 4, text);
    SDL_SetRenderScale(renderer, 1, 1);
}

static void draw(void)
{
    Position *p = &game.pos;
    int side = p->turn;
    char text[80];
    color(PAPER);
    SDL_RenderClear(renderer);
    draw_board();

    if (game.result == DRAW)
        snprintf(text, sizeof text, "Draw");
    else if (game.result)
        snprintf(text, sizeof text, "%s wins", names[game.result]);
    else {
        const char *action = side == bot ? "Thinking..." :
            p->capture ? "Remove a marked piece" :
            p->hand[side] ? "Place a piece" :
            selected >= 0 ? "Choose a marked point" :
            count(p, side) == 3 ? "Fly to any empty point" : "Select a piece";
        snprintf(text, sizeof text, "%s / %s", names[side], action);
    }
    label(WIDTH/2, 34, INK, text);
    int placing = p->hand[WHITE] || p->hand[BLACK];
    snprintf(text, sizeof text, "White %d   %s   %d Black",
             placing ? p->hand[WHITE] : count(p, WHITE),
             placing ? "in hand" : "on board",
             placing ? p->hand[BLACK] : count(p, BLACK));
    label(WIDTH/2, 66, 0x566560, text);

    label(68, 678, INK, "New");
    for (size_t i = 0; i < SDL_arraysize(modes); i++) {
        const SDL_FRect *r = &modes[i].rect;
        int active = modes[i].opponent == bot;
        color(active ? TEAL : 0xe4e1d6);
        SDL_RenderFillRect(renderer, r);
        label(r->x+r->w/2, r->y+r->h/2, active ? PAPER : INK, modes[i].label);
    }
    SDL_RenderPresent(renderer);
}

static void run(void)
{
    restart(BLACK);
    draw();
    for (;;) {
        SDL_Event e;
        int wait = -1;
        if (!game.result && game.pos.turn == bot) {
            Uint64 now = SDL_GetTicks();
            if (now >= think_at) {
                commit(computer(&game.pos));
                draw();
                continue;
            }
            wait = think_at - now;
        }
        if (!SDL_WaitEventTimeout(&e, wait)) continue;
        switch (e.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            return;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e.button.button != SDL_BUTTON_LEFT) continue;
            click(e.button.x, e.button.y);
            break;
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            break;
        default:
            continue;
        }
        draw();
    }
}

int main(void)
{
    SDL_Window *window = NULL;
    srand(time(NULL));
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "wayland,x11");
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_CreateWindowAndRenderer("Nine Men's Morris", WIDTH, HEIGHT,
            SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &window, &renderer) ||
        !SDL_SetRenderLogicalPresentation(renderer, WIDTH, HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX)) {
        fprintf(stderr, "Cannot open Mill: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(window, 350, 420);
    run();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
