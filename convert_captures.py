from pathlib import Path
from PIL import Image

folder = Path(__file__).resolve().parent / "captures"
for path in sorted(folder.glob("scene_*.bmp")):
    with Image.open(path) as image:
        image.save(path.with_suffix(".png"))
