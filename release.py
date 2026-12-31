"""Packs a built firmware for others:  python release.py
Run it in an ESP-IDF terminal after "idf.py build". Writes a zip file and the install page to dist.
"python release.py serve" only opens the install page on this computer, any Python can do that. For others, dist/installer has to be on a web server with https."""
import functools
import hashlib
import http.server
import json
import re
import shutil
import subprocess
import sys
import webbrowser
import zipfile
from pathlib import Path

ROOT = Path(__file__).parent
BUILD = ROOT / "source" / "build_ws43b"
DIST = ROOT / "dist"
APP = "TonexController.bin"
INSTALLER = DIST / "installer"
DOWNLOAD = "ToneLauncherX1.zip"         # the same name for each version, the README links to it
PORT = 8000
DOCUMENTS = ["LICENSE", "NOTICE", "THIRD_PARTY_LICENSES.txt", "CHANGELOG.md", "KnownIssues.md"]

GUIDE = """톤발사대X1 {version}

처음 설치할 때 (USB)
README에 있는 설치 페이지를 PC의 Chrome이나 Edge로 여는 것이 가장 쉽습니다.
페이지를 쓸 수 없으면 아래처럼 합니다.
1. ToneX Editor로 페달의 프리셋을 백업하고, 보드에서 페달과 9 V 전원을 분리합니다.
2. 보드의 BOOT 버튼을 누른 채 PC에 USB로 연결합니다.
3. PC에 Python이 있으면 아래를 실행합니다. COM5는 장치 관리자의 포트 번호로 변경합니다.
   pip install esptool
   esptool --chip esp32s3 --port COM5 write-flash 0x0 first_install.bin
보드에 있던 설정은 모두 삭제됩니다. 페달의 톤은 변경되지 않습니다.

이미 쓰고 있을 때 (WiFi)
웹의 "펌웨어/정보"에서 update.bin을 선택합니다. 설정은 남습니다.


Tone Launcher X1 {version}

First install (USB)
The easiest way is the install page, see the README. Open it in Chrome or Edge on a computer.
If you can't use it:
1. Back up the presets of your pedal with ToneX Editor. Disconnect the pedal and the 9 V supply from the board.
2. Hold the BOOT button of the board while you connect it to the computer by USB.
3. If the computer has Python, run this. Replace COM5 by the port in the device manager.
   pip install esptool
   esptool --chip esp32s3 --port COM5 write-flash 0x0 first_install.bin
This erases all settings of the board. The tones in the pedal stay.

Update (WiFi)
Choose update.bin in "Firmware and about" on the web page. The settings stay.
"""


def read_version():
    text = (ROOT / "source" / "CMakeLists.txt").read_text(encoding="utf-8")
    return re.search(r'PROJECT_VER "([^"]+)"', text)[1]


def merge_firmware(output):
    """one file with the bootloader, partitions, app and pictures"""
    settings = json.loads((BUILD / "flasher_args.json").read_text(encoding="utf-8"))
    parts = [item for offset, name in settings["flash_files"].items() for item in (offset, name)]
    subprocess.run([sys.executable, "-m", "esptool", "--chip", "esp32s3", "merge-bin", "-o", str(output.resolve()), *settings["write_flash_args"], *parts],
                   cwd=BUILD, check=True, stdout=subprocess.DEVNULL)


def create_installer(version):
    """the page and the parts of the firmware. They are written one by one, so an update leaves the settings between them alone"""
    if INSTALLER.exists():
        shutil.rmtree(INSTALLER)
    shutil.copytree(ROOT / "installer", INSTALLER)
    settings = json.loads((BUILD / "flasher_args.json").read_text(encoding="utf-8"))
    parts = []
    for offset, name in settings["flash_files"].items():
        data = (BUILD / name).read_bytes()
        path = Path(name).name
        (INSTALLER / path).write_bytes(data)
        parts.append({"path": path, "offset": int(offset, 16), "md5": hashlib.md5(data).hexdigest(), "sha256": hashlib.sha256(data).hexdigest()})
    (INSTALLER / "firmware.json").write_text(json.dumps({"version": version, "parts": parts}, indent=1), encoding="utf-8")


class PageHandler(http.server.SimpleHTTPRequestHandler):
    # Windows can have another type for these, and then the browser refuses them
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, ".js": "text/javascript", ".css": "text/css"}


def serve_installer():
    with http.server.ThreadingHTTPServer(("127.0.0.1", PORT), functools.partial(PageHandler, directory=INSTALLER)) as server:
        address = f"http://localhost:{PORT}"
        print(f"{address}, stop with Ctrl+C")
        webbrowser.open(address)
        server.serve_forever()


def main():
    version = read_version()
    app = (BUILD / APP).read_bytes()
    if version.encode() not in app[:512]:
        sys.exit(f"{APP} is not version {version}, build it first")

    DIST.mkdir(exist_ok=True)
    if sys.argv[1:] == ["serve"]:
        create_installer(version)
        serve_installer()
        return

    merged = DIST / "first_install.bin"
    merge_firmware(merged)
    package = DIST / f"ToneLauncherX1-{version}.zip"
    with zipfile.ZipFile(package, "w", zipfile.ZIP_DEFLATED) as archive:
        archive.write(merged, merged.name)
        archive.writestr("update.bin", app)
        archive.writestr("INSTALL.txt", GUIDE.format(version=version))
        for name in DOCUMENTS:
            archive.write(ROOT / name, name)
        for manual in (ROOT / "manual").glob("*.pdf"):
            archive.write(manual, manual.name)
    merged.unlink()
    print(f"{package.relative_to(ROOT)}: {package.stat().st_size / 1e6:.1f} MB")

    create_installer(version)
    shutil.copyfile(package, INSTALLER / DOWNLOAD)
    (INSTALLER / ".nojekyll").touch()
    print(INSTALLER.relative_to(ROOT))


if __name__ == "__main__":
    main()
