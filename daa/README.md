# DP Visualizer (C++ Backend)

This project is an interactive Dynamic Programming visualizer. It features an interactive modern web frontend and a highly performant API backend written natively in C++.

## Project Structure

- `dp-visualizer.html`: The fully contained frontend visualizing algorithms beautifully.
- `backend.cpp`: The backend server handling the 0/1 Knapsack and LCS DP logic.
- `httplib.h` & `json.hpp`: Lightweight single-header C++ libraries for hosting the REST API and parsing JSON structures equivalently to previous backend infrastructures.

## How to Compile & Run

### 1. Compile the C++ Backend
You can compile the backend without needing any complex build scripts out of the box because we utilized self-contained C++ headers.

If you are using **g++** on your machine:
```bash
g++ -std=c++11 -O3 backend.cpp -o backend.exe
```

If you prefer **MSVC (Visual Studio Developer Command Prompt)**:
```cmd
cl /EHsc /O2 backend.cpp
```

### 2. Run the Server
Run the built executable:
```bash
./backend.exe
```
*(The API server will automatically begin listening on `http://localhost:5000`)*

### 3. Open the Frontend
You can double-click **`dp-visualizer.html`** straight from your file explorer to open it in your browser. It natively detects whether it is running as a local file and automatically points API requests to your localhost backend without any strict hosting environment required!

## Features
- **0/1 Knapsack:** Visualize the DP table and selection process interactively.
- **LCS (Longest Common Subsequence):** See how characters are matched and recursion paths unfold.
- **Interactive Controls:** Dynamically adjust visualization speed, loop logic manually via steps, and traverse traces.
