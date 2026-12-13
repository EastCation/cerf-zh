from __future__ import annotations

import os
import re
import shutil
from pathlib import Path
from typing import List, Optional, Tuple

from product_facts import QML_SOURCE_DIR
from tool_process import run_or_raise

CRT_FOLDER = "Microsoft.VC143.CRT"


class DeployError(Exception):
    pass


def _version_key(text: str) -> Tuple[int, ...]:
    return tuple(int(part) for part in re.findall(r"\d+", text))


def _newest(directories: List[Path]) -> Optional[Path]:
    present = [d for d in directories if d.is_dir()]
    return max(present, key=lambda d: _version_key(d.parent.parent.name)) if present else None


def _exe_architecture(exe: Path) -> str:
    data = exe.read_bytes()
    if len(data) < 0x40 or data[:2] != b"MZ":
        raise DeployError("{} is not a Windows executable".format(exe))
    pe_offset = int.from_bytes(data[0x3C:0x40], "little")
    if pe_offset + 6 > len(data) or data[pe_offset:pe_offset + 4] != b"PE\0\0":
        raise DeployError("{} has no valid PE header".format(exe))
    machine = int.from_bytes(data[pe_offset + 4:pe_offset + 6], "little")
    if machine == 0x8664:
        return "x64"
    if machine == 0x14C:
        return "x86"
    raise DeployError("unsupported Windows PE machine 0x{:04X}".format(machine))


def vc_runtime_dir(toolchain, architecture: str) -> Path:
    redist = Path(toolchain.instance["installationPath"]) / "VC" / "Redist" / "MSVC"
    found = _newest([d / architecture / CRT_FOLDER for d in redist.iterdir()]) if redist.is_dir() else None
    if found is None:
        raise DeployError("no {}\\{} under {}".format(architecture, CRT_FOLDER, redist))
    return found


def ucrt_dir(architecture: str) -> Path:
    kits = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / \
        "Windows Kits" / "10" / "Redist"
    candidates = sorted((d for d in kits.iterdir() if d.is_dir()), key=lambda d: _version_key(d.name),
                        reverse=True) if kits.is_dir() else []
    for version in candidates:
        dlls = version / "ucrt" / "DLLs" / architecture
        if dlls.is_dir():
            return dlls
    raise DeployError("no ucrt\\DLLs\\{} under {}".format(architecture, kits))


def vcpkg_dll_dir(root: Path, architecture: str) -> Path:
    triplet = "x64-windows" if architecture == "x64" else "x86-windows"
    directory = root / "vcpkg_installed" / triplet / triplet / "bin"
    if not directory.is_dir():
        raise DeployError("no vcpkg runtime DLL directory at {}".format(directory))
    return directory


def _copy_dlls(source: Path, out: Path) -> int:
    count = 0
    for dll in sorted(source.glob("*.dll")):
        shutil.copy2(str(dll), str(out / dll.name))
        count += 1
    if count == 0:
        raise DeployError("{} holds no DLL".format(source))
    return count


def deploy(root: Path, exe: Path, qt_prefix: Path, toolchain) -> None:
    windeployqt = qt_prefix / "bin" / "windeployqt.exe"
    run_or_raise([windeployqt, "--release", "--no-compiler-runtime", "--no-translations", "--qmldir",
                  root / QML_SOURCE_DIR, exe], DeployError, "windeployqt")
    architecture = _exe_architecture(exe)
    runtime = vc_runtime_dir(toolchain, architecture)
    ucrt = ucrt_dir(architecture)
    vcpkg = vcpkg_dll_dir(root, architecture)
    copied = _copy_dlls(runtime, exe.parent) + _copy_dlls(ucrt, exe.parent)
    copied += _copy_dlls(vcpkg, exe.parent)
    print("[DEPLOY] Qt from {}; {} runtime DLLs from {}, {}, and {}".format(qt_prefix, copied, runtime,
                                                                            ucrt, vcpkg), flush=True)
