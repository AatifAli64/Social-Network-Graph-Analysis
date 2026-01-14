# Social Network Analysis: Shortest Paths & Influence Chains

This project is a C++ application that analyzes social network data using **Graph Theory** and **Dynamic Programming**. It features a custom-built interactive GUI using the **SFML (Simple and Fast Multimedia Library)** to visualize shortest paths and influence propagation.

---

## 🚀 Overview

The project is divided into two main analytical modules:

### Part 1: Graph-Based Shortest Path Analysis
In this module, we treat the social network as an **undirected graph** where:
* **Nodes:** Represent individual users.
* **Edges:** Represent the connection strength (weight). 
* **Logic:** A shorter edge weight indicates a stronger connection between two users.

### Part 2: Dynamic Programming on Influence Chains
Social networks are driven by influence. Every user has a specific **Influence Score**. This module finds the longest sequence of users where the influence level strictly increases at every step.

---

## 📊 Algorithms & Implementation

### 1. Shortest Path (Dijkstra vs. A*)
We implemented and compared two primary pathfinding algorithms:
* **Dijkstra’s Algorithm:** Explores the graph uniformly to guarantee the shortest path.
* **A* Search Algorithm:** Uses a **Heuristic Function $h(n)$** to speed up the search. 
    * **Heuristic:** We defined $h(n)$ as the "Degree of the Node" (total number of direct neighbors).
* **Benchmarking:** The application measures and displays the execution time for both, allowing a direct performance comparison.



### 2. Longest Influence Chain (DP)
To find the longest increasing path of influence scores, we utilized **Dynamic Programming with Memoization**:
* **State:** $DP[u]$ stores the length of the longest chain starting from user $u$.
* **Efficiency:** By storing previously calculated results, we avoid redundant computations, reducing the time complexity to $O(V + E)$.

---

## 🛠 Interactive SFML Features

The GUI is designed to be highly interactive, moving beyond static console outputs:

* **Node Dragging:** Users can grab any node (especially path nodes) and move them anywhere on the screen. The connecting lines update their positions in real-time.
* **Camera Controls:** * **Zoom:** Use the mouse wheel to zoom in on specific nodes or out for a global view.
    * **Pan:** Click and drag the background to move across large social graphs.
* **Live UI Sidebar:** A dedicated panel for inputting User IDs. It supports:
    * `TAB` to switch between "Start Node" and "Goal Node" fields.
    * `ENTER` to trigger the pathfinding algorithms and update statistics.

---

## ⚙️ Setup and Installation

### Prerequisites
* **C++ Compiler** (supporting C++17 or higher)
* **SFML Library** (Graphics, Window, System modules)
* **Data Files:** Ensure the following `.txt` files are in your project directory:
    * `social-network-proj-graph.txt`
    * `social-network-proj-Influences.txt`
    * `social-network-proj-LABELS.txt`

### Basic Compilation (g++)
```bash
g++ main.cpp -o SocialNetwork -lsfml-graphics -lsfml-window -lsfml-system
```
## ⌨️ Controls Reference

<div align="center">

| Action | Control |
| :--- | :--- |
| 🖱️ **Move Node** | `Left Click` + `Drag` on Node |
| 🗺️ **Pan Map** | `Left Click` + `Drag` on Background |
| 🔍 **Zoom In/Out** | `Scroll Mouse Wheel` |
| 🔄 **Switch Search Field** | <kbd>TAB</kbd> Key |
| ⚡ **Execute Algorithms** | <kbd>ENTER</kbd> Key |

</div>

## 🖼️ Program Interface

### Task 1: Shortest Path Analysis
<img src="./image_task1.png" width="800" alt="Task 1 Shortest Path">

### Task 2: Global Influence Chain
<img src="./image_task2.png" width="800" alt="Task 2 Influence Chain">