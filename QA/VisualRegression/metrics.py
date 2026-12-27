"""Numbers that describe how different two images are.

All functions take 8 bit images with three color channels and the same size.
"""

import cv2
import numpy as np


def mean_absolute_error(actual, reference):
    """Average difference of all color values, from 0 (identical) to 255."""
    return float(np.mean(cv2.absdiff(actual, reference)))


def pixel_difference(actual, reference):
    """Largest channel difference of every pixel."""
    return cv2.absdiff(actual, reference).max(axis=2)


def changed_pixel_percent(actual, reference, tolerance):
    """Percentage of pixels where at least one channel differs by more than the tolerance."""
    changed = np.count_nonzero(pixel_difference(actual, reference) > tolerance)
    return 100.0 * changed / (actual.shape[0] * actual.shape[1])


def structural_similarity(actual, reference):
    """SSIM of the grayscale images: 1 is identical, lower means the structure changed.

    Uses the constants and the 11x11 Gaussian window of the original paper by Wang et al.
    """
    x = cv2.cvtColor(actual, cv2.COLOR_BGR2GRAY).astype(np.float64)
    y = cv2.cvtColor(reference, cv2.COLOR_BGR2GRAY).astype(np.float64)
    c1 = (0.01 * 255) ** 2
    c2 = (0.03 * 255) ** 2

    def blur(image):
        return cv2.GaussianBlur(image, (11, 11), 1.5)

    mean_x, mean_y = blur(x), blur(y)
    variance_x = blur(x * x) - mean_x ** 2
    variance_y = blur(y * y) - mean_y ** 2
    covariance = blur(x * y) - mean_x * mean_y

    similarity = ((2 * mean_x * mean_y + c1) * (2 * covariance + c2)) / (
        (mean_x ** 2 + mean_y ** 2 + c1) * (variance_x + variance_y + c2))
    return float(similarity.mean())
