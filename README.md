# Wumpus World Explorer

## Description

A Knowledge-Based Agent for the Wumpus World, written in C++. The agent explores a 4x4 grid with pits, a Wumpus and gold. It uses propositional logic to infer which squares are safe and to reach the gold. The final version will compare **Model Checking** and **Resolution** in time and number of inferences.

## Current Status (Week 2 Milestone)

Done:
- Wumpus World environment (grid, pits, Wumpus, gold, percepts, movement, scoring)
- Random world generation with a BFS check that the gold is reachable safely
- Knowledge base with 32 propositional rules (`B_x_y <-> (P.. v P..)` and `S_x_y <-> (W.. v W..)`)
- Agent skeleton that converts percepts into KB facts
- 12 automated tests (all passing)

Planned:
- Week 14: Agent loop + BFS navigation, Model Checking
- Week 15: Decision making, Resolution, comparison
- Week 16: Experiments, final report, presentation

## Project Structure

| File | Description |
|---|---|
| `wumpus_week1.cpp` | Environment (`World`), knowledge base (`KnowledgeBase`), `Agent` skeleton, tests, and a manual play mode |
| `README.md` | This file |

## Requirements

- A C++17 compiler (g++ recommended)

## Build

```
g++ -std=c++17 -o wumpus wumpus_week1.cpp
```

## Run

Run the automated tests:

```
./wumpus test          # Windows PowerShell: .\wumpus.exe test
```

Play manually (the number is the world seed; omit it for a random world):

```
./wumpus 3             # Windows PowerShell: .\wumpus.exe 3
```

Controls: `u` up, `d` down, `l` left, `r` right, `m` show full map, `k` show the agent's KB facts, `q` quit.

Map legend: `A` agent, `P` pit, `W` Wumpus, `G` gold, `.` empty.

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
| `World` class (grid, percepts, movement, scoring, BFS check) | Jehad Awad |
| `KnowledgeBase` class (rules, facts) and `Agent` skeleton | Moness Algmati |
| Shared types and tests | Both |

## References

1. S. Russell and P. Norvig, *Artificial Intelligence: A Modern Approach*, 4th ed. Pearson, 2021.
2. M. Thielscher, "FLUX: A Logic Programming Method for Reasoning Agents," *Theory and Practice of Logic Programming*, 2005.
3. C. Bădică and A. Bădică, "A frame and first-order logic solution for the Wumpus World: twice in Flora-2," 2023.
4. AIMA code repository: https://github.com/aimacode