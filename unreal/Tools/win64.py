"""Local Windows build and play with an optional standalone Python interpreter."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from datetime import datetime

PROJECT = Path(__file__).resolve().parents[1]
ROOT = PROJECT.parent
DEFAULT_ENGINE = Path(r"D:\epicgames\UE_5.9")
MODES = ("play", "editor", "capture", "package", "probe")
MAP = "/Game/Orla/Orla"
STAMP = datetime.now().strftime("%Y%m%d-%H%M%S-%f")


def require(path, message):
    if not path.is_file():
        raise RuntimeError(f"{message}\n{path}")
    return path


def identify(engine):
    descriptor = require(engine / "Engine/Build/Build.version", "Falta Build.version.")
    version = json.loads(descriptor.read_text(encoding="utf-8-sig"))
    core = (version["MajorVersion"], version["MinorVersion"])
    if core != (5, 9):
        raise RuntimeError(
            f"Esta revisão usa UE 5.9.x. Instalação encontrada: {core[0]}.{core[1]}. Confira UE59_ROOT."
        )
    return f"5.9.{version['PatchVersion']}", descriptor


def check_toolchain():
    import winreg

    vswhere = (
        Path(os.environ["ProgramFiles(x86)"])
        / "Microsoft Visual Studio/Installer/vswhere.exe"
    )
    require(
        vswhere,
        "Não encontrei vswhere.exe. Execute CONFIGURAR-CPP.cmd para conferir o Visual Studio e o SDK do Windows.",
    )
    result = subprocess.run(
        [
            str(vswhere),
            "-latest",
            "-products",
            "*",
            "-requires",
            "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
            "-property",
            "installationPath",
            "-utf8",
        ],
        stdout=subprocess.PIPE,
        check=True,
    )
    location = result.stdout.decode("utf-8-sig").strip()
    if not location or not list(
        Path(location).glob("VC/Tools/MSVC/*/bin/Hostx64/x64/cl.exe")
    ):
        raise RuntimeError(
            "Falta o compilador MSVC x64. No Visual Studio Installer, adicione Desenvolvimento de jogos em C++."
        )
    try:
        with winreg.OpenKey(
            winreg.HKEY_LOCAL_MACHINE,
            r"SOFTWARE\Microsoft\Windows Kits\Installed Roots",
        ) as key:
            sdk = Path(winreg.QueryValueEx(key, "KitsRoot10")[0])
    except OSError as error:
        raise RuntimeError(
            "Instale o SDK do Windows pelo Visual Studio Installer."
        ) from error
    versions = [
        p.name
        for p in (sdk / "Include").glob("10.*")
        if (p / "um/Windows.h").is_file()
        and (sdk / "Lib" / p.name / "um/x64/kernel32.lib").is_file()
    ]
    if not versions:
        raise RuntimeError(
            "SDK incompleto. Verifique os cabeçalhos e bibliotecas do Windows x64."
        )
    return location, versions


def index_assets():
    models = {}
    for folder, name in [
        ("", "orla"),
        ("Mare", "mare"),
        ("Mare", "porto"),
        ("Sol", "sol"),
    ]:
        data = json.loads(
            (PROJECT / "Art" / folder / (name + ".json")).read_text(encoding="utf-8")
        )
        for model, info in data["meshes"].items():
            if model in models:
                raise RuntimeError("Malha duplicada: " + model)
            models[model] = info
    return models


def input_files():
    yield PROJECT / "VeroCity.uproject"
    for sub in ("Source", "Config", "Art", "Content/Python"):
        for path in sorted((PROJECT / sub).rglob("*")):
            if path.is_file() and "__pycache__" not in path.parts:
                yield path


def fingerprint(descriptor, files):
    h = hashlib.sha256(descriptor.read_bytes())
    for path in files:
        h.update(path.relative_to(PROJECT).as_posix().encode())
        h.update(hashlib.sha256(path.read_bytes()).digest())
    return h.hexdigest()


def validate(directory, models):
    base = directory / "Content/Orla"
    wanted = ["Orla.umap", "Audio/Motor.uasset"]
    for manifest in ["orla.json", "Sol/sol.json"]:
        specs = json.loads((PROJECT / "Art" / manifest).read_text(encoding="utf-8"))[
            "materials"
        ]
        wanted += [f"Surface/M_{name}.uasset" for name in specs]
    wanted += [f"Surface/M_L{i:02d}.uasset" for i in range(26)]
    for folder in [PROJECT / "Art", PROJECT / "Art/Mare"]:
        wanted += [f"Detail/{texture.stem}.uasset" for texture in folder.glob("*.png")]
    wanted += ["Mesh/" + model + ".uasset" for model in models]
    wanted += ["Mesh/Movimento" + id + ".uasset" for id in [""] + list("0123456")]
    for name in wanted:
        f = require(base / name, "Importação incompleta. Arquivo ausente.")
        if f.stat().st_size == 0:
            raise RuntimeError("Arquivo vazio: " + str(f))


def prepare(work, key, files, models, reuse):
    # Never touch Content/Orla in the supplied source tree or overwrite a partial import.
    work.mkdir(parents=True, exist_ok=True)
    for prior in sorted(work.glob(key[:12] + "-*"), reverse=True):
        done = prior / "import-ok.txt"
        if done.exists() and done.read_text().strip() == key:
            try:
                validate(prior, models)
            except RuntimeError:
                continue
            return prior, True
    if reuse:
        raise RuntimeError(
            "Não há uma importação completa para esta versão. Execute sem -ReuseContent."
        )
    stage = work / (key[:12] + "-" + STAMP)
    stage.mkdir()
    for f in files:
        dest = stage / f.relative_to(PROJECT)
        dest.parent.mkdir(exist_ok=True, parents=True)
        shutil.copy2(f, dest)
    return stage, False


def verify_import(stage, log, models):
    body = require(log, "Falta o log do Editor.").read_text(
        encoding="utf-8-sig", errors="replace"
    )
    if not any(
        line.rstrip().endswith(f"ORLA_IMPORT_OK {len(models)}")
        for line in body.splitlines()
    ):
        raise RuntimeError(f"O Editor não confirmou a criação da orla. Veja {log}")
    validate(stage, models)


def captures(stage):
    return set((stage / "Saved/Orla").glob("*/frames.csv"))


def fresh_capture(stage, previous):
    frames = captures(stage) - previous
    if len(frames) != 1:
        raise RuntimeError(
            "A medição precisa produzir exatamente um percurso novo completo."
        )
    return frames.pop().parent


def execute(args, logs):
    engine = args.ue.expanduser().resolve()
    base = engine / "Engine"
    version, descriptor = identify(engine)
    print("Unreal", version, "em", engine)
    (logs / "ambiente.txt").write_text(
        f"UE {version}\n{engine}\nModo {args.mode}\n", encoding="utf-8"
    )
    build = require(
        base / "Build/BatchFiles/Build.bat",
        "Faltam os arquivos de compilação da Unreal.",
    )
    editor = require(
        base / "Binaries/Win64/UnrealEditor.exe", "Falta UnrealEditor.exe."
    )
    editor_cmd = require(
        base / "Binaries/Win64/UnrealEditor-Cmd.exe", "Falta UnrealEditor-Cmd.exe."
    )
    if any(c in str(engine) + str(ROOT) for c in ("%", "!", "&", "^")):
        raise RuntimeError(
            "Use pastas sem caracteres especiais do CMD, por exemplo D:\\VeroCity."
        )
    location, versions = check_toolchain()
    print("MSVC:", location, "\nWindows SDK:", ", ".join(versions))
    with (logs / "ambiente.txt").open("a", encoding="utf-8") as fp:
        fp.write(f"MSVC {location}\nSDK {', '.join(versions)}\n")
    print(
        f"Espaço disponível no disco do projeto: {shutil.disk_usage(ROOT).free / (1024**3):.1f} GiB"
    )

    def run(title, command):
        print("\n>>", title, flush=True)
        with (logs / "etapas.log").open("a", encoding="utf-8") as stream:
            stream.write(title + "\n")
            job = subprocess.Popen(
                [str(v) for v in command],
                cwd=ROOT,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
            )
            for line in job.stdout:
                row = line.decode("utf-8", errors="replace").rstrip()
                print(row, flush=True)
                stream.write(row + "\n")
                stream.flush()
            rc = job.wait()
        if rc:
            raise RuntimeError(f"{title} falhou (código {rc}). Verifique {logs}")

    run(
        "Conferindo arte e catálogo",
        [sys.executable, "-X", "utf8", PROJECT / "Tests/check.py"],
    )
    models = index_assets()
    if args.mode == "probe":
        print(
            "Pré-requisitos encontrados. A compatibilidade do compilador será verificada pelo UnrealBuildTool."
        )
        return
    files = list(input_files())
    key = fingerprint(descriptor, files)
    stage, ready = prepare(ROOT / "build/UE59", key, files, models, args.reuse)
    project = stage / "VeroCity.uproject"
    (logs / "projeto.txt").write_text(str(project), encoding="utf-8")
    print("Projeto local:", project)
    # On reopening the editor users can modify the staged C++ files. UBT incremental
    # builds re-check timestamps even when the content import has already passed.
    if (
        not ready
        or args.mode == "editor"
        or not (stage / "Binaries/Win64/UnrealEditor-Vero.dll").exists()
    ):
        run(
            "Compilando o módulo C++ para o Editor",
            [
                build,
                "VeroCityEditor",
                "Win64",
                "Development",
                "-Project=" + str(project),
                "-WaitMutex",
                "-NoHotReloadFromIDE",
                "-MaxParallelActions=2",
            ],
        )
    if not ready:
        script = stage / "Content/Python/build_orla.py"
        log = logs / "Import.log"
        run(
            "Importando a cidade e preparando shaders",
            [
                editor_cmd,
                project,
                "-ExecutePythonScript=" + str(script),
                "-unattended",
                "-NoP4",
                "-nosplash",
                "-NoSound",
                "-stdout",
                "-FullStdOutLogOutput",
                "-abslog=" + str(log),
            ],
        )
        verify_import(stage, log, models)
        (stage / "import-ok.txt").write_text(key, encoding="ascii")
    validate(stage, models)
    if args.mode == "package":
        out = ROOT / "build" / ("Win64-" + args.configuration + "-" + STAMP)
        uat = require(base / "Build/BatchFiles/RunUAT.bat", "Falta RunUAT.bat.")
        run(
            "Empacotando para Windows",
            [
                uat,
                "BuildCookRun",
                "-project=" + str(project),
                "-NoP4",
                "-unattended",
                "-platform=Win64",
                "-clientconfig=" + args.configuration,
                "-build",
                "-cook",
                "-map=" + MAP,
                "-stage",
                "-pak",
                "-iostore",
                "-compressed",
                "-archive",
                "-archivedirectory=" + str(out),
                "-prereqs",
                "-utf8output",
            ],
        )
        target = out / "Windows"
        require(target / "VeroCity.exe", "O empacotador não gerou o jogo.")
        shutil.copy2(ROOT / "licenses/ART.txt", target / "CREDITOS.txt")
        shutil.copy2(PROJECT / "Tools/LEIA-ME.txt", target / "LEIA-ME.txt")
        archive = Path(
            shutil.make_archive(
                str(out / "VERO-CITY-UE59-Win64"),
                "zip",
                root_dir=out,
                base_dir="Windows",
            )
        )
        sha = hashlib.sha256()
        with archive.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                sha.update(chunk)
        (out / "SHA256SUMS.txt").write_text(
            sha.hexdigest() + "  " + archive.name + "\n", encoding="ascii"
        )
        print("Pacote local:", archive)
        return
    command = [editor, project, MAP, "-NoP4", "-abslog=" + str(logs / "Unreal.log")]
    if args.mode != "editor":
        command.extend(["-game", "-windowed", "-ResX=1920", "-ResY=1080", "-d3d12"])
    if args.mode == "capture":
        previous = captures(stage)
        command.extend(["-OrlaCapture", "-OrlaCaptureExit"])
        print("Não toque nos controles. O jogo sairá após gravar as oito cenas.")
    print("Abrindo a orla. Na primeira execução a compilação de shaders pode demorar.")
    run("Unreal Editor", command)
    if args.mode == "capture":
        folder = fresh_capture(stage, previous)
        run(
            "Relatório",
            [
                sys.executable,
                "-X",
                "utf8",
                PROJECT / "Tools/report.py",
                folder,
                "--save",
            ],
        )
        print("Capturas, intervalos e relatório:", folder)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--mode", choices=MODES, default="play")
    p.add_argument(
        "--ue", type=Path, default=Path(os.getenv("UE59_ROOT", str(DEFAULT_ENGINE)))
    )
    p.add_argument(
        "--configuration", choices=("Development", "Shipping"), default="Development"
    )
    p.add_argument("--reuse", action="store_true")
    args = p.parse_args()
    if sys.platform != "win32" or sys.maxsize < 2**32:
        p.error("Use um Python 3.11+ de 64 bits no Windows ou execute INICIAR-VERO.cmd.")
    logs = ROOT / "build/logs" / STAMP
    logs.mkdir(parents=True, exist_ok=False)
    print("Registros locais:", logs)
    try:
        execute(args, logs)
    except Exception as error:
        (logs / "erro.txt").write_text(str(error) + "\n", encoding="utf-8")
        print("\nERRO:", error, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
