"""Checks whether rendering became slower than the stored baseline.

Writes performance-result.json into the output directory.

    python regression_detector.py --baseline cube.performance.json --environment environment.json \\
        --output results trial-1/metrics.json trial-2/metrics.json

Exit code: 0 = passed, 1 = regression, or no usable baseline, 2 = error.
"""

import argparse
import json
import sys
from pathlib import Path

from benchmark_analyzer import load_metrics, summarize

# A comparison only makes sense if all of these are the same.
ENVIRONMENT_FIELDS = {"gpuName": "GPU", "driverVersion": "driver", "graphicsApi": "graphics API",
                      "buildType": "build type"}
WORKLOAD_FIELDS = {"scene": "scene", "width": "width", "height": "height", "frames": "frame count",
                   "warmupFrames": "warm-up"}


def find_incompatibilities(baseline, environment, summary):
    """Lists everything that makes the baseline unsuitable for this run."""
    problems = []
    for field, label in ENVIRONMENT_FIELDS.items():
        old, new = baseline["environment"].get(field), environment.get(field)
        if old != new:
            problems.append(f"{label} was '{old}' and is now '{new}'")
    for field, label in WORKLOAD_FIELDS.items():
        old, new = baseline["summary"]["workload"].get(field), summary["workload"].get(field)
        if old != new:
            problems.append(f"{label} was {old} and is now {new}")
    if baseline["summary"]["objectCount"] != summary["objectCount"]:
        problems.append(f"object count was {baseline['summary']['objectCount']} and is now {summary['objectCount']}")
    return problems


def detect_regression(baseline_summary, summary, max_regression_percent):
    old, new = baseline_summary["averageFrameTimeMs"], summary["averageFrameTimeMs"]
    change = 100.0 * (new - old) / old
    passed = change <= max_regression_percent

    if passed:
        message = f"Average frame time changed by {change:+.1f}%, within the allowed {max_regression_percent:g}%."
    else:
        message = (f"Average frame time increased by {change:.1f}%, exceeding the configured "
                   f"{max_regression_percent:g}% regression threshold ({old:.2f} ms to {new:.2f} ms).")
    return {"passed": passed, "regressionPercent": change, "message": message}


def run(arguments):
    environment = json.loads(arguments.environment.read_text(encoding="utf-8"))
    summary = summarize([load_metrics(path) for path in arguments.metrics])
    result = {"summary": summary, "maxRegressionPercent": arguments.max_regression, "regressionPercent": None}

    if arguments.update_baseline:
        arguments.baseline.parent.mkdir(parents=True, exist_ok=True)
        baseline = {"environment": environment, "summary": summary}
        arguments.baseline.write_text(json.dumps(baseline, indent=2), encoding="utf-8")
        return {**result, "passed": True, "message": "The measurement was saved as the new baseline."}

    if not arguments.baseline.exists():
        return {**result, "passed": False,
                "message": "There is no performance baseline for this workload on this machine. "
                           "Run the test once with the option to save it as the baseline."}

    baseline = json.loads(arguments.baseline.read_text(encoding="utf-8"))
    problems = find_incompatibilities(baseline, environment, summary)
    if problems:
        return {**result, "passed": False,
                "message": "The performance baseline cannot be compared with this run: " + "; ".join(problems) +
                           ". Save a new baseline for this configuration."}

    result["baseline"] = baseline["summary"]
    return {**result, **detect_regression(baseline["summary"], summary, arguments.max_regression)}


def main():
    parser = argparse.ArgumentParser(description="Compare benchmark results with a baseline.")
    parser.add_argument("metrics", nargs="+", help="metrics.json files of the current engine")
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--environment", type=Path, required=True, help="environment.json of the current engine")
    parser.add_argument("--output", type=Path, required=True, help="folder for performance-result.json")
    parser.add_argument("--max-regression", type=float, default=10.0, help="allowed increase in percent")
    parser.add_argument("--update-baseline", action="store_true", help="store the result as the new baseline")
    arguments = parser.parse_args()

    try:
        result = run(arguments)
        arguments.output.mkdir(parents=True, exist_ok=True)
        (arguments.output / "performance-result.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    except (ValueError, KeyError, OSError) as error:
        print(f"Cannot check the performance: {error}", file=sys.stderr)
        return 2

    print(result["message"])
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
