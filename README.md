# The Last Train

A purely procedural C++17 console simulation game. The project uses no `struct`s, `class`es, or global variables—only `int`, `char`, `bool`, and arrays created in `main()` and passed to functions (by reference where mutation is required).

## Project Structure

- `include/` — Header files (`constants.h` and module interfaces)
- `src/core/` — Procedural C++ source files (`main_core.cpp`, `simulator.cpp`, `level.cpp`, `physics.cpp`, `switches.cpp`, `viewer_iface_core.cpp`, `logger.cpp`, `util.cpp`)
- `data/` — `building.txt` (map), `initial-state.txt` (starting values), and test input files (`test_win.txt`, `test_lose.txt`, `test_bad_input.txt`, `test_save.txt`, `test_load.txt`)
- `out/` — `savegame.txt`, `game_summary.txt`, and sample run logs (`run1.txt`)
- `docs/` — Architecture diagram, flowchart, and console screenshot

## Build

Compile from the project root directory using `g++` (compiles cleanly with zero warnings):

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

## Run

Run the executable from the project root folder because all file paths are relative (`data/...`, `out/...`):

```bash
./last_train        # Linux / macOS / Git Bash
last_train.exe      # Windows
```

### Startup & Turn Menu

1. At startup, choose **`1. New game`** or **`2. Load saved game`**:
   - Choosing **`2`** loads `out/savegame.txt` (if no valid save exists, a new game starts automatically).
   - For a new game, enter the starting floor and room.
2. Each turn, choose an action from the numeric menu:
   - **`1`** = **Move** *(asks for: target floor and room)*
   - **`2`** = **Inspect** *(asks for: nothing; reveals clue digits in the room)*
   - **`3`** = **Collect** *(asks for: item symbol, e.g., `<`)*
   - **`4`** = **Use item** *(asks for: item symbol, e.g., `%`)*
   - **`5`** = **Unlock cabinet** *(asks for: three code digits in `F5-R1`)*
   - **`6`** = **Objectives** *(asks for: nothing; shows the 14-item checklist)*
   - **`7`** = **Save** *(asks for: nothing; writes `out/savegame.txt`)*
   - **`0`** = **Save and quit** *(asks for: nothing)*

### Win Condition

1. Rescue the passenger by using the **Medical Kit (`%`)** in **`F4-R1`**.
2. Secure the cat by using the **Cat Carrier (`@`)** in **`F3-R3`**.
3. Unlock the security cabinet with code **`427`** in **`F5-R1`** and collect the **Train Key (`^`)**.
4. Travel to **`F5-R2`** and use the **Train Key (`^`)** to prepare the train.

## Costs & Resources

- **Starting Values:** `Energy = 100`, `Time = 50` (both remain clamped within `[0, 100]`).
- **Action & Movement Costs:**
  - **Move (door, stairs):** `Energy -2`, `Time -1`
  - **Move (window):** `Energy -3`, `Time -2`
  - **Lift journey:** `Energy -4`, `Time -3`
  - **Inspect, collect, use, unlock:** `Energy -1`, `Time -1`
  - **Rejected action:** `Energy 0`, `Time 0` *(costs nothing)*
- **Instant Boosters:**
  - **Energy Pack:** `+25 Energy`
  - **Emergency Toolkit:** `+15 Energy`
  - **Observation Token:** `+15 Time`

## Score (Maximum 520)

| Milestone / Objective | Points |
| :--- | :---: |
| Master Key collected | 10 |
| Three clue digits discovered | 30 |
| Security cabinet unlocked (`427`) | 30 |
| Train Key collected | 10 |
| Fuse installed | 20 |
| Lift Pass collected | 20 |
| Passenger rescued (`F4-R1`) | 100 |
| Cat secured (`F3-R3`) | 100 |
| Train prepared (`F5-R2`) | 100 |
| Mission victory bonus | 100 |
| **Total Maximum Score** | **520** |

## Sample Run & Determinism Check

`data/test_win.txt` is a complete winning input script starting in **`F4-R2`**. Redirecting it into the executable produces:
- **Outcome:** `Victory`
- **Final Score:** `520 / 520`
- **Remaining Resources:** `Energy 9`, `Time 3`
- **Objectives Completed:** `14 of 14 objectives`

To verify that the simulation is 100% deterministic, run the exact same input script twice and compare the outputs:

### Linux / macOS / Git Bash

```bash
./last_train < data/test_win.txt > out/run1.txt
./last_train < data/test_win.txt > out/run2.txt
diff out/run1.txt out/run2.txt
```

`diff` prints nothing, confirming identical outputs across runs.

### Windows Command Prompt (`cmd`)

```cmd
last_train.exe < data\test_win.txt > out\run1.txt
last_train.exe < data\test_win.txt > out\run2.txt
fc out\run1.txt out\run2.txt
```

`fc` prints `FC: no differences encountered` (identical files).

> **PowerShell Note:** Because `<` input redirection is not supported in PowerShell, use `cmd` or pipe via `Get-Content data\test_win.txt | .\last_train.exe > out\run1.txt`.

### Additional Test Scripts (`data/`)

- `test_lose.txt` — Runs out of Time before completing the mission.
- `test_bad_input.txt` — Every invalid action is refused while `Energy` and `Time` remain unchanged.
- `test_save.txt` and `test_load.txt` — Saves a session mid-game to `out/savegame.txt` and reloads it accurately.

## Output Files (`out/`)

- `out/savegame.txt` — Serialized game state, overwritten each time the player saves (`7` or `0`).
- `out/game_summary.txt` — Final game report containing the outcome, score, remaining Energy and Time, and objective checklist, written when the game ends.