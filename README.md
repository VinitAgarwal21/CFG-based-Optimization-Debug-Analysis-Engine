# CFG-based Optimization & Debug Analysis Engine

A modular compiler analysis pipeline that parses C code, generates intermediate representation (IR), builds Control Flow Graphs (CFGs), performs data flow analysis, detects optimization opportunities, and uses machine learning to predict optimization impact.

## Architecture

```
┌──────────┐    ┌────────┐    ┌──────────┐    ┌─────────────┐
│  C Source │───>│ Lexer  │───>│  Parser  │───>│     AST     │
│   File    │    │        │    │(Recursive│    │ (Abstract   │
│           │    │Tokenize│    │ Descent) │    │ Syntax Tree)│
└──────────┘    └────────┘    └──────────┘    └──────┬──────┘
                                                      │
                              ┌────────────────────────┤
                              │                        │
                              v                        v
                    ┌──────────────────┐    ┌──────────────────┐
                    │  IR Generator    │    │   Dependency      │
                    │  (3-Address Code)│    │   Analyzer        │
                    └────────┬─────────┘    │  (Call Graph)     │
                             │              └──────────────────┘
                             v
                    ┌──────────────────┐
                    │   CFG Builder    │
                    │ (Basic Blocks +  │
                    │  Control Edges)  │
                    └────────┬─────────┘
                             │
              ┌──────────────┼──────────────┐
              v              v              v
    ┌────────────────┐ ┌──────────┐ ┌──────────────┐
    │  Data Flow     │ │  Cost    │ │    Debug      │
    │  Analysis      │ │  Model   │ │   Analysis    │
    │ - Liveness     │ │          │ │ - Unreachable │
    │ - Reaching Def │ │          │ │ - False Conds │
    └───────┬────────┘ └────┬─────┘ │ - Exec Paths │
            │               │       └──────┬───────┘
            v               │              │
    ┌────────────────┐      │              │
    │  Optimization  │      │              │
    │  - Dead Code   │      │              │
    │  - Redundancy  │      │              │
    │  - Loop Ineff. │      │              │
    └───────┬────────┘      │              │
            │               │              │
            └───────────────┼──────────────┘
                            v
              ┌──────────────────────┐
              │    Export Layer       │
              │ - Graphviz DOT       │
              │ - JSON Features      │
              └──────────┬───────────┘
                         │
                         v
              ┌──────────────────────┐
              │   ML Model (Python)  │
              │  - RandomForest      │
              │  - XGBoost (optional)│
              │  Predict: opt level  │
              │  + expected gain     │
              └──────────────────────┘
```

## Project Structure

```
CFG/
├── CMakeLists.txt                  # C++ build configuration
├── requirements.txt                # Python dependencies
├── README.md
├── .gitignore
│
├── include/cfg_engine/             # C++ headers
│   ├── lexer.h                     # Tokenizer
│   ├── ast.h                       # AST node definitions
│   ├── parser.h                    # Recursive descent parser
│   ├── ir.h                        # IR instructions + generator
│   ├── cfg.h                       # CFG data structures + builder
│   ├── dataflow.h                  # Liveness & reaching definitions
│   ├── cost_model.h                # Instruction/loop/branch metrics
│   ├── optimizer.h                 # Dead code, redundancy, loop inefficiency
│   ├── debug_analysis.h            # Unreachable code, false conditions, paths
│   ├── dependency.h                # Function call graph analysis
│   ├── graphviz_export.h           # DOT file generation
│   └── json_export.h               # JSON feature export
│
├── src/                            # C++ implementations
│   ├── lexer.cpp
│   ├── parser.cpp
│   ├── ir.cpp
│   ├── cfg.cpp
│   ├── dataflow.cpp
│   ├── cost_model.cpp
│   ├── optimizer.cpp
│   ├── debug_analysis.cpp
│   ├── dependency.cpp
│   ├── graphviz_export.cpp
│   ├── json_export.cpp
│   └── main.cpp                    # Pipeline orchestrator
│
├── ml/                             # Python ML pipeline
│   ├── generate_data.py            # Synthetic training data generator
│   ├── train.py                    # Model training (RF + XGBoost)
│   ├── inference.py                # Run predictions on features.json
│   ├── data/                       # Generated training data (gitignored)
│   └── model/                      # Trained models (gitignored)
│
├── samples/                        # Sample C input files
│   ├── sample1.c                   # Comprehensive test (dead code, loops, etc.)
│   └── sample2.c                   # Fibonacci, GCD, power functions
│
└── output/                         # Analysis outputs (gitignored)
    ├── *.dot                       # Graphviz CFG files
    └── features.json               # ML feature vectors
```

## Setup

### Prerequisites

- **C++ compiler** with C++17 support (GCC 8+, Clang 7+, MSVC 2019+)
- **CMake** 3.14+
- **Python** 3.8+
- **Graphviz** (optional, for rendering DOT files)

### Build the C++ Engine

```bash
# Create build directory and compile
mkdir build && cd build
cmake ..
cmake --build . --config Release

# The executable is placed at the project root
# Windows: cfg_engine.exe
# Linux/macOS: cfg_engine
```

### Setup Python ML Environment

```bash
# Create virtual environment (recommended)
python -m venv .venv
source .venv/bin/activate    # Linux/macOS
.venv\Scripts\activate       # Windows

# Install dependencies
pip install -r requirements.txt
```

## How to Run

### 1. Run the C++ Analysis Engine

```bash
# Analyze a sample file (outputs go to output/ directory)
./cfg_engine samples/sample1.c

# Specify custom output directory
./cfg_engine samples/sample2.c --output-dir my_output
```

This runs the **full pipeline** and prints:
1. Token count
2. Parsed functions
3. Generated 3-address IR code
4. CFG statistics (blocks, edges)
5. Liveness & reaching definition results
6. Cost model metrics
7. Optimization issues found
8. Debug analysis results
9. Function dependency graph
10. File paths of exported DOT and JSON

### 2. Render CFG Visualizations

```bash
# Convert DOT files to PNG (requires Graphviz)
dot -Tpng output/main_cfg.dot -o output/main_cfg.png
dot -Tpng output/dependency_graph.dot -o output/dependency_graph.png

# Or view DOT files in any Graphviz viewer
```

### 3. Train the ML Model

```bash
# Step 1: Generate synthetic training data
python ml/generate_data.py

# Step 2: Train models
python ml/train.py
```

### 4. Run ML Inference on Analysis Output

```bash
# Use the features.json exported by the C++ engine
python ml/inference.py output/features.json
```

## Sample Output

### IR (3-Address Code)
```
FUNC_BEGIN compute
compute_entry:
  _t0 = a ADD b
  sum = _t0
  _t1 = a SUB b
  diff = _t1
  _t2 = 42
  unused_var = _t2
  _t3 = sum MUL diff
  result = _t3
  return result
FUNC_END compute
```

### Cost Model
```
Cost for 'compute':
  Instructions:    9
  Basic Blocks:    1
  Max Loop Depth:  0
  Branches:        0
  Variables:       4
  Function Calls:  0
  Cyclomatic Cmplx:1
```

### Optimization Analysis
```
[DEAD CODE] Variable 'unused_var' defined but never used after (block 0, instr 5)
[LOOP INEFF] Loop-invariant computation at depth 1: a MUL b can be hoisted
```

### ML Prediction
```
Function: loop_invariant_example
  Predicted Optimization Level: 2 (moderate)
  Confidence: none=5%  minor=18%  moderate=62%  major=15%
  Expected Performance Gain: 28.5%
  Recommendations:
    - Hoist 1 loop-invariant expression(s)
```

## Components Detail

| Component | Description |
|-----------|-------------|
| **Lexer** | Tokenizes C source into keywords, identifiers, operators, literals |
| **Parser** | Recursive descent parser for C subset (functions, control flow, expressions) |
| **IR Generator** | Lowers AST to three-address code with temporaries and labels |
| **CFG Builder** | Constructs basic blocks from IR, creates control flow edges |
| **Liveness Analysis** | Backward dataflow: which variables are live at each point |
| **Reaching Definitions** | Forward dataflow: which definitions reach each point |
| **Cost Model** | Computes instruction count, loop depth, branches, cyclomatic complexity |
| **Optimizer** | Detects dead code (via liveness), redundant CSE, loop-invariant code |
| **Debug Analyzer** | Finds unreachable blocks (BFS), always-false conditions, enumerates paths |
| **Dependency Graph** | AST-based call graph, detects unused/missing function definitions |
| **Graphviz Export** | Generates DOT files for CFG and dependency graph visualization |
| **JSON Export** | Serializes per-function features for ML consumption |
| **ML Classifier** | RandomForest/XGBoost predicting optimization level (0-3) |
| **ML Regressor** | RandomForest/XGBoost predicting expected performance gain (%) |

## Supported C Subset

The parser handles the following C constructs:
- Function definitions with parameters
- Variable declarations (`int`, `float`, `double`, `char`, `void`)
- Arithmetic expressions (`+`, `-`, `*`, `/`, `%`)
- Comparison operators (`<`, `>`, `<=`, `>=`, `==`, `!=`)
- Logical operators (`&&`, `||`, `!`)
- Control flow: `if`/`else`, `while`, `for`
- `return` statements
- Function calls
- Nested scopes (blocks)
- Single-line (`//`) and block (`/* */`) comments

## License

MIT License
