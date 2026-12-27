import sys
from pathlib import Path

QA_DIRECTORY = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(QA_DIRECTORY / "VisualRegression"))
sys.path.insert(0, str(QA_DIRECTORY / "Performance"))
