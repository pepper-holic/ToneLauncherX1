"""Finds what no longer fits together: the screens, the manual, the README, the versions and the public repository.
python check_sync.py [--simulator COMMAND]
COMMAND starts simulator.exe. With it, the pictures of the manual are compared with the screens of now. Exit code 0: all fits."""
import argparse
import html
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent
PUBLIC_BRANCH = "launcher/main"
UI_FILES = ("source/main/display_korean.c", "source/main/web/language.js")
README = {"ko": "README.ko.md", "en": "README.md"}
PAGES = {"ko": "manual/korean", "en": "manual/english"}
IMAGES = {"ko": "manual/images", "en": "manual/images_english"}
PDF = {"ko": "manual/톤발사대X1_사용설명서.pdf", "en": "manual/ToneLauncherX1_Manual.pdf"}
# the manual also uses these as plain words, not as names of buttons
PLAIN_WORDS = {"짧게 누르기", "길게 누르기", "프리셋 전체", "Scene 불러오기", "Tap", "Hold", "The whole preset"}
VERSION = r"\d+\.\d+\.\d+"


def read(name):
    return (ROOT / name).read_text(encoding="utf-8")


def git(*arguments):
    result = subprocess.run(["git", "-c", "core.quotepath=false", *arguments], cwd=ROOT, capture_output=True, encoding="utf-8", errors="replace")
    if result.returncode:
        raise RuntimeError(f"git {' '.join(arguments)}: {result.stderr.strip()}")
    return result.stdout


def list_pages(language):
    return [path.relative_to(ROOT).as_posix() for path in sorted((ROOT / PAGES[language]).glob("pages_*.html"))]


def parse_texts(name, text):
    """pairs of the English and the Korean text"""
    if name.endswith(".c"):
        return re.findall(r'\{\s*"((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)"\s*\}', text)
    pairs = re.findall(r"""^    '((?:[^'\\]|\\.)*)': (?:'|")(.*)(?:'|"),?\s*$""", text, re.M)
    return [(english, korean) for korean, english in pairs]


def find_retired_names():
    """texts that a screen had once, but none has now"""
    now = {"en": set(), "ko": set()}
    before = {"en": set(), "ko": set()}
    for name in UI_FILES:
        for english, korean in parse_texts(name, read(name)):
            now["en"].add(english)
            now["ko"].add(korean)
        for commit in git("log", "--format=%H", "HEAD", "--", name).split():
            for english, korean in parse_texts(name, git("show", f"{commit}:{name}")):
                before["en"].add(english)
                before["ko"].add(korean)
    known = now["en"] | now["ko"] | PLAIN_WORDS
    return {language: before[language] - known for language in before}


def check_names():
    """names of buttons are bold, in quotes, or the first cell of a table"""
    problems = []
    retired = find_retired_names()
    for language in README:
        for name in [README[language], *list_pages(language)]:
            for number, line in enumerate(read(name).splitlines(), 1):
                names = re.findall(r'<b>([^<]+)</b>|\*\*([^*]+)\*\*|(?<![=\w])"([^"<>=]{1,60})"(?!>)|<tr><td>([^<]+)</td>', line)
                for text in {html.unescape("".join(groups)).strip(" .:") for groups in names}:
                    if text in retired[language]:
                        problems.append(f"{name}:{number}: no screen has \"{text}\" any more")
    return problems


def check_versions():
    version = re.search(r'PROJECT_VER "([^"]+)"', read("source/CMakeLists.txt"))[1]
    found = {name: re.search(rf"(?:Beta|베타) ({VERSION})", read(name)) for name in README.values()}
    found["CHANGELOG.md"] = re.search(rf"^## ({VERSION})", read("CHANGELOG.md"), re.M)
    return [f"{name}: version {match[1] if match else 'missing'}, the firmware is {version}"
            for name, match in found.items() if not match or match[1] != version]


def check_languages():
    """both manuals show the same pictures and touch the same places, both README have the same kinds of links"""
    problems = []
    for korean, english in zip(list_pages("ko"), list_pages("en"), strict=True):
        for kind, pattern in (("pictures", r'src="images/([^"]+)"'), ("places to touch", r"\{\{tap ([\d ]+)\|"), ("sections", r"<section")):
            if re.findall(pattern, read(korean)) != re.findall(pattern, read(english)):
                problems.append(f"{korean} and {english}: different {kind}")
    for kind, pattern in (("films", r"https://youtu\.be/"), ("sections", r"^#+ "), ("pictures", r"!\[")):
        counts = [len(re.findall(pattern, read(name), re.M)) for name in README.values()]
        if len(set(counts)) > 1:
            problems.append(f"{' and '.join(README.values())}: different number of {kind}, {counts}")
    return problems


def check_links():
    """files and headings that a README or the manual names"""
    problems = []
    for language, name in README.items():
        text = read(name)
        headings = {re.sub(r"[^\w\- ]", "", heading).strip().lower().replace(" ", "-") for heading in re.findall(r"^#+ (.*)$", text, re.M)}
        for link in re.findall(r"\]\(([^)\s]+)\)", text):
            is_missing = link[1:] not in headings if link.startswith("#") else "://" not in link and not (ROOT / link.split("#")[0]).exists()
            if is_missing:
                problems.append(f"{name}: {link} doesn't exist")
        for page in list_pages(language):
            for picture in re.findall(r'src="images/([^"]+)"', read(page)):
                if not (ROOT / IMAGES[language] / picture).exists():
                    problems.append(f"{page}: {IMAGES[language]}/{picture} doesn't exist")
    return problems


def check_pdf():
    problems = []
    for language, pdf in PDF.items():
        sources = (PAGES[language], IMAGES[language], "manual/style.css")
        made = git("log", "-1", "--format=%H", "--", pdf).strip()
        is_changed = bool(git("status", "--porcelain", "--", pdf).strip())
        newer = git("log", "--format=%h", f"{made}..HEAD", "--", *sources).split()
        if not is_changed and (newer or git("status", "--porcelain", "--", *sources).strip()):
            problems.append(f"{pdf}: older than its pages or pictures, run manual/build.py")
    return problems


def check_public():
    """lines that only the public branch has. A line with links may have other words here"""
    try:
        changed = git("diff", "--name-only", "--diff-filter=MD", "HEAD", PUBLIC_BRANCH).splitlines()
        deleted_here = git("diff", "--name-only", "--diff-filter=A", "HEAD", PUBLIC_BRANCH).splitlines()
    except RuntimeError:
        return [f"{PUBLIC_BRANCH} is unknown, run git fetch"]
    problems = []
    for name in changed + deleted_here:
        blob = git("rev-parse", f"{PUBLIC_BRANCH}:{name}").strip() if name in deleted_here or git("ls-tree", PUBLIC_BRANCH, "--", name) else None
        history = {line.split()[3] for line in git("log", "-m", "--no-abbrev", "--raw", "--format=", "HEAD", "--", name).splitlines() if line.startswith(":")}
        if blob is None or blob in history:
            continue
        here = read(name) if (ROOT / name).exists() else ""
        old_lines = {line for old in history if set(old) != {"0"} for line in git("cat-file", "blob", old).splitlines()}
        for line in git("cat-file", "blob", blob).splitlines():
            links = re.findall(r"https?://[^)\s\"<>]+", line)
            is_here = line.strip() in here or (links and all(link in here for link in links))
            if line.strip() and line not in old_lines and not is_here:
                problems.append(f"{name}: only {PUBLIC_BRANCH} has \"{line.strip()[:70]}\"")
    return problems


def check_pictures(simulator):
    from PIL import Image, ImageChops

    problems = []
    with tempfile.TemporaryDirectory() as folder:
        runs = {}
        for language in IMAGES:
            shots = Path(folder) / language
            shots.mkdir()
            command = f'{simulator} --manual {shots.as_posix()}{" --english" if language == "en" else ""}'
            runs[language] = subprocess.Popen(command, shell=True, cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for language, run in runs.items():
            shots = list((Path(folder) / language).glob("*.bmp")) if run.wait() == 0 else []
            if not shots:
                problems.append(f"{IMAGES[language]}: the simulator made no pictures")
            for shot in shots:
                picture = ROOT / IMAGES[language] / f"{shot.stem}.png"
                with Image.open(shot) as now, Image.open(picture) as shown:
                    now, shown = now.convert("RGB"), shown.convert("RGB")
                    if now.size != shown.size or ImageChops.difference(now, shown).getbbox():
                        problems.append(f"{IMAGES[language]}/{picture.name}: the screen looks different now")
    return problems


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--simulator", help="for example simulator/build/simulator.exe")
    arguments = parser.parse_args()
    checks = {"Names of buttons": check_names, "Versions": check_versions, "Korean and English": check_languages,
              "Links and files": check_links, "PDF": check_pdf, "Public repository": check_public}
    if arguments.simulator:
        checks["Pictures of the LCD"] = lambda: check_pictures(arguments.simulator)

    count = 0
    for title, check in checks.items():
        problems = check()
        count += len(problems)
        print(f"{'OK  ' if not problems else 'FAIL'} {title}")
        for problem in problems:
            print(f"     {problem}")
    if not arguments.simulator:
        print("SKIP Pictures of the LCD, needs --simulator")
    sys.exit(1 if count else 0)


if __name__ == "__main__":
    main()
