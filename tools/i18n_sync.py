#!/usr/bin/env python3
"""Maintain the Qt translation catalog and the runtime JSON catalog."""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import urllib.request
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Dict, Iterable, List


ROOT = Path(__file__).resolve().parent.parent
TS_PATH = ROOT / "cerf-qt" / "i18n" / "zh_CN.ts"
JSON_PATH = ROOT / "cerf-qt" / "i18n" / "zh_CN.json"


def run(command: List[str]) -> None:
    subprocess.run(command, cwd=ROOT, check=True)


def messages(root: ET.Element) -> Iterable[ET.Element]:
    return root.findall("./context/message")


def source_text(message: ET.Element) -> str:
    return message.findtext("source", default="")


def translation_text(message: ET.Element) -> str:
    return message.findtext("translation", default="")


def set_translation(message: ET.Element, value: str) -> None:
    translation = message.find("translation")
    if translation is None:
        translation = ET.SubElement(message, "translation")
    translation.attrib.pop("type", None)
    translation.text = value


def extract() -> None:
    TS_PATH.parent.mkdir(parents=True, exist_ok=True)
    run([
        "lupdate",
        "cerf-qt",
        "-recursive",
        "-no-obsolete",
        "-tr-function-alias",
        "translate+=UiText",
        "-tr-function-alias",
        "translate+=UiTextUtf8",
        "-ts",
        str(TS_PATH),
    ])

    existing: Dict[str, str] = {}
    if JSON_PATH.is_file():
        existing = json.loads(JSON_PATH.read_text(encoding="utf-8"))
    tree = ET.parse(TS_PATH)
    for message in messages(tree.getroot()):
        key = source_text(message)
        if key in existing and existing[key]:
            set_translation(message, existing[key])
    tree.write(TS_PATH, encoding="utf-8", xml_declaration=True)


def untranslated() -> List[ET.Element]:
    tree = ET.parse(TS_PATH)
    return [message for message in messages(tree.getroot())
            if source_text(message) and not translation_text(message)]


def translate() -> None:
    pending = untranslated()
    if not pending:
        return
    api_key = os.environ.get("OPENAI_API_KEY")
    if not api_key:
        raise SystemExit("OPENAI_API_KEY is required for new translation entries")
    endpoint = os.environ.get("OPENAI_BASE_URL") or "https://api.openai.com/v1"
    endpoint += "/chat/completions"
    model = os.environ.get("OPENAI_MODEL", "gpt-4o-mini")
    payload = {
        "model": model,
        "temperature": 0,
        "response_format": {"type": "json_object"},
        "messages": [{
            "role": "system",
            "content": "Translate CERF emulator UI strings from English to Simplified Chinese. "
                       "Preserve placeholders, HTML/XML tags, ampersand shortcuts, and newlines. "
                       "Return a JSON object mapping each input string to its translation.",
        }, {
            "role": "user",
            "content": json.dumps([source_text(message) for message in pending], ensure_ascii=False),
        }],
    }
    request = urllib.request.Request(
        endpoint,
        data=json.dumps(payload, ensure_ascii=False).encode("utf-8"),
        headers={"Authorization": "Bearer " + api_key, "Content-Type": "application/json"},
    )
    with urllib.request.urlopen(request) as response:
        result = json.loads(response.read().decode("utf-8"))
    translations = json.loads(result["choices"][0]["message"]["content"])
    tree = ET.parse(TS_PATH)
    for message in messages(tree.getroot()):
        key = source_text(message)
        if not translation_text(message) and key in translations:
            set_translation(message, translations[key])
    tree.write(TS_PATH, encoding="utf-8", xml_declaration=True)


def tokens(value: str) -> List[str]:
    return re.findall(r"%\d+|%n|&[A-Za-z]|<[^>]+>|\{[^}]+\}", value)


def check() -> None:
    tree = ET.parse(TS_PATH)
    failures = []
    for message in messages(tree.getroot()):
        source = source_text(message)
        target = translation_text(message)
        if not target:
            failures.append("untranslated: {}".format(source))
            continue
        if sorted(tokens(source)) != sorted(tokens(target)):
            failures.append("placeholder or markup mismatch: {}".format(source))
    if failures:
        raise SystemExit("\n".join(failures))


def write_json() -> None:
    tree = ET.parse(TS_PATH)
    catalog = {source_text(message): translation_text(message)
               for message in messages(tree.getroot())
               if source_text(message) and translation_text(message)}
    JSON_PATH.write_text(json.dumps(catalog, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def compile_catalog() -> None:
    run(["lrelease", str(TS_PATH), "-qm", str(TS_PATH.with_suffix(".qm"))])


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=("extract", "translate", "check", "json", "compile"))
    args = parser.parse_args()
    {"extract": extract, "translate": translate, "check": check,
     "json": write_json, "compile": compile_catalog}[args.command]()
    return 0


if __name__ == "__main__":
    sys.exit(main())
