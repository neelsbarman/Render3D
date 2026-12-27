"""Checks the files that are shared between the engine, the agent and the backend."""

import json

import jsonschema
import pytest

from conftest import QA_DIRECTORY

RESULT_SCHEMA = json.loads((QA_DIRECTORY / "Contracts" / "test-result.schema.json").read_text(encoding="utf-8"))
SUITE_SCHEMA = json.loads((QA_DIRECTORY / "Contracts" / "test-suite.schema.json").read_text(encoding="utf-8"))
SUITE_FILES = sorted((QA_DIRECTORY / "TestSuites").glob("*.json"))
SCENE_DIRECTORY = QA_DIRECTORY.parent / "Engine" / "scenes"

VALID_RESULT = {
    "status": "Completed", "engineVersion": "1.0.0", "graphicsApi": "OpenGL", "scene": "PBRScene",
    "resolution": {"width": 1920, "height": 1080}, "durationMs": 1234.5, "errorMessage": None,
    "metrics": {"frameCount": 600, "averageFps": 120.5, "averageFrameTimeMs": 8.3, "p95FrameTimeMs": 9.7,
                "cpuFrameTimeMs": 1.2, "gpuFrameTimeMs": None, "drawCalls": 500, "objectCount": 499,
                "memoryBytes": 1000000},
    "artifacts": {"screenshot": "actual.png", "log": "engine.log"},
}


def test_valid_result_is_accepted():
    jsonschema.validate(VALID_RESULT, RESULT_SCHEMA)


@pytest.mark.parametrize("change", [
    {"status": "Maybe"}, {"graphicsApi": "Vulkan"}, {"resolution": {"width": 0, "height": 10}},
    {"metrics": {"averageFps": 1}}, {"artifacts": {}},
])
def test_invalid_results_are_rejected(change):
    with pytest.raises(jsonschema.ValidationError):
        jsonschema.validate({**VALID_RESULT, **change}, RESULT_SCHEMA)


@pytest.mark.parametrize("path", SUITE_FILES, ids=lambda path: path.stem)
def test_suites_follow_the_schema(path):
    jsonschema.validate(json.loads(path.read_text(encoding="utf-8")), SUITE_SCHEMA)


def test_suite_names_are_unique():
    names = [json.loads(path.read_text(encoding="utf-8"))["name"] for path in SUITE_FILES]
    assert len(names) == len(set(names)) and len(names) >= 3


def test_scenes_fixed_by_a_suite_exist():
    for path in SUITE_FILES:
        scene = json.loads(path.read_text(encoding="utf-8"))["configuration"].get("scene")
        assert scene is None or (SCENE_DIRECTORY / f"{scene}.json").exists()
