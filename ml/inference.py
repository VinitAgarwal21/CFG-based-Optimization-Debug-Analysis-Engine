"""
Run inference on feature JSON exported by the C++ engine.
Usage: python ml/inference.py output/features.json
"""
import sys
import os
import json
import joblib
import numpy as np

LEVEL_NAMES = {0: "none", 1: "minor", 2: "moderate", 3: "major"}

def load_models():
    """Load trained models. Falls back to XGBoost variants if available."""
    model_dir = "ml/model"
    clf_path = os.path.join(model_dir, "opt_classifier.joblib")
    reg_path = os.path.join(model_dir, "gain_regressor.joblib")
    cols_path = os.path.join(model_dir, "feature_cols.joblib")

    if not os.path.exists(clf_path):
        print("Error: Trained models not found. Run train.py first.")
        sys.exit(1)

    clf = joblib.load(clf_path)
    reg = joblib.load(reg_path)
    feature_cols = joblib.load(cols_path)
    return clf, reg, feature_cols

def run_inference(json_path):
    """Load features JSON and run predictions."""
    clf, reg, feature_cols = load_models()

    with open(json_path) as f:
        data = json.load(f)

    functions = data.get("functions", [])
    if not functions:
        print("No function data found in JSON.")
        return

    print("=" * 70)
    print(f"  ML OPTIMIZATION PREDICTIONS — {len(functions)} function(s)")
    print("=" * 70)

    for func in functions:
        name = func.get("name", "unknown")

        # Build feature vector in the same order as training
        features = []
        for col in feature_cols:
            val = func.get(col, 0)
            if isinstance(val, bool):
                val = int(val)
            features.append(val)

        X = np.array([features])
        level = clf.predict(X)[0]
        level_proba = clf.predict_proba(X)[0]
        gain = reg.predict(X)[0]

        print(f"\nFunction: {name}")
        print(f"  Predicted Optimization Level: {level} ({LEVEL_NAMES.get(level, '?')})")
        print(f"  Confidence: ", end="")
        for i, prob in enumerate(level_proba):
            print(f"{LEVEL_NAMES.get(i, '?')}={prob:.2%}  ", end="")
        print()
        print(f"  Expected Performance Gain: {max(0, gain):.1f}%")

        # Detailed recommendations
        print(f"  Recommendations:")
        if func.get("dead_code_count", 0) > 0:
            print(f"    - Remove {func['dead_code_count']} dead code instruction(s)")
        if func.get("redundant_computation_count", 0) > 0:
            print(f"    - Eliminate {func['redundant_computation_count']} redundant computation(s)")
        if func.get("loop_inefficiency_count", 0) > 0:
            print(f"    - Hoist {func['loop_inefficiency_count']} loop-invariant expression(s)")
        if func.get("has_unreachable_code", False):
            print(f"    - Remove unreachable code blocks")
        if func.get("dead_code_count", 0) == 0 and \
           func.get("redundant_computation_count", 0) == 0 and \
           func.get("loop_inefficiency_count", 0) == 0 and \
           not func.get("has_unreachable_code", False):
            print(f"    - Code is already well-optimized")

    print("\n" + "=" * 70)

def main():
    if len(sys.argv) < 2:
        print("Usage: python ml/inference.py <features.json>")
        print("Example: python ml/inference.py output/features.json")
        sys.exit(1)

    json_path = sys.argv[1]
    if not os.path.exists(json_path):
        print(f"Error: File '{json_path}' not found.")
        sys.exit(1)

    run_inference(json_path)

if __name__ == "__main__":
    main()
