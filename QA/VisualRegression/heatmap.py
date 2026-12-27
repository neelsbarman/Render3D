"""Creates an image that shows where two screenshots differ."""

import cv2
import numpy as np

from metrics import pixel_difference


def create_heatmap(actual, reference, tolerance):
    """Changed pixels are colored from blue (small) to red (large) on a dimmed gray copy of
    the reference image. Differences within the tolerance stay gray."""
    difference = pixel_difference(actual, reference)

    gray = cv2.cvtColor(reference, cv2.COLOR_BGR2GRAY)
    heatmap = cv2.cvtColor((gray * 0.35).astype(np.uint8), cv2.COLOR_GRAY2BGR)

    # Dark scenes only have small differences, so stretch them to stay visible.
    stretched = np.clip(difference.astype(np.float32) * 3, 0, 255).astype(np.uint8)
    colors = cv2.applyColorMap(stretched, cv2.COLORMAP_JET)

    changed = difference > tolerance
    heatmap[changed] = colors[changed]
    return heatmap
