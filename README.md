# Image Segmentation App (Project 4)

C++17 desktop app (Qt 6 GUI). Every algorithm is written from scratch. Qt is used only to read/write
image files and to draw the GUI.

| Part | Methods |
|------|---------|
| **(a)** thresholding of gray images | Optimal (Gaussian mixture + iterative-mean), Otsu, Spectral / multi-level (more than 2 modes), Local (mean, Niblack, Sauvola) |
| **(b)** unsupervised segmentation of gray/colour images | K-means (k-means++), Region growing, Agglomerative (Ward), Mean shift |

## Folder structure

```
ImageSegmentationApp/
├── CMakeLists.txt              top level
├── common/                     shared by both tasks (no Qt)
│   ├── include/common/         Image.h  SegmenterBase.h  ImageUtils.h  Histogram.h
│   │                           RegionUtils.h  ImageIO.h  Metrics.h  Parallel.h
│   └── src/
├── task_a_thresholding/        PART (a) - its own library
│   ├── include/task_a/         OptimalThreshold  OtsuThreshold  SpectralThreshold
│   │                           LocalThreshold  TaskAController
│   └── src/
├── task_b_segmentation/        PART (b) - its own library
│   ├── include/task_b/         KMeansSegmenter  RegionGrowing  AgglomerativeSegmenter
│   │                           MeanShiftSegmenter  TaskBController
│   └── src/
├── gui/                        Qt app: MainWindow, TaskAPanel, TaskBPanel, ImageViewer, HistogramWidget
├── tests/test_core.cpp         sanity tests on synthetic images (no Qt)
├── data/                       put the supplied images here
└── .vscode/                    VS Code settings
```

`task_a` and `task_b` only depend on `common`; they know nothing about each other or about Qt.

## Build on Windows with VS Code

1. **Find your Qt kit name.** Open `C:\Qt\6.12.0\`. Inside is a folder like `mingw_64` or `msvc2022_64`.
   Open `C:\Qt\Tools\` too: a folder like `mingw1310_64` is the MinGW compiler, plus `CMake_64` and `Ninja`.
2. **VS Code extensions:** *C/C++* and *CMake Tools* (VS Code will suggest them).
3. **Edit `.vscode/settings.json`:** set `CMAKE_PREFIX_PATH` to `C:/Qt/6.12.0/<your kit folder>`.
4. **MinGW kit:** edit `.vscode/cmake-kits.json` so the compiler paths match the folder you saw in `C:\Qt\Tools`
   (VS Code: `Ctrl+Shift+P` > *CMake: Select a Kit* > *Qt MinGW*).
   **MSVC kit:** skip the file, install "Desktop development with C++" from Visual Studio Build Tools and select
   the *Visual Studio ... amd64* kit.
5. `Ctrl+Shift+P` > **CMake: Configure**, then **CMake: Build** (F7).
   A post-build step runs `windeployqt`, so `build/gui/SegmentationApp.exe` starts by double click.
6. Run: **CMake: Run Without Debugging** or start `build\gui\SegmentationApp.exe`.

Command line alternative (from a terminal where the compiler is on PATH):

```
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
cmake --build build
build\gui\SegmentationApp.exe
```

The build type defaults to Release. Debug builds are much slower for mean shift / agglomerative.

## Using the app

* **File > Open** an image (gray images are processed as 1 channel, others as RGB).
* Tab **Task A** or **Task B**, choose a method + parameters, **Run selected method**.
* **Run all methods and compare** shows every method of the tab next to the original.
  Task A also draws the histogram with each method's thresholds.
* Right click any image > *Save image as...*. **File > Save all shown results** saves them all.
* **File > Batch export** runs every method of both tasks on many images and writes PNGs plus `summary.csv`
  (thresholds, number of regions, timing) - handy for the report.
* "Show labels in distinct colours" swaps each result for a colour-coded label map.

## How each method works (short, for the report)

**Task A**
* *Optimal (Gaussian mixture)*: EM fits two Gaussians to the histogram; threshold = where the weighted densities
  cross (minimum error). A huge black background can dominate the fit; the *iterative mean* variant
  (T = average of the two class means, repeated) is more robust for such images.
* *Otsu*: maximises between-class variance sigma_B^2 = (mG*P1 - m)^2 / (P1 (1-P1)).
* *Spectral (multi-level)*: Otsu generalised to K classes, solved exactly with dynamic programming over the
  256 gray levels (O(K * 256^2)). For K = 2 it equals Otsu.
* *Local*: a threshold per pixel from its window, computed in O(1) per pixel with integral images
  (mean: T = m - C, Niblack: m + k s, Sauvola: m (1 + k (s/128 - 1))).

**Task B**
* *K-means*: k-means++ seeding, Lloyd iterations, features = intensity / RGB (+ optional position).
* *Region growing*: seeds are chosen automatically from flat areas (lowest gradient first); a region absorbs
  4-neighbours whose colour is within `tolerance` of the region mean; edge pixels are then added by priority
  flooding; tiny regions merge into their most similar neighbour.
* *Agglomerative*: starts from small blocks, repeatedly merges the adjacent pair with the lowest Ward cost
  (priority queue) until the requested number of clusters is left, then refines borders pixel-wise.
* *Mean shift*: every pixel climbs to a mode of the joint spatial-range density (radius `hs`, colour bandwidth
  `hr`); pixels whose modes are closer than hr/2 form a region.

## Tests

`test_core` builds synthetic images with known structure (3 gray bands, 4 coloured quadrants, an unevenly lit
image) and checks that every method recovers them. Run it with `ctest --test-dir build` or run
`build\test_core.exe`.
