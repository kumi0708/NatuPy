# NatuPy

[日本語](README.md) · **English** · [简体中文](README.zh-CN.md)　|　[Integration guide](docs/USAGE.md) · [Equations](docs/MODEL.md) · [Paper PDF](paper/NatuPy_paper_en.pdf)

NatuPy predicts breast surface motion for adult 3D avatars from the motion of the thorax. Each Python model returns 3D displacements at 19 points on one side. Compare nine volumes and four support conditions in a browser or in Unreal Engine.

## 15-second demos

| [Updated · Three textiles](UE5/NatuPy-Textiles-15s.mp4) | [Original · Three motions](UE5/NatuPy-UE5-15s.mp4) |
|:---:|:---:|
| <a href="UE5/NatuPy-Textiles-15s.mp4"><img src="UE5/NatuPy-Textiles-cover.jpg" alt="Updated · Three textiles" width="220"></a> | <a href="UE5/NatuPy-UE5-15s.mp4"><img src="UE5/NatuPy-UE5-cover.jpg" alt="Original · Three motions" width="220"></a> |

MP4 · 1080 × 1920 · 30 fps · [Image gallery](UE5/GALLERY.md)

![UE5 running preview with a fabric-covered chest and left and right N3 readings](UE5/Studio.png)

| Goal | Start here | Requirements |
|---|---|---|
| Preview a clip | [Web viewer](examples/viewer/) | Browser and local HTTP server |
| Compute one frame at a time | [Python example](examples/character.py) | Python 3.9+, standard library at runtime |
| Inspect cloth and point data | [NatuLab](UE5/NatuLab.uproject) | Windows, UE 5.9, Visual Studio with Game development with C++ |
| Check the fit against FEM | [52 validation cases](validation/results.csv) | CSV reader |

> **Experimental 0.1.0**　The reference is a finite element model (FEM) of one adult body. There is no validation against measurements on people. Do not use these results for medical decisions or claims about garment performance.

## Preview a motion

Run this command at the repository root and open [localhost:8000](http://127.0.0.1:8000/). The viewer includes 108 clips covering running, walking and jumping across nine volumes and four support conditions.

```bash
python -m http.server 8000 --bind 127.0.0.1 --directory examples/viewer
```

For UE5, open [NatuLab.uproject](UE5/NatuLab.uproject), press Play on the Entry map, then press Enter to confirm an adult subject. Use `M` for motion, `V` for volume and `C` for support. Press `G` to switch between 3D and the graph. Select a point with the arrow keys.

![UE5 graph with time in seconds and vertical displacement in mm. Left is green and right is orange.](UE5/Graph.png)

This example tracks N4 during walking (534.21 mL, sports bra). The vertical cursor tracks playback. Compare the timing and range of the two traces. The rendered garment approximates the surface. Both the graph and CSV use model displacements before the cloth simulation.

### Fabric and motion

![Four UE5 previews, clockwise from top left: sports knit, printed swimwear, satin and rib knit](UE5/Textiles.jpg)

Press C to compare support conditions at the same volume and motion. Both viewers use the same displacement data and apply fabric-specific lag and folds. The no-support condition is displayed with a rib-knit cover.

## Try the Python model

Create a virtual environment at the repository root. Use the activation command for your shell.

**Windows PowerShell**

```powershell
python -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install .
```

**macOS / Linux**

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install .
```

### Apply a 100 ms pulse

The first call records the initial drive. The next six frames change the vertical input. The following samples show how motion decays after the input returns to rest.

```python
from natupy import AT_REST, SwayModel

model = SwayModel(400, "bra", adult=True, side="L")
dt = 1 / 60
model.step(dt, AT_REST)
for frame in range(60):
    drive = (0, -12.0, 0, 0, 0, 0, 0, 0, 0) if frame < 6 else AT_REST
    delta = model.step(dt, drive)
    if frame in (5, 14, 29, 59):
        print(f"{(frame + 1)*dt:.2f} s   N3   {1000*delta['N3'][1]:+.3f} mm")
```

```text
0.10 s   N3   -2.048 mm
0.25 s   N3   -0.443 mm
0.50 s   N3   -0.021 mm
1.00 s   N3   -0.004 mm
```

`step` returns displacement from standing. Call `model.positions(delta)` for positions in the thorax frame. Call `model.reset()` before starting an unrelated motion.

### Drive the model from animation

Supply one world position of the thorax origin in metres and one 3 × 3 rotation matrix per frame. The matrix columns are the body's left, up and forward axes in world coordinates. The example assumes matching `positions` and `rotations` arrays.

```python
from natupy import SwayModel, drive_from_poses

drives = drive_from_poses(positions, rotations, fps=60, loop=True)   # animated thorax
model = SwayModel(400, "sports", adult=True, side="L")
for d in drives:
    moved = model.step(1 / 60, d, arm=0.0)      # metres, thorax frame
    print(moved["N3"])                          # tip: (left, up, forward)
```

`python examples/character.py` runs the whole path from a chest bone to moved vertices. **[docs/USAGE.md](docs/USAGE.md)**
explains every step: axes for Blender, Unity, Unreal and glTF, bone offsets, loops, applying the result, and
troubleshooting. From the command line, a CSV goes in and a CSV comes out:

```bash
natupy validation/run_unseen.csv --volume 400 --condition bra --adult -o out.csv
```

### Input

| Value | Meaning |
|---|---|
| `drive[0:3]` | gravity minus acceleration of the thorax, m/s². Standing still is `(0, -9.80665, 0)` |
| `drive[3:6]` | angular velocity, rad/s |
| `drive[6:9]` | angular acceleration, rad/s² |
| `arm` | arm swing, −1 to 1. `arm_swing(left_deg, right_deg)` computes it from the upper-arm angles |

All in the thorax frame: x = body's left, y = up, z = forward. Put the origin on the midline of the trunk so that the
standing tip lands at `model.rest["N3"]`. Use one instance per side and per motion, or call `reset()`.
Smooth captured motion first: the input contains second derivatives.

### Sizes

One breast, in mL: 100, 200, 300, 400, 534.21, 635.07, 743.54, 859.93, **984.55 (largest)**. Other values raise an error.

As a rough guide, the table below maps each single-breast volume to its FEM tissue mass (at 0.935 g/mL) and
approximate JP/EU single-letter cup sizes (where E ≈ US DD and F ≈ US DDD), based on standard single-breast
cup-volume tables (~240 mL for 70A/32A up to ~1,000 mL for 70H/32H). Cup letters shift by about one letter per
band size (band 75 / US 34 is roughly one letter smaller) and vary by brand and shape, so use them for
orientation only — the model itself knows nothing but the volume. Every size runs in all four conditions
(`none`, `bra`, `sports`, `bikini`).

| Volume of one breast (mL) | FEM mass (g) | ≈ Cup (band 70 / US 32) | ≈ Cup (band 65 / US 30) |
|---|---|---|---|
| 100 | 94 | ≤ A | AA–A |
| 200 | 187 | A | A–B |
| 300 | 281 | B | C |
| 400 | 374 | C | D |
| 534.21 | 499 | D–E | E–F |
| 635.07 | 594 | E | F |
| 743.54 | 695 | F | G |
| 859.93 | 804 | G | H |
| **984.55 (largest)** | 921 | H | I |

### Stronger sway

```python
SwayModel(400, "bra", adult=True, softness=1.5, damping=0.5)
```

| Parameter | Range | Effect |
|---|---|---|
| `softness` | 1 (standard) to 2 | larger = wider sway, by roughly the same factor |
| `damping` | 1 (standard) down to 0.25 | smaller = the sway lasts longer after a stop |

They are for the look: only the standard values were compared with FEM. [How much they change](docs/USAGE.md#6-make-the-sway-stronger)


## From thorax motion to surface displacement

```mermaid
flowchart LR
  A["Thorax poses"] --> B["drive_from_poses"]
  B --> C["SwayModel × 2"]
  D["CSV + arm swing"] --> C
  C --> E["38 × XYZ"]
  E --> F["Three.js · JSON"]
  E --> G["UE5 · binary"]
  E --> H["CSV · mm"]
```

![FEM displacement field with the 19 output points in white](docs/banner.png)

The reference FEM used 2,688 hexahedra. At runtime, [SwayModel](src/natupy/model.py) loads one of [36 coefficient sets](src/natupy/data) and performs three steps.

1. **Compute the effective force.** Start with gravity minus translational acceleration. Include angular acceleration, centrifugal and Coriolis terms at the moving centre. Subtract the standing gravity contribution so the drive vanishes at rest.
2. **Integrate five degrees of freedom.** Twelve nonlinear tension elements approximate skin and fabric becoming taut. The solver linearly interpolates the input between calls and advances semi-implicitly in substeps of at most 2 ms.
3. **Recover 19 surface points.** Each point has its own weights for the internal state, quadratic terms and arm swing. A smooth limit bounds large displacements. A regression on 196 history features corrects residual FEM errors. This correction can lose accuracy on motions unlike the fitting set.

![Front and side views of the 19 points at rest](docs/points.svg)

Rows T, U, M, N and B run from top to bottom. Numbers increase from the midline outward. The tip `N3` is at zero-based index 14 in `POINTS`. Use a separate instance per side. The library handles reflection of the right-side inputs and outputs.

### Data formats and units

| Interface | Data | Units and order |
|---|---|---|
| CSV input | `t,fx,fy,fz,wx,wy,wz,ax,ay,az,p` | Seconds, m/s², rad/s, rad/s², arm swing. Time must increase strictly |
| Python output | 19 points × 3 axes per side | Metres, left / up / forward |
| CSV output | Timestamp and 57 components | Seconds and mm. Use `--side R` for the right side |
| UE5 Blueprint | `DisplacementsCM(Right)` | Centimetres, forward / right / up. `(x,y,z) → 100(z,−x,y)` |

The [web clip generator](examples/viewer/bake.py) warms up each synthetic motion for three cycles at 60 Hz and saves the fourth as JSON. The [UE5 converter](UE5/convert.py) writes 114 rest coordinates followed by a timestamp, 114 displacements and three pose values per frame. All values are little-endian doubles. A clip with N frames occupies `8 × (114 + 118N)` bytes.

The [UE5 renderer](UE5/Source/NatuLab/ChestView.h) blends displacements from 38 points by distance onto a 224 × 89 vertex surface. [Chaos Cloth](UE5/Source/NatuLab/Jersey.h) simulates self-collision on a 56 × 22 grid. Built-in clips play without Python. For a custom motion, save `UE5/Saved/input.csv` and press `M` until `input` appears. This mode needs `python.exe` on PATH. [render.py](UE5/render.py) overwrites `L.csv` and `R.csv` in `UE5/Saved/NatuPy/`.

## Comparison with FEM

![Vertical N3 displacement over a held-out stride. Dashed line for FEM and solid line for NatuPy](docs/run-comparison.svg)

For the held-out 400 mL `bra` run, peak-to-peak N3 travel was **37.123 mm** in FEM and **33.307 mm** in NatuPy. The model underestimated the range by **3.816 mm**. The root mean square error across all frames, 19 points and three coordinate components was **1.226 mm**. Inspect the traces as well as the ranges, since a timing shift can leave peak-to-peak travel unchanged.

[Input](validation/run_unseen.csv) · [FEM reference](validation/fem/400_bra_run_unseen.csv) · [Regenerate the plot](validation/plot_readme.py)

Vertical range of the tip in one running cycle (mm, FEM → model). Only the "unseen" run says how the model does on new motion.

| Volume | Condition | Unseen run | Run used for fitting |
|---|---|---|---|
| 400 mL | none | 57.4 → 61.1 (+6%) | 52.7 → 54.4 |
| 400 mL | bra | 37.1 → 33.3 (−10%) | 22.4 → 22.5 |
| 400 mL | bikini | 49.4 → 42.9 (−13%) | 37.7 → 34.5 |
| 400 mL | sports | 30.2 → 18.5 (−39%) * | 18.9 → 13.9 * |
| 743.54 mL | none | 84.8 → 97.2 (+15%) * | 84.8 → 84.2 |
| 743.54 mL | bra | 73.7 → 60.3 (−18%) | 51.8 → 50.8 |
| 743.54 mL | bikini | 73.8 → 74.4 (+1%) * | 65.9 → 66.5 |
| 743.54 mL | sports | 54.8 → 46.5 (−15%) * | 39.7 → 38.1 * |

\* The FEM run itself is doubtful (crushed elements or cloth passing through itself).

In a gentle dance, all nine sizes were compared. Over the 21 size and condition pairs that had not been evaluated before
on motion outside the fit, the mean error was 0.61 mm (RMSE over 19 points) and 0.59 mm (tip range).

`python validation/validate.py` recomputes all 52 comparisons from the FEM displacements in `validation/fem/`
([results](validation/results.csv)).

### Limits

- **Sports bra results are not reliable yet.** In running, the model moves too little.
- Nothing above 984.55 mL, and no sizes in between. The two largest sizes were compared with FEM in the dance only.
- The right side is an exact mirror image of the left. No separate FEM was run for it.
- Raising the arms, touching, lying down and being upside down are not modelled.
- Large rotation jumps and impacts beyond running are not part of the checks in this package.
- Frame rate matters. Compared with 167 fps input, the tip range in running was 1 to 4% smaller at 60 fps and 4 to 12%
  smaller at 30 fps. Use 60 fps or more.
- The FEM used one adult body shape, one set of material values and a coarse mesh. People differ.

## Paper

The derivation, the fitting procedure and the full validation are described in a three-page report, in English and in Japanese:

> るー, "Nonlinear Reduced-Order Fitting and Verification of FEM-Based Breast Surface Displacement for 3D Avatars",
> 29 December 2026. [English](paper/NatuPy_paper_en.pdf) · [Japanese](paper/NatuPy_paper_ja.pdf)

| In the paper | In NatuPy |
|---|---|
| individual formula (個別式) | `SwayModel` with the standard `softness=1`, `damping=1` |
| new / legacy running input | `validation/run_unseen.csv` / `run_fitted.csv` |
| first-eval; tuned; additional and previously evaluated (dance) | `unseen`; `fitted`; `development` in `validation/results.csv` |
| bare, bra, sports bra, bikini | `none`, `bra`, `sports`, `bikini` |

The interpolation between the nine sizes (`coeff_root`) in the paper is not part of NatuPy.

## Adults only

The model describes an adult body. The constructor requires `adult=True`; please attach it to adult characters only.
This is a request from the authors and not an extra condition on the license.

## Development

```bash
python -m pip install pytest
pytest
python validation/validate.py --check
python validation/plot_readme.py
```

The tests compare all 36 cases with the output of the original research code (agreement within 1e-6 mm).

## License

[MIT](LICENSE), for the code, the coefficients and the FEM displacements.
Copyright (c) 2026 るー ([@ru__ru__ru__ru](https://x.com/ru__ru__ru__ru) on X)

One validation motion is based on another MIT project: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).


[Three.js license](examples/viewer/LICENSE-three) · [NatuPy license](examples/viewer/LICENSE-NatuPy)
