"""Combines the metrics.json files of repeated benchmark runs into one summary.

    python benchmark_analyzer.py trial-1/metrics.json trial-2/metrics.json trial-3/metrics.json
"""

import argparse
import json
import statistics
import sys
from pathlib import Path

SUMMARY_FIELDS = ["averageFrameTimeMs", "p95FrameTimeMs", "cpuFrameTimeMs", "gpuFrameTimeMs"]


def load_metrics(path):
    metrics = json.loads(Path(path).read_text(encoding="utf-8"))
    if not metrics.get("averageFrameTimeMs", 0) > 0:
        raise ValueError(f"{path} contains no valid frame time")
    return metrics


def summarize(trials):
    """Uses the median of the trials: a single trial that was disturbed by another program
    does not change it."""
    if not trials:
        raise ValueError("At least one benchmark run is needed")
    if any(trial["workload"] != trials[0]["workload"] for trial in trials):
        raise ValueError("The benchmark runs used different workloads and cannot be combined")

    summary = {"trials": len(trials), "workload": trials[0]["workload"],
               "drawCalls": trials[0]["drawCalls"], "objectCount": trials[0]["objectCount"]}
    for field in SUMMARY_FIELDS:
        values = [trial[field] for trial in trials if trial.get(field) is not None]
        summary[field] = statistics.median(values) if values else None
    summary["averageFps"] = 1000.0 / summary["averageFrameTimeMs"]

    # How much the trials differ from each other. A large spread means that the machine was
    # busy and the result should not be trusted.
    frame_times = [trial["averageFrameTimeMs"] for trial in trials]
    summary["spreadPercent"] = 100.0 * (max(frame_times) - min(frame_times)) / summary["averageFrameTimeMs"]
    return summary


def main():
    parser = argparse.ArgumentParser(description="Summarize repeated benchmark runs.")
    parser.add_argument("metrics", nargs="+", help="metrics.json files of the same workload")
    arguments = parser.parse_args()
    try:
        print(json.dumps(summarize([load_metrics(path) for path in arguments.metrics]), indent=2))
    except (ValueError, KeyError, OSError) as error:
        print(f"Cannot analyze the benchmark: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
