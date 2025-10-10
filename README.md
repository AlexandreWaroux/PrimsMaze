# Prim's Algorithm Maze Generator (SFML)

A visual implementation of **Prim’s Algorithm** for maze generation, written in **C++** using **SFML**.  
Created as a **personal project** by *Alexandre Waroux* during the first year of Computer Science studies.

---

## Overview

This project demonstrates how **Prim’s Algorithm** can be used to procedurally generate a maze step-by-step in real time.  
Each cell in the grid uses **bit flags** to represent open paths (North, South, East, West) and states such as *IN* or *FRONTIER*.

The maze is displayed using **SFML**, with color-coded visualization:
- 🟧 **Visited cells** (part of the maze)
- 🟥 **Frontier cells** (edges being explored)
- 🟦 **Unvisited cells**

---

## Features

- Real-time visualization of Prim’s algorithm  
- Fully generated maze using **bitwise operations**  
- Adjustable maze size and random seed via command-line arguments  
- Centered and dynamically scaled rendering using SFML  
- Clean code with extensive comments explaining every step  

---

## How It Works

1. The algorithm starts from a random or central cell.
2. It marks neighboring cells as *frontiers*.
3. It randomly picks one frontier and connects it to an existing cell in the maze.
4. The process repeats until all cells are included.

Each cell stores:
- **Wall openings** (NORTH, SOUTH, EAST, WEST)
- **Flags** like `IN` (part of the maze) or `FRONTIER` (on the edge of exploration)

The use of **bit masks** allows efficient management of multiple states using binary logic.

---

## How to Run

### Requirements
- C++17 or higher  
- SFML 2.5+

### Compilation
Using g++:
```bash
g++ gPrims.cpp -o maze -lsfml-graphics -lsfml-window -lsfml-system
./maze (you can choose width and height as arguments 1 and 2, and seed as argument 3)
