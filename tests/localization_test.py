"""Check the message catalogue, three CLI languages and cross-language round trips."""

import ast
from copy import deepcopy
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

SOURCE = Path(__file__).resolve().parents[1]
CLI = Path(sys.argv[1]).resolve()
LANGUAGES = ("pt-BR", "en", "es")
KINDS = (
    "board component device signal test step parameter formula channel document connection".split()
)
STRING = r'"(?:[^"\\]|\\.)*"'
TEXT = rf"({STRING}(?:\s*{STRING})*)"
ROW = re.compile(rf"\{{\s*{TEXT}\s*,\s*{TEXT}\s*,\s*{TEXT}\s*\}}")
FORMAT = re.compile(r"%[-+0.# *0-9hljztLI]*[cdiufFeEgGaAoxXspn%]|\{[^}}]+\}")


def run(language, *args, ok=True):
    command = [str(CLI), "--lang", language, *map(str, args)]
    process = subprocess.run(command, capture_output=True, text=True, timeout=30)
    if (process.returncode == 0) != ok:
        raise AssertionError((args, process.returncode, process.stderr))
    return process.stdout if ok else process.stderr


def literal(expression):
    return "".join(ast.literal_eval(item) for item in re.findall(STRING, expression))


def check_tables():
    # Translation happens before printf formatting. A missing or changed
    # conversion could read a variadic argument with an incompatible type.
    seen = set()
    for path in sorted((SOURCE / "core/translations").glob("*.h")):
        data = path.read_text(encoding="utf-8")
        rows = ROW.findall(data)
        assert rows, path
        previous = ""
        for row in rows:
            source, english, spanish = map(literal, row)
            assert source > previous and source not in seen, source
            seen.add(source)
            previous = source
            for target in (english, spanish):
                assert target, source
                assert FORMAT.findall(source) == FORMAT.findall(target), (source, target)
        assert ROW.sub("", data).count('"') == 0, path
    # An unregistered literal in a new error path must be reviewed before release.
    pattern = re.compile(rf"\bbc_fail\s*\(\s*[^,]+,\s*{TEXT}")
    technical = {"%s", "%.*s", "CH347T: %s", "HID: %s: %s."}
    for folder in ("core", "runtime", "vendor/bpcb"):
        for path in (SOURCE / folder).rglob("*.c"):
            for expression in pattern.findall(path.read_text(encoding="utf-8")):
                message = literal(expression)
                assert message in seen or message in technical, (path, message)
    print(f"{len(seen)} translated entries with matching argument types and placeholders")


def structural_fields(fields):
    fields = deepcopy(fields)
    for field in fields:
        field.pop("label", None)
        field.pop("help", None)
        for option in field.get("options", []):
            option.pop("label", None)
    return fields


def captions(fields):
    for field in fields:
        yield field["label"]
        if field.get("help"):
            yield field["help"]
        for option in field.get("options", []):
            yield option["label"]


def check_forms():
    shared = set()
    for kind in KINDS:
        outputs = [json.loads(run(language, "catalog", kind)) for language in LANGUAGES]
        base = structural_fields(outputs[0])
        assert base and all(structural_fields(values) == base for values in outputs[1:]), kind
        for values in zip(*map(captions, outputs), strict=True):
            assert all(values), (kind, values)
            if len(set(values)) == 1:
                shared.add(values[0])
    # Components, dimensions, numeric selectors and protocol names are invariant.
    assert all(
        re.fullmatch(r"[A-Z0-9. /×±·-]+[g]?", item)
        or item.startswith("I²C: ch341t/")
        or item in {"Hexadecimal", "Modbus RTU", "Rigol DHO800/900"}
        for item in shared
    ), shared
    print(f"{len(KINDS)} catalogues with unchanged IDs, defaults and limits")


def check_project(root, language, index):
    name = ("Resistência por divisor", "Resistor divider", "Resistencia por divisor")[index]
    title = ("MANUAL DA BANCADA", "TEST BENCH MANUAL", "MANUAL DEL BANCO")[index]
    error = ("não é um projeto", "not a compatible", "no es un proyecto")[index]
    unit = ("Faixa aceita", "Accepted range", "Intervalo aceptado")[index]
    source = ("Simulação", "Simulation", "Simulación")[index]
    original = root / "example.bpcb"
    original.write_text("{}", encoding="utf-8")
    assert error in run(language, "validate", original, ok=False)
    run(language, "example", original)
    data = json.loads(original.read_text(encoding="utf-8"))
    assert data["tests"][0]["title"] == name
    data["board"]["notes"] = "Nome da placa · Keep this · Guardar %s"
    data["tests"][0]["title"] = "Placa"
    original.write_text(json.dumps(data), encoding="utf-8")
    saved = original.read_bytes()
    events = [
        json.loads(line)
        for line in run(language, "simulate-samples", original, "divisor").splitlines()
    ]
    assert any(unit in event.get("message", "") for event in events)
    assert events[-1]["status"] == "ok" and events[0]["message"] == "Placa"
    reading = next(event for event in events if event["type"] == "measurement")
    assert reading["value"] == 1000 and reading["verdict"] == "pass"
    assert reading["source"] == source, reading
    manual = root / "manual.pdf"
    run(language, "manual", original, manual)
    if shutil.which("pdftotext"):
        text = subprocess.check_output(["pdftotext", manual, "-"], text=True, timeout=15)
        assert title in text and "Guardar %s" in text
    package = root / "roundtrip.bancada"
    restored = root / "restored.bpcb"
    run(language, "export", original, package)
    other = LANGUAGES[(index + 1) % len(LANGUAGES)]
    run(other, "import", package, restored)
    reopened = json.loads(restored.read_text(encoding="utf-8"))
    for group in ("board", "components", "tests"):
        assert reopened[group] == data[group], (group, language)
    assert json.loads(run(other, "validate", restored)) == []
    assert original.read_bytes() == saved
    print(f"{language} → {other}: example, validation, 1000 Ω, PDF, .bancada and project data")


if __name__ == "__main__":
    check_tables()
    check_forms()
    assert "--lang" in run("invalid", "--help", ok=False)
    for index, language in enumerate(LANGUAGES):
        with tempfile.TemporaryDirectory() as folder:
            check_project(Path(folder), language, index)
