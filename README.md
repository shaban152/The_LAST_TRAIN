# The Last Train — Modular C++ Console Simulation Engine

**The Last Train** is a deterministic, text-based C++17 simulation set inside a 5-floor, 20-room railway station building. Players manage bounded **Energy** and **Time** (`[0, 100]`) to explore rooms, gather clues and tools, repair Lift 2, unlock the security cabinet (code `427`), rescue stranded passengers, and prepare the train at `F5-R2` for departure (maximum score: **520 points** across **13 objectives**).

## Project Structure & Source Modules

```text
The_LAST_TRAIN/
├── include/                 # Header files defining constants, array bounds, and module interfaces
├── src/
│   └── core/
│       ├── main_core.cpp         # Entry point (main()); initializes state & invokes file loaders
│       ├── simulator.cpp         # Core loop (runSimulation()), session setup, command dispatch & audit log
│       ├── level.cpp             # ASCII map parser (loadBuildingMap()), initial state loader & BFS validator
│       ├── physics.cpp           # Room adjacency, traversal rules (canTraverse()), resource & inventory logic
│       ├── switches.cpp          # Puzzle/mechanism transitions (fuse panel installation, cabinet code 427)
│       ├── viewer_iface_core.cpp # Decoupled console HUD, exits, room details, ASCII map & objective checklist
│       ├── logger.cpp            # Save/load serialization (out/savegame.txt) & summary export (out/game_summary.txt)
│       └── util.cpp              # C-string trimming, case conversion, safe copying & integer clamping
├── data/
│   ├── building.txt         # 5-floor ASCII station blueprint (connectors & 16 entity symbols)
│   └── initial-state.txt    # Deterministic initial player position, resources, and starting parameters
├── out/                     # Target output directory for savegame.txt and game_summary.txt
└── README.md                # Build, execution, and determinism verification instructions
```

## 1. Build Instructions

Ensure the `out/` directory exists in the project root (so `logger.cpp` can write `savegame.txt` and `game_summary.txt`), then compile all 8 C++ source files into `game.exe` using `g++`:

### Windows (PowerShell / MinGW)

```powershell
New-Item -ItemType Directory -Force -Path out
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o game.exe
```

### Linux / macOS

```bash
mkdir -p out
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o game
```

## 2. Running the Simulation

Always run the executable from the **project root directory** so relative paths to `data/building.txt`, `data/initial-state.txt`, and `out/` resolve properly:

```powershell
# Windows
.\game.exe

# Linux / macOS
./game
```

### Step-by-Step Gameplay Flow

1. **Session Mode:** Enter **`N`** to start a new session from `data/initial-state.txt`, or **`L`** to resume a saved session from `out/savegame.txt`.

2. **Starting Room Validation:** When starting a new game, enter a starting room ID in `F<floor>-R<room>` format (e.g., **`F1-R1`**). `validateStartingRoom()` runs a Breadth-First Search (BFS) to ensure `F1-R2` (the Master Key `<`) is reachable without starting items:

   * **Accepted (9 rooms):** `F1-R1` through `F1-R4`, `F2-R1` through `F2-R4`, and `F3-R1`.

   * **Rejected (11 rooms):** `F3-R2` through `F3-R4` (blocked by locked door `L`) and Floors 4–5 (blocked by offline Lift 2).

3. **Interactive Commands:**

| Category | Commands | Description & Resource Cost |
| :--- | :--- | :--- |
| **Movement** | `MOVE <ROOM_ID>` / `GO <ROOM_ID>` | Move to an adjacent room (`-2` to `-4` Energy, `-2` to `-5` Time depending on passage) |
| **Exploration** | `INSPECT` / `SEARCH` | Reveal room entities and record clue digits `4`, `2`, `7` (`-2` Energy, `-2` Time) |
| **Items** | `TAKE <ITEM>` / `COLLECT <ITEM>` | Pick up tools/clues into inventory or consume instant boosters (`-1` Energy, `-1` Time) |
| **Interactions** | `USE <ITEM>`, `PREPARE`, `UNLOCK <CODE>` | Install Fuse (`*`) + Lift Pass (`(`) in `F3-R4`, unlock cabinet `427` in `F5-R1`, prepare train in `F5-R2` (`-2` Energy, `-2` Time) |
| **Free Info** | `LOOK`, `MAP`, `INV`, `OBJ`, `HELP` | View room details, ASCII building map, inventory, objectives, or command list (`0` Energy, `0` Time) |
| **Persistence** | `SAVE`, `LOAD`, `QUIT` | Save/restore `out/savegame.txt` or exit and generate `out/game_summary.txt` |

## 3. Verifying Deterministic File Outputs

The engine uses **zero random number generators** (`rand()`, `srand()`, `<random>`) and **zero system clock seeds**. Every run loads identical initial values from `data/initial-state.txt`, applies fixed integer deltas in `physics.cpp`, and records a step-by-step audit trail (`Command`, `Status`, `Energy`, `Time`, `Score`) in `out/game_summary.txt`.

### Step-by-Step Verification (Windows PowerShell)

1. **Create a repeatable command script (`deterministic_input.txt`):**

   ```powershell
   @"
   N
   F1-R1
   INSPECT
   MOVE F1-R2
   INSPECT
   TAKE KEY
   SAVE
   MOVE F1-R1
   MOVE F2-R1
   MOVE F3-R1
   MOVE F3-R2
   QUIT
   "@ | Set-Content deterministic_input.txt
   ```

2. **Execute Run 1 and archive its console and summary outputs:**

   ```powershell
   Get-Content deterministic_input.txt | .\game.exe > run1_console.txt
   Copy-Item out\game_summary.txt run1_summary.txt
   Copy-Item out\savegame.txt run1_savegame.txt
   ```

3. **Execute Run 2 with the exact same input script and archive its outputs:**

   ```powershell
   Get-Content deterministic_input.txt | .\game.exe > run2_console.txt
   Copy-Item out\game_summary.txt run2_summary.txt
   Copy-Item out\savegame.txt run2_savegame.txt
   ```

4. **Compare all generated files across both runs:**

   ```powershell
   fc.exe run1_console.txt run2_console.txt
   fc.exe run1_summary.txt run2_summary.txt
   fc.exe run1_savegame.txt run2_savegame.txt
   ```

   All three comparisons report `FC: no differences encountered`, proving 100% deterministic execution across console output, state serialization (`out/savegame.txt`), and step-by-step resource logs (`out/game_summary.txt`).

### Step-by-Step Verification (Linux / macOS Bash)

```bash
printf "N\nF1-R1\nINSPECT\nMOVE F1-R2\nINSPECT\nTAKE KEY\nSAVE\nMOVE F1-R1\nMOVE F2-R1\nQUIT\n" > deterministic_input.txt

./game < deterministic_input.txt > run1_console.txt && cp out/game_summary.txt run1_summary.txt
./game < deterministic_input.txt > run2_console.txt && cp out/game_summary.txt run2_summary.txt

diff -s run1_console.txt run2_console.txt
diff -s run1_summary.txt run2_summary.txt
```