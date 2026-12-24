#!/usr/bin/env python3
import json, os, re, stat, subprocess, sys, tempfile, urllib.request, zipfile

TOOLS_DIR = os.path.abspath("cia_tools")
os.makedirs(TOOLS_DIR, exist_ok=True)
TOKEN = os.environ.get("GH_TOKEN", "")


def make_headers(api=False):
    h = {"User-Agent": "MedSim3DS-CI-Builder"}
    if api:
        h["Accept"] = "application/vnd.github+json"
    if TOKEN:
        h["Authorization"] = f"Bearer {TOKEN}"
    return h


def http_get_text(url):
    req = urllib.request.Request(url, headers=make_headers(api=False))
    with urllib.request.urlopen(req, timeout=30) as r:
        return r.read().decode("utf-8", errors="replace")


def http_get_json(url):
    req = urllib.request.Request(url, headers=make_headers(api=True))
    with urllib.request.urlopen(req, timeout=30) as r:
        return json.loads(r.read().decode("utf-8"))


def download_file(url, dest_path):
    req = urllib.request.Request(url, headers=make_headers(api=False))
    with urllib.request.urlopen(req, timeout=60) as r, open(dest_path, "wb") as out:
        out.write(r.read())


def make_executable(path):
    st = os.stat(path)
    os.chmod(path, st.st_mode | stat.S_IEXEC | stat.S_IXGRP | stat.S_IXOTH)


def find_binary_in_zip(zip_path, bin_name, dest_path):
    with zipfile.ZipFile(zip_path, "r") as zf:
        cands = []
        for name in zf.namelist():
            if name.endswith("/"):
                continue
            base = os.path.basename(name)
            low = name.lower()
            if base == bin_name and not low.endswith(".exe"):
                sc = 10 if any(x in low for x in ["linux-x86_64", "ubuntu"]) else (5 if "linux" in low else -10)
                cands.append((sc, name))
        if not cands:
            return False
        cands.sort(key=lambda x: x[0], reverse=True)
        with zf.open(cands[0][1]) as src, open(dest_path, "wb") as dst:
            dst.write(src.read())
        make_executable(dest_path)
        return True


def binary_works(path, args):
    try:
        r = subprocess.run([path] + args, capture_output=True, text=True, timeout=10)
        return r.returncode not in (126, 127) and len(((r.stdout or "") + (r.stderr or "")).strip()) > 0
    except Exception:
        return False


def fetch_makerom():
    dest = os.path.join(TOOLS_DIR, "makerom")
    try:
        for rel in http_get_json("https://api.github.com/repos/3DSGuy/Project_CTR/releases?per_page=20"):
            for a in rel.get("assets", []):
                n = a.get("name", "").lower()
                if "makerom" in n and ("ubuntu" in n or "linux" in n) and "x86_64" in n and n.endswith(".zip"):
                    with tempfile.NamedTemporaryFile(suffix=".zip", delete=False) as tf:
                        zp = tf.name
                    download_file(a["browser_download_url"], zp)
                    ok = find_binary_in_zip(zp, "makerom", dest)
                    os.unlink(zp)
                    if ok and binary_works(dest, ["-h"]):
                        return dest
    except Exception:
        pass
    sd = os.path.join(TOOLS_DIR, "Project_CTR")
    subprocess.run(["git", "clone", "--depth", "1", "https://github.com/3DSGuy/Project_CTR.git", sd], check=True)
    md = os.path.join(sd, "makerom")
    subprocess.run(["make", "-C", md, "deps"], check=True)
    subprocess.run(["make", "-C", md], check=True)
    for c in [os.path.join(md, "bin", "makerom"), os.path.join(md, "makerom")]:
        if os.path.isfile(c):
            make_executable(c)
            return c
    raise RuntimeError("makerom build failed")


def fetch_bannertool():
    dest = os.path.join(TOOLS_DIR, "bannertool")
    try:
        for rel in http_get_json("https://api.github.com/repos/Epicpkmn11/bannertool/releases?per_page=10"):
            for a in rel.get("assets", []):
                n = a.get("name", "").lower()
                if n.endswith(".zip") and ("bannertool" in n or "linux" in n):
                    with tempfile.NamedTemporaryFile(suffix=".zip", delete=False) as tf:
                        zp = tf.name
                    download_file(a["browser_download_url"], zp)
                    ok = find_binary_in_zip(zp, "bannertool", dest)
                    os.unlink(zp)
                    if ok and binary_works(dest, []):
                        return dest
    except Exception:
        pass
    sd = os.path.join(TOOLS_DIR, "3ds-bannertool")
    bd = os.path.join(sd, "build")
    subprocess.run(["git", "clone", "--depth", "1", "--recursive", "https://github.com/carstene1ns/3ds-bannertool.git", sd], check=True)
    subprocess.run(["cmake", "-S", sd, "-B", bd], check=True)
    subprocess.run(["cmake", "--build", bd], check=True)
    for root, _, files in os.walk(bd):
        if "bannertool" in files:
            c = os.path.join(root, "bannertool")
            make_executable(c)
            return c
    raise RuntimeError("bannertool build failed")


def prepare_rsf():
    with open("cia.rsf", "r", encoding="utf-8") as f:
        txt = f.read()
    try:
        src = http_get_text("https://raw.githubusercontent.com/3DSGuy/Project_CTR/master/makerom/src/exheader.c")
        pl = [l.strip() for l in src.splitlines() if "priority" in l.lower()]
        adds = any(("+ 0x20" in l or "+ 32" in l or "+= 0x20" in l or "+= 32" in l) for l in pl)
        txt = re.sub(r"(Priority\s*:\s*)\d+", rf"\g<1>{'16' if adds else '48'}", txt)
    except Exception:
        pass
    with open("cia_build.rsf", "w", encoding="utf-8", newline="\n") as f:
        f.write(txt)
    return "cia_build.rsf"


def main():
    bt, mr, rsf = fetch_bannertool(), fetch_makerom(), prepare_rsf()
    subprocess.run([bt, "makebanner", "-i", "assets/banner.png", "-a", "assets/banner.wav", "-o", "banner.bin"], check=True)
    subprocess.run([
        mr, "-f", "cia", "-o", "MedSim3DS.cia", "-rsf", rsf,
        "-target", "t", "-exefslogo",
        "-elf", "MedSim3DS.elf", "-icon", "MedSim3DS.smdh", "-banner", "banner.bin",
        "-major", "1", "-minor", "0", "-micro", "0"
    ], check=True)
    if not os.path.isfile("MedSim3DS.cia") or os.path.getsize("MedSim3DS.cia") == 0:
        sys.exit("MedSim3DS.cia creation failed")
    print(f"Built MedSim3DS.cia ({os.path.getsize('MedSim3DS.cia')} bytes)")


if __name__ == "__main__":
    main()
