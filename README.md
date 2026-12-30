# CMill

Nine Men's Morris for Linux, written in C with SDL3.

## Build and run

The build requires a C99 compiler, GNU Make, pkg-config, and SDL3
development files.

```sh
make
./cmill
```

The game prefers native Wayland and falls back to X11 if Wayland is unavailable.

## Play

You start as White against the computer. Click **White**, **Black**, or
**2 players** below the board to immediately start a new game in that
mode. The highlighted button shows the current mode. White moves first.

- Click an empty point to place one of your nine pieces.
- Complete a line of three to form a mill. Click one red-ringed opponent
piece to remove it. Pieces in mills are protected unless all opposing
pieces are in mills.
- Once both hands are empty, select a piece and click a highlighted
adjacent point. Click the selected piece again to deselect it. With
three pieces left you can fly to any empty point.
- A small green dot marks the last piece placed or moved.

Win by reducing your opponent to two pieces or leaving them without a
legal move. A position occurring three times with the same player to
move, or 100 consecutive moves without a placement or capture, ends the
game in a draw.
