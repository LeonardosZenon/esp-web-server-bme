Import("env")
import shutil, os

src = os.path.join(env["PROJECT_DIR"], "README.md")
dst = os.path.join(env["PROJECT_DIR"], "src", "data", "README.md")

if os.path.exists(src):
    shutil.copy2(src, dst)
    print("[Script] README.md -> src/data/README.md")
else:
    print("[Script] WARNING: README.md not found, skipping copy")
