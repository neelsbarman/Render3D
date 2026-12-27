"""Compares a screenshot with its approved reference image.

Writes visual-result.json and heatmap.png into the output directory.

    python image_compare.py --baseline expected.png --actual actual.png --output results
    python image_compare.py --baseline expected.png --actual actual.png --output results --update-baseline

Exit code: 0 = passed, 1 = the images differ too much or there is no baseline, 2 = error.
"""

import argparse
import json
import shutil
import sys
from pathlib import Path

import cv2

from heatmap import create_heatmap
from metrics import changed_pixel_percent, mean_absolute_error, structural_similarity


def load_image(path):
    image = cv2.imread(str(path), cv2.IMREAD_COLOR)
    if image is None:
        raise ValueError(f"Cannot read image {path}")
    return image


def compare_images(actual, reference, pixel_tolerance, max_mae, max_changed_percent, min_ssim):
    """Returns the measured values and whether all of them are within their limits."""
    result = {
        "mae": mean_absolute_error(actual, reference),
        "changedPixelPercent": changed_pixel_percent(actual, reference, pixel_tolerance),
        "ssim": structural_similarity(actual, reference),
    }

    problems = []
    if result["changedPixelPercent"] > max_changed_percent:
        problems.append(f"{result['changedPixelPercent']:.2f}% of the pixels changed, "
                        f"allowed are {max_changed_percent:g}%")
    if result["mae"] > max_mae:
        problems.append(f"the mean absolute error is {result['mae']:.2f}, allowed is {max_mae:g}")
    if result["ssim"] < min_ssim:
        problems.append(f"the structural similarity is {result['ssim']:.4f}, required is {min_ssim:g}")

    result["passed"] = not problems
    result["message"] = "The image matches the baseline."
    if problems:
        message = "; ".join(problems) + "."
        result["message"] = message[0].upper() + message[1:]
    return result


def run(arguments):
    actual = load_image(arguments.actual)

    if arguments.update_baseline:
        arguments.baseline.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(arguments.actual, arguments.baseline)

    if not arguments.baseline.exists():
        return {"passed": False, "hasBaseline": False,
                "message": f"There is no baseline image {arguments.baseline.name}. Check the screenshot and "
                           "run the test again with the option to save it as the baseline."}

    reference = load_image(arguments.baseline)
    if actual.shape != reference.shape:
        return {"passed": False, "hasBaseline": True,
                "message": f"The image size changed from {reference.shape[1]}x{reference.shape[0]} "
                           f"to {actual.shape[1]}x{actual.shape[0]}."}

    result = compare_images(actual, reference, arguments.pixel_tolerance, arguments.max_mae,
                            arguments.max_changed_percent, arguments.min_ssim)
    cv2.imwrite(str(arguments.output / "heatmap.png"), create_heatmap(actual, reference, arguments.pixel_tolerance))
    result.update(hasBaseline=True, heatmap="heatmap.png")
    if arguments.update_baseline:
        result["message"] = "The screenshot was saved as the new baseline."
    return result


def main():
    parser = argparse.ArgumentParser(description="Compare a screenshot with its baseline.")
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--actual", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True, help="folder for the result files")
    parser.add_argument("--pixel-tolerance", type=int, default=10,
                        help="channel difference (0-255) that does not count as a change")
    parser.add_argument("--max-mae", type=float, default=2.0)
    parser.add_argument("--max-changed-percent", type=float, default=1.0)
    parser.add_argument("--min-ssim", type=float, default=0.95)
    parser.add_argument("--update-baseline", action="store_true", help="approve the screenshot as the new baseline")
    arguments = parser.parse_args()

    try:
        arguments.output.mkdir(parents=True, exist_ok=True)
        result = run(arguments)
        result["thresholds"] = {
            "pixelTolerance": arguments.pixel_tolerance, "maxMae": arguments.max_mae,
            "maxChangedPixelPercent": arguments.max_changed_percent, "minSsim": arguments.min_ssim,
        }
        (arguments.output / "visual-result.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    except (ValueError, OSError, cv2.error) as error:
        print(error, file=sys.stderr)
        return 2

    print(result["message"])
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
