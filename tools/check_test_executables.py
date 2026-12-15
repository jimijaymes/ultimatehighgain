import pathlib, re, subprocess, sys
base = sys.argv[1] if len(sys.argv)>1 else "origin/main"
paths = subprocess.check_output(["git","diff","--name-only",base,"HEAD"],text=True).splitlines()
bad=[]
for name in paths:
    p=pathlib.Path(name)
    if not name.startswith(".github/workflows/") or not p.is_file(): continue
    for i,line in enumerate(p.read_text().splitlines(),1):
        if not re.search(r'\b(?:g\+\+|clang\+\+|gcc|clang)\s',line): continue
        for m in re.finditer(r'(?:^|\s)-o\s+("[^"]+"|\S+)',line):
            dest=m.group(1).strip('"')
            if not dest.startswith(("$RUNNER_TEMP/","${RUNNER_TEMP}/")):
                bad.append(f"{name}:{i}: executable must use RUNNER_TEMP: {dest}")
            elif dest.rsplit("/",1)[-1] in ("audit","test","a.out"):
                bad.append(f"{name}:{i}: use a test-specific executable name")
if bad:
    print("\n".join(bad)); sys.exit(1)
print("Test executable path check passed")
