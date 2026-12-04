# Movhex — Route Optimisation on Dynamic Hexagonal Grids

An individual Computer Engineering project developed in C at Politecnico di Milano during the 2024–2025 academic year, as part of the Algorithms and Principles of Computer Science course.

Movhex computes the minimum travel cost between two cells in a hexagonal grid with mutable movement costs and directed air routes. The program processes commands from standard input and writes results to standard output.

## Implementation

- Dijkstra's shortest-path algorithm with a binary min-heap.
- Precomputed hexagonal neighbours to avoid recomputing adjacency during searches.
- A fixed-size cache of 200 query results, invalidated when the map or route costs change.
- Dynamically allocated shared storage for air routes, rather than a fixed route array for every cell.
- Linearised cell coordinates and dynamically allocated working arrays for pathfinding.

## Build and run

A C11-compatible compiler is required. On macOS or Linux:

```sh
cc -std=c11 -O2 -Wall -Wextra -Wpedantic movhex.c -o movhex
./movhex
```

Enter commands interactively, or redirect an input file into the executable.

## Example

Input:

```text
init 3 3
travel_cost 0 0 0 0
travel_cost 0 0 1 0
travel_cost 0 0 2 0
travel_cost 0 0 2 0
toggle_air_route 0 0 2 0
travel_cost 0 0 2 0
```

Output:

```text
OK
0
1
2
2
OK
1
```

The initial grid uses unit ground movement costs. Repeating the same query demonstrates the cache-compatible interface; adding an air route then reduces the minimum cost from 2 to 1.

## Command interface

| Command | Purpose |
| --- | --- |
| `init width height` | Initialise the map. |
| `change_cost x y v r` | Update costs around a cell within a radius. |
| `toggle_air_route x1 y1 x2 y2` | Add or remove a directed air route. |
| `travel_cost x1 y1 x2 y2` | Compute the minimum travel cost, or return `-1` when no path is available or coordinates are invalid. |

## Academic Context

- **University:** Politecnico di Milano
- **Course:** Algorithms and Data Structures
- **Degree:** BSc in Computer Engineering
- **Project type:** Individual
- **Final grade:** 30/30 cum laude (highest possible grade)

## Author and context

Matteo Botti — individual academic project, Politecnico di Milano.

This repository is a portfolio copy of the original implementation. The course specification is not redistributed. No open-source licence has been granted in this copy.
