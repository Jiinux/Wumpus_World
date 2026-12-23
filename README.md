# Wumpus World Explorer


## Description

A Knowledge-Based Agent for the Wumpus World, written in C++. The agent explores a 4x4 grid with pits, a Wumpus and gold. It represents its knowledge in propositional logic, proves which squares are safe with **Model Checking** or **Resolution**, moves between them with **BFS**, and, when no square is provably safe, takes the least risky one by **model counting**.

## Current Status (Week 15)

Done:
- Wumpus World environment (grid, pits, Wumpus, gold, percepts, movement, scoring)
- Random world generation with a BFS check that the gold is reachable safely
- Knowledge base with 32 propositional rules (`B_x_y <-> (P.. v P..)` and `S_x_y <-> (W.. v W..)`)
- **Model Checking** (truth-table enumeration) to decide if the KB entails facts such as `~P_1_2`
- **Agent loop:** perceive, infer safe squares, BFS to the nearest safe unvisited square, move
- **Resolution** (proof by refutation on CNF clauses), giving the same answers as Model Checking on 2560 test queries
- **Decision making under uncertainty:** risk of each frontier square by model counting; the agent takes the least risky square if its risk is below a limit
- **Comparison mode** (`bench`) for Model Checking vs Resolution and for different risk limits
- 31 automated tests (all passing)

Results on 200 random worlds (`./wumpus bench 200`):

| Strategy | Gold found | Deaths | Stopped safely | Average score |
|---|---|---|---|---|
| Model Checking, never risks | 81 | 0 | 119 | 401.3 |
| Resolution, never risks | 81 | 0 | 119 | 401.3 |
| Model Checking, risk up to 0.5 | 111 | 20 | 69 | 449.5 |

Both methods make identical decisions. Model Checking enumerated 15,659 models while Resolution made 43,268 resolution steps for the same decisions.

Planned:
- Week 16: Final experiments, final report, presentation

## Project Structure

| File | Description |
|---|---|
| `wumpus.cpp` | The whole project in one file: environment (`World`), `KnowledgeBase` with Model Checking and Resolution, `Agent` with BFS and risk-based decisions, tests, comparison, manual and automatic play. Each week is added to this same file (see the commit history). |
| `README.md` | This file |

## Requirements

- A C++17 compiler (g++ recommended)

## Build

```
g++ -std=c++17 -O2 -o wumpus wumpus.cpp
```

## Run

Run the automated tests:

```
./wumpus test
```

Let the agent play alone (the number is the world seed) and print its reasoning:

```
./wumpus auto 4
```

Choose the method (`mc` or `res`) and the risk limit (0 = never risk):

```
./wumpus auto 4 res 0.5
```

Compare strategies on N random worlds:

```
./wumpus bench 200
```

Play manually (omit the number for a random world):

```
./wumpus 3
```

Manual controls: `u` up, `d` down, `l` left, `r` right, `m` show full map, `k` show the agent's KB facts, `q` quit.

Map legend: `A` agent, `P` pit, `W` Wumpus, `G` gold, `.` empty.

On Windows PowerShell use `.\wumpus.exe` instead of `./wumpus`.

## How It Works

1. The agent senses Breeze, Stench or Glitter on its square and tells the KB.
2. For each unvisited neighbour, Model Checking tries every True/False assignment of the unknown symbols. If `~P` and `~W` hold in all models where the KB is true, the square is **proven safe**.
   **Resolution** does the same by refutation: it adds the negated query to the KB as CNF clauses and resolves pairs of clauses until the empty clause appears.
3. BFS finds the shortest path through safe squares to the nearest unvisited safe square, and the agent moves there.
4. If no square is provably safe, the agent counts the models of the frontier squares (pits 20% each, one Wumpus) to get the risk of each, and takes the least risky one if its risk is below the limit.
5. The agent stops when it finds the gold or when nothing is left below the risk limit.

## Rules of the World

- The grid is 4x4 and the agent starts at (1,1), which is always safe.
- **Breeze** is felt in squares next to a pit.
- **Stench** is felt in squares next to the Wumpus.
- **Glitter** is felt in the square that has the gold.
- **Bump** is felt when the agent hits a wall.
- Score: -1 per move, -1000 for falling into a pit or entering the Wumpus square, +1000 for reaching the gold.

## Work Division

| Task | Responsible |
|---|---|
| `World` class (grid, percepts, movement, scoring, BFS check) | Jehad Awad (Week 13) |
| `KnowledgeBase` rules and `Agent` skeleton | Moness Algmati (Week 13) |
| `Agent` loop and BFS navigation | Jehad Awad (Week 14) |
| Model Checking (`entails`) | Moness Algmati (Week 14) |
| Decision making under uncertainty (risk by model counting) | Jehad Awad (Week 15) |
| Resolution (`entailsResolution`) and the comparison | Moness Algmati (Week 15) |
| Shared types and tests | Both |

## References

1. S. Russell and P. Norvig, *Artificial Intelligence: A Modern Approach*, 4th ed. Pearson, 2021.
2. M. Thielscher, "FLUX: A Logic Programming Method for Reasoning Agents," *Theory and Practice of Logic Programming*, 2005.
3. C. Bădică and A. Bădică, "A frame and first-order logic solution for the Wumpus World: twice in Flora-2," 2023.
4. AIMA code repository: https://github.com/aimacode