"""
Train RandomForest and (optionally) XGBoost models for optimization prediction.
Outputs:
  - ml/model/opt_classifier.joblib  (optimization level classifier)
  - ml/model/gain_regressor.joblib  (expected gain regressor)
"""
import os
import json
import numpy as np
import pandas as pd
from sklearn.model_selection import train_test_split, cross_val_score
from sklearn.ensemble import RandomForestClassifier, RandomForestRegressor
from sklearn.metrics import (
    classification_report, mean_absolute_error, r2_score
)
import joblib

FEATURE_COLS = [
    "instruction_count", "basic_block_count", "max_loop_depth",
    "branch_count", "variable_count", "function_call_count",
    "cyclomatic_complexity", "dead_code_count",
    "redundant_computation_count", "loop_inefficiency_count",
    "has_unreachable_code", "execution_path_count",
]

def train():
    csv_path = "ml/data/training_data.csv"
    if not os.path.exists(csv_path):
        print(f"Training data not found at '{csv_path}'. Run generate_data.py first.")
        return

    df = pd.read_csv(csv_path)
    X = df[FEATURE_COLS].values
    y_level = df["optimization_level"].values
    y_gain = df["expected_gain"].values

    X_train, X_test, yl_train, yl_test, yg_train, yg_test = train_test_split(
        X, y_level, y_gain, test_size=0.2, random_state=42
    )

    # --- Classifier: optimization level ---
    print("=" * 50)
    print("Training Optimization Level Classifier (RandomForest)")
    print("=" * 50)
    clf = RandomForestClassifier(
        n_estimators=100, max_depth=10, random_state=42, n_jobs=-1
    )
    clf.fit(X_train, yl_train)
    yl_pred = clf.predict(X_test)

    print("\nClassification Report:")
    print(classification_report(
        yl_test, yl_pred,
        target_names=["none", "minor", "moderate", "major"]
    ))

    cv_scores = cross_val_score(clf, X, y_level, cv=5, scoring="accuracy")
    print(f"5-Fold CV Accuracy: {cv_scores.mean():.4f} (+/- {cv_scores.std():.4f})")

    # Feature importance
    importances = clf.feature_importances_
    sorted_idx = np.argsort(importances)[::-1]
    print("\nFeature Importances:")
    for i in sorted_idx:
        print(f"  {FEATURE_COLS[i]:35s} {importances[i]:.4f}")

    # --- Regressor: expected gain ---
    print("\n" + "=" * 50)
    print("Training Expected Gain Regressor (RandomForest)")
    print("=" * 50)
    reg = RandomForestRegressor(
        n_estimators=100, max_depth=10, random_state=42, n_jobs=-1
    )
    reg.fit(X_train, yg_train)
    yg_pred = reg.predict(X_test)

    print(f"\nMAE:  {mean_absolute_error(yg_test, yg_pred):.2f}")
    print(f"R^2:  {r2_score(yg_test, yg_pred):.4f}")

    # Save models
    os.makedirs("ml/model", exist_ok=True)
    joblib.dump(clf, "ml/model/opt_classifier.joblib")
    joblib.dump(reg, "ml/model/gain_regressor.joblib")
    # Save feature column names for inference
    joblib.dump(FEATURE_COLS, "ml/model/feature_cols.joblib")
    print("\nModels saved to ml/model/")

    # Optionally try XGBoost if installed
    try:
        from xgboost import XGBClassifier, XGBRegressor
        print("\n" + "=" * 50)
        print("Training XGBoost models (bonus)")
        print("=" * 50)
        xgb_clf = XGBClassifier(
            n_estimators=100, max_depth=6, learning_rate=0.1,
            use_label_encoder=False, eval_metric="mlogloss", random_state=42
        )
        xgb_clf.fit(X_train, yl_train)
        yl_xgb = xgb_clf.predict(X_test)
        print("\nXGBoost Classification Report:")
        print(classification_report(
            yl_test, yl_xgb,
            target_names=["none", "minor", "moderate", "major"]
        ))
        joblib.dump(xgb_clf, "ml/model/opt_classifier_xgb.joblib")

        xgb_reg = XGBRegressor(
            n_estimators=100, max_depth=6, learning_rate=0.1, random_state=42
        )
        xgb_reg.fit(X_train, yg_train)
        yg_xgb = xgb_reg.predict(X_test)
        print(f"XGBoost MAE:  {mean_absolute_error(yg_test, yg_xgb):.2f}")
        print(f"XGBoost R^2:  {r2_score(yg_test, yg_xgb):.4f}")
        joblib.dump(xgb_reg, "ml/model/gain_regressor_xgb.joblib")
        print("XGBoost models saved.")
    except ImportError:
        print("\n(XGBoost not installed — skipping. Install with: pip install xgboost)")

if __name__ == "__main__":
    train()
