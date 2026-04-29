# CFG → PDA Conversion Simulator

> **Automata Theory Academic Project**  
> Context-Free Grammar to Pushdown Automaton Conversion with Step-by-Step Simulation

---

## Overview

This project implements a complete **CFG to PDA Conversion Simulator** that:

1. Accepts Context-Free Grammar (CFG) input in standard notation
2. Automatically converts the CFG to an equivalent Pushdown Automaton (PDA)
3. Displays all PDA transitions in a formatted table
4. Simulates PDA execution on a given input string — step by step
5. Visualises stack operations dynamically with push/pop animations
6. Determines whether the input string is **ACCEPTED** or **REJECTED**

---

## Features

| Feature | Description |
|---|---|
| CFG Parser | Parses multi-production grammars with `\|` alternation |
| PDA Converter | Standard Sipser/Linz algorithm: one-state PDA |
| Nondeterministic Simulator | IDDFS to find accepting computation path |
| Stack Visualisation | Animated, colour-coded stack display |
| Step Navigation | Previous / Next step controls with progress bar |
| Transition Highlighting | Active rule highlighted in transition table |
| Error Handling | Clear messages for invalid grammar or strings |
| Dark Cyberpunk UI | Professional interface for university demos |

---

## Technology Stack

### Frontend (Browser — no server required)
- **HTML5** — semantic layout
- **CSS3** — dark theme, animations, grid layout
- **JavaScript (ES6+)** — full PDA engine in the browser

### Backend (C — command-line tool)
- **C99** standard
- Modular: `cfg_parser`, `pda_converter`, `simulator`, `stack`, `utils`
- Compile with GCC (MinGW on Windows)

---

## Project Structure

```
CFG-PDA-Simulator/
│
├── frontend/
│   ├── index.html      ← Main UI (open in browser — no server needed)
│   ├── styles.css      ← Dark theme, animations
│   └── script.js       ← Full CFG→PDA engine + simulator
│
├── backend/
│   ├── main.c          ← Entry point, interactive + test mode
│   ├── cfg_parser.c/h  ← Grammar parser
│   ├── pda_converter.c/h ← CFG → PDA conversion
│   ├── simulator.c/h   ← PDA simulation engine (IDDFS)
│   ├── stack.c/h       ← Stack data structure
│   └── utils.c/h       ← Utility functions
│
└── README.md
```

---

## How to Run

### Frontend (Recommended — works immediately)

1. Open the `frontend/` folder
2. **Double-click `index.html`** to open in your browser
3. The full simulator runs entirely in your browser — no installation needed

### Backend (C — Command Line)

**Compile on Linux/macOS:**
```bash
cd backend
gcc -Wall -Wextra -o cfg_pda_sim \
    main.c cfg_parser.c pda_converter.c simulator.c stack.c utils.c
./cfg_pda_sim
```

**Compile on Windows (MinGW/GCC):**
```bat
cd backend
gcc -Wall -Wextra -o cfg_pda_sim.exe ^
    main.c cfg_parser.c pda_converter.c simulator.c stack.c utils.c
cfg_pda_sim.exe
```

**Run built-in test:**
```bash
./cfg_pda_sim --test
```

---

## CFG Input Format

```
S -> 0BB
B -> 0S | 1S | 0
```

- **Non-terminals**: Uppercase letters (`S`, `B`, `A`, ...)
- **Terminals**: Lowercase letters and digits (`0`, `1`, `a`, `b`, ...)
- **Alternation**: Use `|` to separate alternatives on the same line
- **Epsilon**: Use `ε` or leave RHS blank for empty string

---

## CFG → PDA Conversion Algorithm

The standard one-state PDA construction (Sipser, *Introduction to the Theory of Computation*):

| Rule | Transition | Description |
|---|---|---|
| Initialise | δ(q_start, ε, $) → (q, S$) | Push start symbol |
| Production A → α | δ(q, ε, A) → (q, α) | Replace non-terminal |
| Terminal a | δ(q, a, a) → (q, ε) | Match and consume |
| Accept | δ(q, ε, $) → (q_accept, ε) | Stack empty = accept |

---

## Sample Test Case

**Grammar:**
```
S -> 0BB
B -> 0S | 1S | 0
```

**Input String:** `010100`

**Expected Output:** `STRING ACCEPTED`

**Derivation:**
```
S → 0BB → 01SB → 010BBB → 0101SBB → 01010BB → 010100B → 010100
```

---

## Simulation Output Example

```
Step 01
  Rule   : INIT: push S$ (start symbol + bottom marker)
  Input  : 010100
  Stack  : S $

Step 02
  Rule   : S → 0BB
  Input  : 010100
  Stack  : 0 B B $

Step 03
  Rule   : MATCH: consume '0', pop '0'
  Input  : 10100
  Stack  : B B $

...

✓  STRING ACCEPTED
```

---

## Error Handling

The simulator detects and reports:
- Missing `->` in production rules
- Non-terminal not starting with uppercase
- Start symbol not present in grammar
- No valid transition (string rejected)
- Stack overflow / underflow

---

## Author

**1)Rudrasen Jadhav**
**2)Samarth Sawant**
**3)Ritesh Deshmukh**
**4)Atharva Patil**
**5)Gaurav Sarwade**
Second Year, Information Technology, VIT Pune. 
Subject:Automata Theory
Guide: Anuja Zade
