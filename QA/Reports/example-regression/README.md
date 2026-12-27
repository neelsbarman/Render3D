# Example: a detected regression

These are real files of the test platform. For this demonstration, version 1.1.0 of the engine got two defects in the
lighting shader:

1. The light falls off with the distance instead of the square of the distance.
2. The highlights are calculated six times per light.

Machine: NVIDIA RTX A1000 Laptop GPU, driver 596.71, Windows 11. Scene: PBRScene, OpenGL.

## Visual regression at 1280 × 720: failed

| Expected (1.0.0) | Actual (1.1.0) | Heatmap |
|---|---|---|
| ![Expected image](expected.png) | ![Brighter image](actual.png) | ![Red spheres show large differences](heatmap.png) |

| Measurement | Value | Limit |
|---|---|---|
| Changed pixels | 32.40% | 1% |
| Mean absolute error | 25.69 | 2 |
| Structural similarity | 0.8896 | at least 0.95 |

The spheres are brighter, while the background is unchanged. This points to the lighting and not to the camera or the tone
mapping. Full result: [visual-result.json](visual-result.json)

## Performance regression at 1920 × 1080: failed

| Median of three trials | 1.0.0 | 1.1.0 | Change |
|---|---|---|---|
| Average frame time | 0.82 ms | 1.03 ms | +25.6% (allowed: 10%) |
| 95th percentile | 1.16 ms | 1.33 ms | +14.3% |
| GPU time | 0.33 ms | 0.81 ms | +147% |

The GPU time explains the change, so the reason is a shader and not the C++ code. Full result:
[performance-result.json](performance-result.json)
