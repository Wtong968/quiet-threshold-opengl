"""Extract the supplied OpenGL dependencies into vendor/."""
from pathlib import Path
from zipfile import ZipFile

root = Path(__file__).resolve().parent
for archive, prefix, destination in [
    ("glad.zip", "", "vendor/glad"),
    ("glfw-3.4.zip", "glfw-3.4/", "vendor/glfw"),
    ("glm-0.9.8.5.zip", "glm/", "vendor/glm"),
]:
    with ZipFile(root / archive) as z:
        for item in z.infolist():
            name = item.filename
            if item.is_dir() or not name.startswith(prefix):
                continue
            rel = name[len(prefix):]
            keep = (archive == "glad.zip" or
                    archive == "glfw-3.4.zip" and (rel.startswith(("src/", "include/", "CMake/")) or rel in ("CMakeLists.txt", "LICENSE.md")) or
                    archive == "glm-0.9.8.5.zip" and (rel.startswith("glm/") and rel.endswith((".hpp", ".inl", ".h")) or rel.endswith("copying.txt")))
            if not keep:
                continue
            target = root / destination / rel
            if not target.resolve().is_relative_to((root / destination).resolve()):
                raise ValueError(name)
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(z.read(item))
print("Dependencies ready.")
