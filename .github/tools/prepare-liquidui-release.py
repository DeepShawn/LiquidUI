from pathlib import Path
import argparse
import hashlib
import json
import plistlib
import shutil
import struct
import subprocess
import tarfile
from zipfile import ZipFile, ZipInfo

parser = argparse.ArgumentParser()
parser.add_argument("native", type=Path)
parser.add_argument("web", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
native = args.output / "native"
vue = args.output / "vue"
native.mkdir(parents=True, exist_ok=True)
vue.mkdir(parents=True, exist_ok=True)
app = "LiquidUI-native-v0.1.0-preview.1"

def only(directory, candidate):
    files = sorted(path for path in directory.glob(candidate) if path.is_file())
    assert len(files) == 1, (directory, candidate, files)
    return files[0]

def check_zip(path):
    archive = ZipFile(path)
    assert archive.testzip() is None, path
    return archive

def zip_frontend(source, output, relative=False):
    index = (source / "index.html").read_text()
    assert "<html" in index and "<script" in index, source
    assert (source / "assets").is_dir(), source
    if relative:
        assert './assets/' in index, source
    with ZipFile(output, "w") as result:
        for item in sorted(source.rglob("*")):
            if item.is_file():
                result.writestr(ZipInfo(item.relative_to(source).as_posix()), item.read_bytes())
    with check_zip(output) as result:
        assert "index.html" in result.namelist()

def native_payload(build, glob, suffix):
    target = native / (app + suffix)
    shutil.copyfile(only(args.native / build, glob), target)
    return target

apk = native_payload("LiquidUI-native-Android-debug", "*.apk", "-android-universal-debug.apk")
with check_zip(apk) as package:
    assert {"AndroidManifest.xml", "classes.dex"}.issubset(package.namelist())
    for architecture in ("arm64-v8a", "armeabi-v7a", "x86_64"):
        name = f"lib/{architecture}/libliquidui_android.so"
        with package.open(name) as library:
            assert library.read(4) == b"\x7fELF"

ipa = native_payload("LiquidUI-native-iOS-iPadOS-unsigned", "*.ipa", "-ios-ipados-unsigned.ipa")
with check_zip(ipa) as bundle:
    prefix = "Payload/LiquidUI.app/"
    metadata = plistlib.loads(bundle.read(prefix + "Info.plist"))
    assert set(metadata["UIDeviceFamily"]) == {1, 2}
    assert metadata["CFBundleShortVersionString"] == "0.1.0"
    assert prefix + metadata["CFBundleExecutable"] in bundle.namelist()

deb = native_payload("LiquidUI-native-Linux-x64", "*.deb", "-linux-amd64.deb")
assert subprocess.check_output(["dpkg-deb", "-f", deb, "Architecture"], text=True).strip() == "amd64"
assert subprocess.check_output(["dpkg-deb", "-f", deb, "Version"], text=True).strip() == "0.1.0"
assert "/usr/bin/LiquidUI" in subprocess.check_output(["dpkg-deb", "-c", deb], text=True)

windows = native_payload("LiquidUI-native-Windows-x64", "*.zip", "-windows-x64.zip")
with check_zip(windows) as bundle:
    executables = [name for name in bundle.namelist() if name.endswith("LiquidUI.exe")]
    assert len(executables) == 1
    data = bundle.read(executables[0])
    pe = struct.unpack_from("<I", data, 60)[0]
    assert data.startswith(b"MZ") and data[pe:pe + 4] == b"PE\0\0"
    assert struct.unpack_from("<H", data, pe + 4)[0] == 0x8664

mac = native_payload("LiquidUI-native-macOS", "*.zip", "-macos-universal.zip")
with check_zip(mac) as bundle:
    prefix = "LiquidUI.app/Contents/"
    metadata = plistlib.loads(bundle.read(prefix + "Info.plist"))
    assert metadata["CFBundleShortVersionString"] == "0.1.0"
    with bundle.open(prefix + "MacOS/" + metadata["CFBundleExecutable"]) as executable:
        header = executable.read(8)
        magic, count = struct.unpack(">II", header)
        assert magic in (0xCAFEBABE, 0xCAFEBABF) and count == 2
        entry = 20 if magic == 0xCAFEBABE else 32
        architectures = {struct.unpack(">I", executable.read(entry)[:4])[0] for _ in range(count)}
        assert architectures == {0x01000007, 0x0100000C}

zip_frontend(args.web / "LiquidUI-web", native / (app + "-react-web.zip"))

package_path = vue / "liquidui-vue-1.0.3.tgz"
shutil.copyfile(only(args.web / "LiquidUI-vue", "*.tgz"), package_path)
with tarfile.open(package_path) as tarball:
    metadata_file = tarball.extractfile("package/package.json")
    assert metadata_file
    metadata = json.load(metadata_file)
    assert (metadata["name"], metadata["version"]) == ("@liquidui/vue", "1.0.3")
    assert {"package/dist/index.js", "package/dist/index.d.ts", "package/dist/styles.css", "package/LICENSE"}.issubset(tarball.getnames())

zip_frontend(args.web / "LiquidUI-vue-web", vue / "LiquidUI-vue-1.0.3-web.zip", relative=True)

manifest = {}
for item in sorted((*native.iterdir(), *vue.iterdir())):
    with item.open("rb") as content:
        digest = hashlib.file_digest(content, "sha256").hexdigest()
    manifest[item.name] = {"size": item.stat().st_size, "digest": "sha256:" + digest}
(args.output / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
for name, data in manifest.items():
    print(name, data["size"])
