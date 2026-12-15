# Downloads the Demucs weights (ggml format, converted by demucs.cpp's author) used by TCHISKI SPLIT.
# htdemucs (4 instruments) and htdemucs_6s (6 instruments). Run by the build, never by the user.
import json, os, sys, urllib.request
out = sys.argv[1] if len(sys.argv) > 1 else "models"
os.makedirs(out, exist_ok=True)
base = "https://huggingface.co/api/datasets/Retrobear/demucs.cpp/tree/main"
def listing(path=""):
    url = base + ("/" + path if path else "")
    with urllib.request.urlopen(url) as r:
        items = json.load(r)
    files = []
    for it in items:
        if it.get("type") == "directory":
            files += listing(it["path"])
        else:
            files.append((it["path"], it.get("size", 0)))
    return files
files = listing()
for f, s in files:
    print("  available:", f, s)
def pick(want):
    cands = [f for f, s in files if f.endswith(".bin") and want(f.lower())]
    cands.sort(key=lambda f: (0 if "f16" in f.lower() else 1, len(f)))
    return cands[0] if cands else None
four = pick(lambda f: "htdemucs" in f and "6s" not in f and "ft" not in f and "v3" not in f and "mmi" not in f)
six = pick(lambda f: "htdemucs" in f and "6s" in f)
print("4 instruments:", four)
print("6 instruments:", six)
if not four or not six:
    sys.exit("could not find the weights")
for f, name in ((four, "demucs-4.bin"), (six, "demucs-6.bin")):
    url = "https://huggingface.co/datasets/Retrobear/demucs.cpp/resolve/main/" + f
    dst = os.path.join(out, name)
    urllib.request.urlretrieve(url, dst)
    print("downloaded", dst, os.path.getsize(dst))
