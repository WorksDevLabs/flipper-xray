"""Offline checks. Use --source to additionally compare the release with this checkout."""
import hashlib
import io
from pathlib import Path
import re
import subprocess
import sys
import zipfile

root = Path(__file__).resolve().parents[1]
release = root / "release" / "2.3.0"
credentials = re.compile(
    rb"-----BEGIN (?:[A-Z0-9]+ )*PRIVATE KEY-----|(?:gh[pousr]_[A-Za-z0-9]{36,})|"
    rb"github_pat_[A-Za-z0-9_]{80,}|(?:AKIA|ASIA)[A-Z0-9]{16}|"
    rb"xox[baprs]-[A-Za-z0-9-]{20,}|sk-(?:proj-)?[A-Za-z0-9_-]{36,}"
)
private = re.compile(r"(?i)(?:^|/)(?:\.env(?:\..*)?|apps_data/.*|backups?/.*)|\.(?:pfx|key|pem|bin|csv|pcap|log|p12)$")

def check(ok, message):
    if not ok:
        raise ValueError(message)

def scan(name, data):
    check(not private.search(name), "Private file type: " + name)
    check(not credentials.search(data), "Possible credential in " + name)
    check(not re.search(rb"(?i)[a-z]:\\users\\[^\\\r\n]+\\", data), "Local user path in " + name)
    if name.endswith(".html"):
        check(b"default-src 'none'" in data, "Missing offline CSP")
        check(not re.search(rb"(?i)<script[^>]*\bsrc\s*=|\b(?:fetch|eval|WebSocket|XMLHttpRequest)\s*\(|\.innerHTML\s*=",data), "Unsafe viewer change")
    if name.startswith(".github/workflows/") and name.endswith(".yml"):
        for line in data.splitlines():
            if b"uses:" in line:
                check(re.fullmatch(rb"\s*-?\s*uses: [\w./-]+@[0-9a-f]{40}\s*",line), "Unpinned action")
        check(b"pull_request_target" not in data, "Privileged pull request trigger")

def git(*args):
    return subprocess.check_output(["git", *args], cwd=root)

if (root / ".git").exists():
    objects = git("rev-list", "--objects", "--all").splitlines()
    for obj in objects:
        sha, _, path = obj.partition(b" ")
        if path and git("cat-file", "-t", sha.decode()).strip() == b"blob":
            scan(path.decode(errors="replace"), git("cat-file", "blob", sha.decode()))
    print("History scan passed")
    for name in git("ls-files", "-z").decode().split("\0"):
        if name:
            scan(name, (root / name).read_bytes())
else:
    for p in root.rglob("*"):
        if p.is_file():
            scan(p.relative_to(root).as_posix(), p.read_bytes())

def digest(data):
    return hashlib.sha256(data).hexdigest()

def validate(archive, manifest):
    checked = {}
    for line in manifest.decode("ascii").splitlines():
        match = re.fullmatch(r"([a-f0-9]{64})  ([A-Za-z0-9_./-]+)", line)
        check(match, "Invalid checksum line")
        expected, name = match.groups()
        check(name in archive and name not in checked, "Unexpected entry " + name)
        check(digest(archive[name]) == expected, "Checksum failed " + name)
        checked[name] = expected
    check(set(checked) == set(archive), "Incomplete manifest")

if release.exists():
    contents = {p.name:p.read_bytes() for p in release.iterdir()}
    manifest = contents.pop("SHA256SUMS.txt")
    check(set(contents) == {"XRay-2.3.0.zip","xray2.fap","XRay.html","Live.html","Ultra100.html"}, "Asset list")
    workflow = (root / ".github/workflows/release-2.yml").read_text()
    check(digest(manifest)+"  SHA256SUMS.txt" in workflow,"Release manifest pin")
    validate(contents, manifest)
    app = contents["xray2.fap"]
    check(app.startswith(b"\x7fELF") and bytes.fromhex("4844475201000000010057000700001803000200") + b"X-Ray 2\0" in app and b"2.3.0  /" in app,"FAP metadata")
    with zipfile.ZipFile(io.BytesIO(contents["XRay-2.3.0.zip"])) as z:
        check(len(z.infolist()) <= 80 and sum(i.file_size for i in z.infolist()) < 4000000, "Archive limits")
        files = {}
        for info in z.infolist():
            name = info.filename
            check(re.fullmatch(r"(?:src/|tests/|viewer/|docs/)?[A-Za-z0-9_-][A-Za-z0-9_.-]*", name) and name not in files, "Archive path or duplicate")
            files[name] = z.read(info)
            scan(name, files[name])
    validate(files, files.pop("SHA256SUMS.txt"))
    check(files["xray2.fap"] == app, "Archive FAP mismatch")
    for name in ("Live.html","Ultra100.html","XRay.html"):
        check(contents[name] == files["viewer/"+name], "Viewer mismatch")
    if "--source" in sys.argv:
        for name, data in files.items():
            if name != "xray2.fap":
                check((root/name).read_bytes() == data, "Source mismatch " + name)
elif (root / ".git").exists():
    raise ValueError("Release directory missing")
print("PASS: credential patterns, local paths, offline viewers, workflow pins and available package integrity")
