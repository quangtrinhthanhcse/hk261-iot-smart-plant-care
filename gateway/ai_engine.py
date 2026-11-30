"""AI inference engine for Smart Plant Care PC Gateway (T09)."""

from pathlib import Path
import joblib
import pandas as pd


class NurseryAIEngine:
    """Predicts nursery condition from sensor readings and recommends actuator states."""

    FEATURE_NAMES = ["temperature", "humidity", "soil_moisture", "light"]

    def __init__(self, model_path: str | Path | None = None):
        self.model = None
        self.model_path = Path(model_path) if model_path else None
        self._load_model()

    def _load_model(self) -> None:
        if self.model_path and self.model_path.is_file():
            try:
                self.model = joblib.load(self.model_path)
                print(f"[AI] Loaded model from {self.model_path}")
            except Exception as exc:
                print(f"[AI] Failed to load model ({exc}), using rule fallback.")
                self.model = None
        else:
            print("[AI] Model file not found yet; using transparent rule-based fallback.")

    @staticmethod
    def _fallback_label(temperature: float, humidity: float, soil_moisture: int, light: int) -> str:
        if temperature >= 33.0:
            return "HEAT_STRESS"
        if soil_moisture < 35:
            return "NEED_WATER"
        if light < 1200:
            return "LOW_LIGHT"
        return "OPTIMAL"

    @staticmethod
    def _actions_for_label(label: str, temperature: float, soil_moisture: int, light: int) -> dict[str, bool]:
        return {
            "pump": label == "NEED_WATER" or soil_moisture < 35,
            "fan": label == "HEAT_STRESS" or temperature >= 33.0,
            "led": label == "LOW_LIGHT" or light < 1200,
        }

    def predict(self, temperature: float, humidity: float, soil_moisture: int, light: int) -> tuple[str, dict[str, bool]]:
        if self.model is not None:
            features = pd.DataFrame(
                [[temperature, humidity, soil_moisture, light]],
                columns=self.FEATURE_NAMES,
            )
            label = str(self.model.predict(features)[0])
        else:
            label = self._fallback_label(temperature, humidity, soil_moisture, light)

        actions = self._actions_for_label(label, temperature, soil_moisture, light)
        return label, actions
