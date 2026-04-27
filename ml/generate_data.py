"""
Synthetic training data generator for the optimization prediction model.
Generates feature vectors with rule-based labels simulating real compiler analysis output.
"""
import json
import random
import os
import numpy as np
import pandas as pd

def generate_sample():
    """Generate a single synthetic function feature vector with labels."""
    instruction_count = random.randint(5, 200)
    basic_block_count = random.randint(1, max(2, instruction_count // 5))
    max_loop_depth = random.choices([0, 1, 2, 3], weights=[30, 40, 20, 10])[0]
    branch_count = random.randint(0, basic_block_count)
    variable_count = random.randint(1, max(2, instruction_count // 3))
    function_call_count = random.randint(0, 10)
    cyclomatic_complexity = branch_count + 1
    dead_code_count = random.choices(
        [0, 1, 2, 3, 5], weights=[50, 25, 15, 7, 3]
    )[0]
    redundant_computation_count = random.choices(
        [0, 1, 2, 3], weights=[60, 25, 10, 5]
    )[0]
    loop_inefficiency_count = random.choices(
        [0, 1, 2], weights=[70, 20, 10]
    )[0] if max_loop_depth > 0 else 0
    has_unreachable_code = random.random() < 0.1
    execution_path_count = random.randint(1, 2 ** min(branch_count, 5))

    # --- Rule-based labeling ---
    score = 0.0
    score += dead_code_count * 8
    score += redundant_computation_count * 12
    score += loop_inefficiency_count * 15 * max(max_loop_depth, 1)
    score += (10 if has_unreachable_code else 0)
    score += max(0, cyclomatic_complexity - 5) * 2

    if score < 5:
        optimization_level = 0   # none
    elif score < 20:
        optimization_level = 1   # minor
    elif score < 50:
        optimization_level = 2   # moderate
    else:
        optimization_level = 3   # major

    expected_gain = min(100, max(0, int(score * 1.2 + random.gauss(0, 5))))

    return {
        "instruction_count": instruction_count,
        "basic_block_count": basic_block_count,
        "max_loop_depth": max_loop_depth,
        "branch_count": branch_count,
        "variable_count": variable_count,
        "function_call_count": function_call_count,
        "cyclomatic_complexity": cyclomatic_complexity,
        "dead_code_count": dead_code_count,
        "redundant_computation_count": redundant_computation_count,
        "loop_inefficiency_count": loop_inefficiency_count,
        "has_unreachable_code": int(has_unreachable_code),
        "execution_path_count": execution_path_count,
        "optimization_level": optimization_level,
        "expected_gain": expected_gain,
    }

def main():
    random.seed(42)
    np.random.seed(42)

    n_samples = 2000
    data = [generate_sample() for _ in range(n_samples)]
    df = pd.DataFrame(data)

    os.makedirs("ml/data", exist_ok=True)
    csv_path = "ml/data/training_data.csv"
    df.to_csv(csv_path, index=False)
    print(f"Generated {n_samples} samples -> {csv_path}")

    print("\nLabel distribution:")
    print(df["optimization_level"].value_counts().sort_index())
    print(f"\nExpected gain stats:")
    print(df["expected_gain"].describe())

if __name__ == "__main__":
    main()
