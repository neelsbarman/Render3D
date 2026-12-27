import json
import subprocess
import sys

import cv2
import numpy as np
import pytest

from conftest import QA_DIRECTORY
from heatmap import create_heatmap
from metrics import changed_pixel_percent, mean_absolute_error, structural_similarity

SCRIPT = QA_DIRECTORY / "VisualRegression" / "image_compare.py"


@pytest.fixture
def reference():
    """Gradient with a bright square, 100 x 100 pixels."""
    image = np.zeros((100, 100, 3), np.uint8)
    image[:] = np.linspace(20, 120, 100, dtype=np.uint8)[None, :, None]
    image[30:60, 30:60] = 220
    return image


def run_script(tmp_path, actual, reference, *options):
    if reference is not None:
        cv2.imwrite(str(tmp_path / "expected.png"), reference)
    cv2.imwrite(str(tmp_path / "actual.png"), actual)
    process = subprocess.run(
        [sys.executable, SCRIPT, "--baseline", tmp_path / "expected.png", "--actual", tmp_path / "actual.png",
         "--output", tmp_path / "out", *options], capture_output=True, text=True)
    result_file = tmp_path / "out" / "visual-result.json"
    return process.returncode, json.loads(result_file.read_text()) if result_file.exists() else None


def test_identical_images_have_no_difference(reference):
    assert mean_absolute_error(reference, reference) == 0
    assert changed_pixel_percent(reference, reference, 0) == 0
    assert structural_similarity(reference, reference) == pytest.approx(1.0)


def test_mean_absolute_error_is_the_average_difference(reference):
    assert mean_absolute_error(reference + 5, reference) == pytest.approx(5.0)


def test_changed_pixels_are_counted_above_the_tolerance(reference):
    actual = reference.copy()
    actual[0, :50, 1] += 11  # 50 of 10,000 pixels, only the green channel
    actual[1, :50, 1] += 10  # exactly the tolerance does not count
    assert changed_pixel_percent(actual, reference, 10) == pytest.approx(0.5)


def test_ssim_drops_when_the_structure_changes(reference):
    without_square = reference.copy()
    without_square[30:60, 30:60] = 70
    assert structural_similarity(reference + 2, reference) > 0.99
    assert structural_similarity(without_square, reference) < 0.95


def test_heatmap_only_colors_changed_pixels(reference):
    actual = reference.copy()
    actual[10:20, 10:20] = 255
    heatmap = create_heatmap(actual, reference, 10)

    def is_gray(pixel):
        return pixel[0] == pixel[1] == pixel[2]

    assert is_gray(heatmap[80, 80])
    assert not is_gray(heatmap[15, 15])


def test_script_passes_for_small_differences(tmp_path, reference):
    exit_code, result = run_script(tmp_path, reference + 1, reference)
    assert exit_code == 0
    assert result["passed"]
    assert (tmp_path / "out" / "heatmap.png").exists()


def test_script_fails_for_visible_differences(tmp_path, reference):
    actual = reference.copy()
    actual[30:60, 30:60] = 0
    exit_code, result = run_script(tmp_path, actual, reference)
    assert exit_code == 1
    assert not result["passed"]
    assert result["changedPixelPercent"] == pytest.approx(9.0)
    assert "9.00% of the pixels changed" in result["message"]


def test_thresholds_can_be_configured(tmp_path, reference):
    actual = reference.copy()
    actual[0:5] = 255
    limits = ("--max-changed-percent", "6", "--max-mae", "50", "--min-ssim", "0.5")
    assert run_script(tmp_path, actual, reference, *limits)[0] == 0
    assert run_script(tmp_path, actual, reference)[0] == 1


def test_missing_baseline_fails_until_it_is_approved(tmp_path, reference):
    exit_code, result = run_script(tmp_path, reference, None)
    assert exit_code == 1
    assert not result["hasBaseline"]

    exit_code, result = run_script(tmp_path, reference, None, "--update-baseline")
    assert exit_code == 0
    assert (tmp_path / "expected.png").exists()


def test_different_sizes_fail_with_an_explanation(tmp_path, reference):
    exit_code, result = run_script(tmp_path, reference[:50], reference)
    assert exit_code == 1
    assert "image size changed" in result["message"]


def test_unreadable_image_is_an_error(tmp_path, reference):
    cv2.imwrite(str(tmp_path / "expected.png"), reference)
    (tmp_path / "actual.png").write_text("not an image")
    process = subprocess.run([sys.executable, SCRIPT, "--baseline", tmp_path / "expected.png", "--actual",
                              tmp_path / "actual.png", "--output", tmp_path / "out"], capture_output=True, text=True)
    assert process.returncode == 2
