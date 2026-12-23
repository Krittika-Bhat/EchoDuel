# Echo Duel

A 2D fighting game written in **C++17** using **raylib**.

In Round 1, you fight a simple AI opponent. Starting in Round 2, you fight an **Echo** that replays the attack, jump, and dash timing you recorded in the previous round—getting slightly stronger each round.

## Controls

| Action | Key |
| --- | --- |
| Move Left / Right | `A` / `D` or `Left` / `Right` |
| Jump | `W` / `Up` / `Space` |
| Dash | `Shift` |
| Block | `S` / `Down` / `L` |
| Light Attack (fast, low stamina) | `J` |
| Heavy Attack (slow, high damage) | `K` |
| Restart (after defeat) | `R` |

## Project Structure

- `src/main.cpp` — Entry point that creates and runs `Game`.
- `src/Input.hpp`, `src/Input.cpp` — Reads keyboard state into an `InputState` struct.
- `src/Fighter.hpp`, `src/Fighter.cpp` — Fighter physics, state machine (`Idle`, `Moving`, `Jumping`, `Attacking`, `Blocking`, `Stunned`), stamina, hitboxes/hurtboxes, and procedural animation.
- `src/Echo.hpp`, `src/Echo.cpp` — Records timestamped player actions during a round and replays them in the next round.
- `src/Game.hpp`, `src/Game.cpp` — Window management, game loop, AI, round transitions, hit-stop, screen shake, and synthesized hit audio.

## Build & Run (Windows / MSYS2 UCRT64)

```powershell
g++ -std=c++17 -Wall -Wextra src/*.cpp -o echo_duel.exe -lraylib -lopengl32 -lgdi32 -lwinmm
.\echo_duel.exe
```
