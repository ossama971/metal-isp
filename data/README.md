# Data

The raw files aren't committed (~12–39 MB each, and the originals live outside this repo). This
folder holds **symbolic links** to them, and everything in it except this README is git-ignored.

## Source

All shots: **Nikon D800**, ISO 100, 1/30 s, f/2.5, 28 mm, manual white balance. 14-bit Bayer
**RGGB** NEF, 7378 × 4924 visible pixels, each with the camera's own JPEG (7360 × 4912).

Originals: `~/Desktop/Masters/COSI/3rd Semester/CSL_2/Day3/DSLR/`

| Link | Original | What it is |
|---|---|---|
| `DSC_9822.NEF` | `DSC_9822.NEF` | X-Rite ColorChecker Classic in a **D65 viewing booth**. The chart is tilted, so the lighting is **not uniform** across it. |
| `DSC_9822.JPG` | `DSC_9822.JPG` | The camera's JPEG of the same shot, used as the comparison reference |
| `DSC_9787.NEF` | `DSC_9787.NEF` | Near-black frame (the first shot of a 31-frame narrowband light sweep), used to check the black level |

## Recreating the links

```bash
SRC="$HOME/Desktop/Masters/COSI/3rd Semester/CSL_2/Day3/DSLR"
for f in DSC_9822.NEF DSC_9822.JPG DSC_9787.NEF; do ln -sf "$SRC/$f" "data/$f"; done
```

Check with `ls -lL data/`. The NEF should show 39492495 bytes.
