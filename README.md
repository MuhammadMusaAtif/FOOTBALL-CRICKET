
# Cricket & Football Simulation

A small desktop sports game written in C++ for an Object-Oriented Programming course. Play a 5-over cricket match or a 90-minute football match against the computer, all in a clickable Windows GUI.

The game uses only the Windows API (GDI) that ships with Windows C++ compilers, so there are no external libraries to install.
**1. Musa Atif — 70189551
2. Syeda Abiha — 70189576
3. Rohaan Farid — 70188904
4. Awais Shahid — 70188881
5. Noraiz Shakoor — 70188872**
## Features

- **Cricket**: 5 overs per side, 10 wickets, coin toss, bat or bowl first, and a chase target in the second innings.
- **Football**: 90 minutes played in 18 five-minute phases, with a half-time break and full-time result.
- **Teams**: choose from 6 cricket nations or 6 football nations; the opponent is picked at random.
- **Animations**: the ball moves across the field or pitch, and the keeper dives in football.
- **Match history**: results and a win/loss/draw tally for the session.

## How to Play

### Cricket
- **Batting**: pick a shot (Deflect, Drive or Aggressive). Aggressive shots score more boundaries but risk a wicket.
- **Bowling**: pick a delivery (Fast, Spin or Yorker). Yorkers take more wickets but give up fewer boundaries.
- The side with more runs wins. In the second innings the chase ends as soon as the target is passed.

### Football
- Each phase, one team has the ball.
- **Attacking**: choose Short passing, Long ball or Wing play. **Defending**: choose High press, Deep line or Balanced. If your choice matches the opponent's, the defence reads the attack and a shot is less likely.
- When a shot happens, it is a penalty-style duel: the shooter picks left, centre or right and the keeper dives one way. Guess the keeper right (or wrong) to score or save.

Use the **Quit** button in the top-left corner to leave a match early. Abandoned matches are not recorded in the history.

## Build and Run

**Requirements:** Windows and a MinGW `g++` compiler (for example from Code::Blocks, Dev-C++ or MSYS2).

```
g++ OOP_Project_With_GUI.cpp -o game.exe -lgdi32 -mwindows
.\game.exe
```

If your file name has spaces, put it in quotes: `g++ "OOP Project With GUI.cpp" -o game.exe -lgdi32 -mwindows`.

Visual Studio also works: add the file to an empty C++ project and run it.

## Project Structure

Everything is in a single source file, organised as follows:

| Part | Role |
|------|------|
| `Match` | Abstract base class: shared teams, score message, ball animation and match history logging |
| `Cricket` | Derived from `Match`: toss, innings, ball outcomes and result |
| `Football` | Derived from `Match`: phases, attack/defence choices and shot duels |
| `App` | Owns the screens (menu, team selection, match, history) and holds the current `Match` through a base-class pointer |
| Drawing helpers | Small GDI functions (`box`, `oval`, `text`, `button`) for drawing and click handling |

### OOP concepts shown
- **Inheritance**: `Cricket` and `Football` extend `Match`.
- **Polymorphism**: `App` calls `match->frame()` without knowing which sport is running.
- **Abstraction**: `Match` declares pure virtual functions that each sport implements.
- **Encapsulation**: match state is private or protected inside each class.

## Notes

- Windows only, because it uses the Win32 API.
- The code avoids newer C++ features, so it builds even with old compiler settings.
- Outcomes are random, so every match plays out differently.
