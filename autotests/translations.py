#!/usr/bin/env python3
"""The translations are kept by hand: checks that nothing is missing from them nor left over."""
import json
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent
string = r'"((?:[^"\\]|\\.)*)"'
comma = r"\s*,\s*"
plain = re.compile(rf"\bk?l?i18nc\(\s*{string}{comma}{string}")
plural = re.compile(rf"\bk?l?i18ncp\(\s*{string}{comma}{string}{comma}{string}")
other_domain = re.compile(rf"\bi18ndc\(\s*{string}{comma}{string}{comma}{string}")
any_call = re.compile(r"\bk?l?x?i18n\w*\(")
entry = re.compile(rf"^msgctxt {string}\nmsgid {string}\n(?:msgid_plural {string}\n)?((?:msgstr(?:\[\d\])? {string}(?:\n|\Z))+)", re.M)
rootfs = "distro/rootfs/usr/share/plasma"


def domains(name):
    """The catalogues where the texts of a file are looked for."""
    if name.startswith("src/"):
        return ["plasmacenter"]
    if name.startswith("distro/setup/"):
        return ["merlos_setup"]
    if name.startswith("distro/tray/"):
        return ["plasma_applet_org.plasmacenter.tray"]
    if name.startswith("distro/shutdown/"):
        return ["merlos_shutdown"]
    if name.startswith("distro/sharing/"):
        return ["plasmacenter_sharing"]
    if name.startswith("distro/widgets/"):  # copied into both when installing
        return ["plasma_applet_org.plasmacenter.notifications", "plasma_applet_org.plasmacenter.quicksettings"]
    if found := re.match(rf"{rootfs}/(plasmoids|shells)/([^/]+)/", name):
        return [f"plasma_{'applet' if found[1] == 'plasmoids' else 'shell'}_{found[2]}"]
    return []


def placeholders(text):
    return sorted(set(re.findall(r"%\d", text)))


used, wrong = {}, []
sources = [file for folder in ("src", "distro") for file in sorted((root / folder).rglob("*")) if file.is_file()]
for file in sources:
    if file.suffix not in {".cpp", ".h", ".qml", ".js", ".rs"}:
        continue
    name, text = str(file.relative_to(root)), file.read_text()
    here = {(context, one, "") for context, one in plain.findall(text)} | set(plural.findall(text))
    elsewhere = other_domain.findall(text)
    if here and not domains(name):
        wrong.append(f"{name}: has texts but no catalogue")
    for domain in domains(name):
        used.setdefault(domain, set()).update(here)
    for domain, context, one in elsewhere:
        if domain == "kwin":  # to recognise what it says, which is already translated
            continue
        used.setdefault(domain, set()).add((context, one, ""))
    if len(any_call.findall(text)) != len(plain.findall(text)) + len(plural.findall(text)) + len(elsewhere):
        wrong.append(f"{name}: a call that is not i18nc, i18ncp or i18ndc with its texts in double quotes")

languages = sorted(folder for folder in (root / "po").iterdir() if folder.is_dir())
for language in languages:
    for domain in sorted(used.keys() | {file.stem for file in language.glob("*.po")}):
        file = language / f"{domain}.po"
        name = file.relative_to(root)
        if not file.exists():
            wrong.append(f"{name}: there is no such file")
            continue
        content = file.read_text()
        entries = [(e[0], e[1], e[2], re.findall(rf"^msgstr(?:\[\d\])? {string}$", e[3], re.M)) for e in entry.findall(content)]
        if len(entries) != len(re.findall(r"^msgid ", content, re.M)) - 1:  # the first one is the header
            wrong.append(f"{name}: entries that cannot be read")
        known = [e[:3] for e in entries]
        needed = used.get(domain, set())
        wrong += [f"{name}: missing: {context} | {text}" for context, text, _ in sorted(needed - set(known))]
        wrong += [f"{name}: not used: {context} | {text}" for context, text, _ in sorted(set(known) - needed)]
        wrong += [f"{name}: twice: {context} | {text}" for context, text, _ in sorted({e for e in known if known.count(e) > 1})]
        for _, one, many, translations in entries:
            expected = placeholders(many or one)
            if len(translations) < (2 if many else 1) or any(not t or placeholders(t) != expected for t in translations):
                wrong.append(f"{name}: bad translation: {one}")

# The texts that Plasma reads from the metadata. Names of packages may be the same in every language.
codes = [language.name for language in languages]
for file in sources + sorted((root / "data").iterdir()):
    name = file.relative_to(root)
    if file.suffix == ".desktop":
        keys = dict(re.findall(r"^([\w\[\]]+)=(.*)$", file.read_text(), re.M))
        texts = {"Name", "GenericName", "Comment"}
    elif file.name in {"metadata.json", "decoration.json"}:
        keys = json.loads(file.read_text())["KPlugin"]
        texts = {"Description"}
    else:
        continue
    for key in sorted(texts & keys.keys()):
        wrong += [f"{name}: missing: {key}[{code}]" for code in codes if not keys.get(f"{key}[{code}]")]

print("\n".join(wrong) or f"{sum(map(len, used.values()))} strings in {len(used)} catalogues")
sys.exit(bool(wrong))
