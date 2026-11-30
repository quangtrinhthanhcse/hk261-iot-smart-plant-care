"""Train RandomForest classifier for PC IoT Gateway (T09)."""

from pathlib import Path
import random
import joblib
import pandas as pd
from sklearn.ensemble import RandomForestClassifier
from sklearn.metrics import classification_report, confusion_matrix
from sklearn.model_selection import train_test_split

AI_DIR = Path(__file__).resolve().parent
DATASET_PATH = AI_DIR / "dataset" / "nursery_data.csv"
MODEL_PATH = AI_DIR / "models" / "nursery_rf.joblib"
FEATURES = ["temperature", "humidity", "soil_moisture", "light"]


def generate_initial_dataset(path: Path, n_samples: int = 400) -> None:
    """Create a starter dataset if real sensor logs have not been collected yet."""
    random.seed(42)
    rows = []
    for _ in range(n_samples):
        temp = round(random.uniform(22.0, 38.0), 1)
        humi = round(random.uniform(40.0, 90.0), 1)
        soil = random.randint(10, 90)
        light = random.randint(200, 3800)

        if temp >= 33.0:
            label = "HEAT_STRESS"
        elif soil < 35:
            label = "NEED_WATER"
        elif light < 1200:
            label = "LOW_LIGHT"
        else:
            label = "OPTIMAL"

        rows.append([temp, humi, soil, light, label])

    df = pd.DataFrame(rows, columns=FEATURES + ["label"])
    path.parent.mkdir(parents=True, exist_ok=True)
    df.to_csv(path, index=False)
    print(f"Generated starter dataset at {path} ({len(df)} rows)")


def main() -> None:
    if not DATASET_PATH.is_file():
        generate_initial_dataset(DATASET_PATH)

    df = pd.read_csv(DATASET_PATH)
    X = df[FEATURES]
    y = df["label"]

    X_train, X_test, y_train, y_test = train_test_split(
        X, y, test_size=0.25, random_state=42, stratify=y
    )

    clf = RandomForestClassifier(n_estimators=80, max_depth=8, random_state=42)
    clf.fit(X_train, y_train)

    y_pred = clf.predict(X_test)
    print("=== Classification Report ===")
    print(classification_report(y_test, y_pred))
    print("=== Confusion Matrix ===")
    print(confusion_matrix(y_test, y_pred))

    MODEL_PATH.parent.mkdir(parents=True, exist_ok=True)
    joblib.dump(clf, MODEL_PATH)
    print(f"Saved trained model to {MODEL_PATH}")


if __name__ == "__main__":
    main()
