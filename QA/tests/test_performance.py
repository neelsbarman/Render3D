import copy
import json
import subprocess
import sys

import pytest

from benchmark_analyzer import summarize
from conftest import QA_DIRECTORY
from regression_detector import detect_regression, find_incompatibilities

SCRIPT = QA_DIRECTORY / "Performance" / "regression_detector.py"
ENVIRONMENT = {"gpuName": "Test GPU", "driverVersion": "1.0", "graphicsApi": "OpenGL", "buildType": "Release"}


def create_metrics(frame_time, gpu_time=2.0):
    return {
        "averageFrameTimeMs": frame_time, "p95FrameTimeMs": frame_time * 1.2, "cpuFrameTimeMs": 1.0,
        "gpuFrameTimeMs": gpu_time, "drawCalls": 500, "objectCount": 499,
        "workload": {"scene": "CubeScene", "width": 1920, "height": 1080, "warmupFrames": 10, "frames": 100},
    }


def run_script(tmp_path, frame_times, *options, environment=ENVIRONMENT):
    (tmp_path / "environment.json").write_text(json.dumps(environment))
    files = []
    for index, frame_time in enumerate(frame_times):
        files.append(tmp_path / f"metrics-{index}.json")
        files[-1].write_text(json.dumps(create_metrics(frame_time)))
    process = subprocess.run(
        [sys.executable, SCRIPT, *files, "--baseline", tmp_path / "baseline.json", "--environment",
         tmp_path / "environment.json", "--output", tmp_path, *options], capture_output=True, text=True)
    result_file = tmp_path / "performance-result.json"
    return process.returncode, json.loads(result_file.read_text()) if result_file.exists() else None


def test_summary_uses_the_median_trial():
    summary = summarize([create_metrics(8.0), create_metrics(50.0), create_metrics(8.2)])
    assert summary["averageFrameTimeMs"] == 8.2
    assert summary["averageFps"] == pytest.approx(1000 / 8.2)
    assert summary["trials"] == 3


def test_summary_works_without_gpu_times():
    assert summarize([create_metrics(8.0, gpu_time=None)])["gpuFrameTimeMs"] is None


def test_different_workloads_cannot_be_combined():
    other = create_metrics(8.0)
    other["workload"] = {**other["workload"], "scene": "PBRScene"}
    with pytest.raises(ValueError):
        summarize([create_metrics(8.0), other])


def test_example_from_the_architecture_document_fails():
    result = detect_regression({"averageFrameTimeMs": 8.3}, {"averageFrameTimeMs": 9.6}, 10)
    assert not result["passed"]
    assert result["regressionPercent"] == pytest.approx(15.66, abs=0.01)


@pytest.mark.parametrize("frame_time, passed", [(5.0, True), (10.0, True), (11.0, True), (11.01, False)])
def test_threshold_is_inclusive(frame_time, passed):
    assert detect_regression({"averageFrameTimeMs": 10.0}, {"averageFrameTimeMs": frame_time}, 10)["passed"] is passed


def test_incompatible_baselines_are_recognized():
    summary = summarize([create_metrics(8.0)])
    baseline = {"environment": ENVIRONMENT, "summary": copy.deepcopy(summary)}
    assert find_incompatibilities(baseline, ENVIRONMENT, summary) == []

    baseline["environment"] = {**ENVIRONMENT, "gpuName": "Other GPU"}
    baseline["summary"]["workload"]["width"] = 1280
    assert len(find_incompatibilities(baseline, ENVIRONMENT, summary)) == 2


def test_script_workflow(tmp_path):
    exit_code, result = run_script(tmp_path, [10.0])
    assert exit_code == 1
    assert "no performance baseline" in result["message"]

    assert run_script(tmp_path, [10.0, 10.1, 9.9], "--update-baseline")[0] == 0
    assert run_script(tmp_path, [10.5])[0] == 0

    exit_code, result = run_script(tmp_path, [12.0])
    assert exit_code == 1
    assert result["regressionPercent"] == pytest.approx(20.0)
    assert result["baseline"]["averageFrameTimeMs"] == 10.0

    assert run_script(tmp_path, [12.0], "--max-regression", "25")[0] == 0

    exit_code, result = run_script(tmp_path, [10.0], environment={**ENVIRONMENT, "driverVersion": "2.0"})
    assert exit_code == 1
    assert "driver" in result["message"]


def test_broken_input_is_an_error(tmp_path):
    (tmp_path / "metrics-0.json").write_text("{}")
    (tmp_path / "environment.json").write_text("{}")
    process = subprocess.run([sys.executable, SCRIPT, tmp_path / "metrics-0.json", "--baseline", tmp_path / "b.json",
                              "--environment", tmp_path / "environment.json", "--output", tmp_path],
                             capture_output=True, text=True)
    assert process.returncode == 2
