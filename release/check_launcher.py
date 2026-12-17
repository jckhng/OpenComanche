"""Check an extracted player launcher in isolation with harmless argument recorders."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

WINDOWS = os.name == "nt"


def check(extracted, temp):
    launcher = "Play.cmd" if WINDOWS else "play.sh"
    folder = temp / "Flight & Test!"
    folder.mkdir()
    shutil.copyfile(extracted / launcher, folder / launcher)
    stub = temp / "echo-args.cpp"
    stub.write_text('#include <iostream>\nint main(int n, char** args) {\n'
                    '    for (int i = 0; i < n; ++i) { std::cout << "arg=" << args[i] << "\\n"; }\n'
                    '    return 0;\n}\n')
    binary = temp / ("args.exe" if WINDOWS else "args")
    subprocess.run(["g++", str(stub), "-o", str(binary)], check=True)
    game, cd = temp / "Game (DOS) & Test!", temp / "CD data"
    for root in (game, cd):
        root.mkdir()
    for file in (game / "COMANCHE.EXE", game / "COMANCHE.NAM", cd / "C1.DTA"):
        file.touch()
    env = dict(os.environ, LOCALAPPDATA=str(temp), XDG_DATA_HOME=str(temp))
    for key in ("COMANCHE_INSTALL", "COMANCHE_CD"):
        env.pop(key, None)
    command = ["cmd.exe", "/d", "/c", launcher] if WINDOWS else ["sh", launcher]
    for key, player in (("", "enhanced"), ("2", "faithful"), ("3", "openxr")):
        path = folder / ("comanche_" + player + (".exe" if WINDOWS else ""))
        shutil.copy(binary, path)
        for preset in (False, True):
            local = env.copy()
            line = key + "\n"
            if preset:
                local.update(COMANCHE_INSTALL=str(game), COMANCHE_CD=str(cd))
            else:
                line += (f'"{game}"\n"{cd}"\n' if WINDOWS else f"{game}\n{cd}\n")
            answers = temp / "answers.txt"
            answers.write_text(line)
            with answers.open() as stream:
                result = subprocess.run(command, cwd=folder, env=local, text=True, stdin=stream,
                                        capture_output=True, timeout=15)
            args = [Path(s.split("arg=", 1)[1]) for s in result.stdout.splitlines() if "arg=" in s]
            if result.returncode or args != [path, game, cd, temp / "OpenComanche" / player]:
                raise ValueError((player, preset, result.stdout, result.stderr))
    for line in ("4\n", "1\nbad\nbad\n"):
        result = subprocess.run(command, cwd=folder, env=env, text=True, input=line, capture_output=True, timeout=15)
        if not result.returncode or "arg=" in result.stdout:
            raise ValueError("Invalid launch was accepted")
    print(launcher, "passed all three modes with prompts, preset paths and invalid inputs")


if __name__ == "__main__":
    extracted = Path(sys.argv[1]).resolve()
    manifest = json.loads((extracted / "manifest.json").read_bytes())
    for entry in manifest["files"]:
        file = (extracted / entry["path"]).resolve()
        if extracted not in file.parents or hashlib.sha256(file.read_bytes()).hexdigest() != entry["sha256"]:
            raise ValueError(entry["path"])
    with TemporaryDirectory(dir=extracted.parent) as directory:
        check(extracted, Path(directory))
