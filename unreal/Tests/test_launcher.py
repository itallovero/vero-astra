"""Exercise file handling and failure paths in a temporary directory. No UE simulation."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
import win64 as launcher


class LocalBuild(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="Orla Windows ")
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.description = self.root / "Engine/Build/Build.version"
        self.description.parent.mkdir(parents=True)
        self.version(5, 9, 1)

    def version(self, major, minor, patch):
        self.description.write_text(
            json.dumps(
                dict(MajorVersion=major, MinorVersion=minor, PatchVersion=patch)
            ),
            encoding="utf-8-sig",
        )

    def test_version(self):
        self.assertEqual(launcher.identify(self.root), ("5.9.1", self.description))
        self.assertEqual(str(launcher.DEFAULT_ENGINE), r"D:\epicgames\UE_5.9")
        for major, minor in ((5, 5), (5, 8), (6, 0)):
            self.version(major, minor, 2)
            with self.assertRaisesRegex(RuntimeError, "5.9.x"):
                launcher.identify(self.root)
        self.description.unlink()
        with self.assertRaisesRegex(RuntimeError, "Build.version"):
            launcher.identify(self.root)

    def test_stage_files(self):
        files = list(launcher.input_files())
        self.assertEqual(len([f for f in files if f.suffix == ".fbx"]), 40)
        self.assertIn(launcher.PROJECT / "Content/Python/build_orla.py", files)
        self.assertFalse(
            any("Saved" in f.parts or "Binaries" in f.parts for f in files)
        )
        work = self.root / "work"
        key = launcher.fingerprint(self.description, files)
        models = launcher.index_assets()
        previous = work / (key[:12] + "-incomplete")
        previous.mkdir(parents=True)
        marker = previous / "import-ok.txt"
        marker.write_text(key)
        with self.assertRaises(RuntimeError):
            launcher.prepare(work, key, files, models, True)
        stage, ready = launcher.prepare(work, key, files, models, False)
        self.assertFalse(ready)
        self.assertNotEqual(previous, stage)
        self.assertEqual(marker.read_text(), key)
        self.assertTrue(
            all((stage / f.relative_to(launcher.PROJECT)).is_file() for f in files)
        )
        log = self.root / "test.log"
        log.write_text("LogPython: ORLA_IMPORT_OK 39\n")
        with self.assertRaisesRegex(RuntimeError, "Editor"):
            launcher.verify_import(stage, log, models)
        log.write_text("LogPython: ORLA_IMPORT_OK 40\n")
        with self.assertRaisesRegex(RuntimeError, "Orla.umap"):
            launcher.verify_import(stage, log, models)
        self.version(5, 9, 2)
        self.assertNotEqual(key, launcher.fingerprint(self.description, files))

    def test_stale_capture(self):
        saved = self.root / "Saved/Orla"

        def make(name):
            folder = saved / name
            folder.mkdir(parents=True)
            (folder / "frames.csv").touch()
            return folder

        make("prior")
        old = launcher.captures(self.root)
        with self.assertRaises(RuntimeError):
            launcher.fresh_capture(self.root, old)
        self.assertEqual(make("new"), launcher.fresh_capture(self.root, old))
        make("another")
        with self.assertRaises(RuntimeError):
            launcher.fresh_capture(self.root, old)

    @unittest.skipUnless(os.name == "nt", "cmd needs Windows")
    def test_cmd_rejects_missing_editor(self):
        command = os.environ["COMSPEC"]
        for name in (
            "VERIFICAR-PC",
            "INICIAR-VERO",
            "GERAR-PACOTE",
            "MEDIR-DESEMPENHO",
            "ABRIR-EDITOR",
        ):
            output = subprocess.run(
                [command, "/d", "/c", name + ".cmd"],
                cwd=launcher.ROOT,
                env=dict(os.environ, UE59_ROOT=str(self.root / "Missing Engine")),
                input=b"\r\n",
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                timeout=15,
            )
            self.assertEqual(output.returncode, 1, output.stdout)
            self.assertIn(b"Missing Engine", output.stdout)
            self.assertIn(b"UE59_ROOT", output.stdout)

    def install_fixture(self):
        # Files for testing the Windows preflight only. No engine code is run.
        self.checkout = self.root / "Projeto de teste"
        self.checkout.mkdir()
        shutil.copy2(launcher.ROOT / "INICIAR-VERO.cmd", self.checkout)
        for f in launcher.input_files():
            dest = self.checkout / f.relative_to(launcher.ROOT)
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(f, dest)
        for folder in ["unreal/Tests", "unreal/Tools"]:
            shutil.copytree(launcher.ROOT / folder, self.checkout / folder)
        for path in ["src/vehicles.hpp", "docs/v3/ARTE.sha256"]:
            (self.checkout / path).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(launcher.ROOT / path, self.checkout / path)
        base = self.root / "Engine"
        for rel in (
            "Binaries/Win64/UnrealEditor.exe",
            "Binaries/Win64/UnrealEditor-Cmd.exe",
            "Plugins/Experimental/PythonScriptPlugin/PythonScriptPlugin.uplugin",
        ):
            f = base / rel
            f.parent.mkdir(parents=True, exist_ok=True)
            f.touch()
        build = base / "Build/BatchFiles/Build.bat"
        build.parent.mkdir(parents=True)
        build.write_text(
            "@echo off\necho TEST_UBT_STOP %1 %2 %3\nexit /b 27\n", encoding="ascii"
        )
        self.assertFalse(
            (base / "Binaries/ThirdParty/Python3/Win64/python.exe").exists()
        )

    def launch(self, mode, code=0, python="", extra=()):
        run = subprocess.run(
            [
                os.environ["COMSPEC"],
                "/d",
                "/c",
                "INICIAR-VERO.cmd",
                mode,
                "batch",
                *extra,
            ],
            cwd=self.checkout,
            env=dict(os.environ, UE59_ROOT=str(self.root), VERO_PYTHON=python),
            capture_output=True,
            timeout=90,
        )
        result = (run.stdout + run.stderr).decode("utf-8", "replace")
        print(result, flush=True)
        if os.getenv("GITHUB_ACTIONS"):
            print(
                ("::error::" if run.returncode != code else "::notice::")
                + result.replace("%", "%25")
                .replace("\r", "%0D")
                .replace("\n", "%0A")[:2800]
            )
        self.assertEqual(run.returncode, code, result)
        return result

    @unittest.skipUnless(os.name == "nt", "cmd needs Windows")
    def test_no_python_exe(self):
        self.install_fixture()
        output = self.launch("diagnostico")
        self.assertIn("Modo nativo do Windows", output)
        self.assertIn("OK: 40 FBX", output)
        self.assertIn("PythonScriptPlugin.uplugin", output)
        self.version(5, 8, 0)
        self.assertIn("5.8.0", self.launch("diagnostico", 1))
        self.version(5, 9, 1)
        plugin = next(self.root.rglob("PythonScriptPlugin.uplugin"))
        plugin.unlink()
        self.assertIn(
            "Nao encontrei PythonScriptPlugin.uplugin", self.launch("diagnostico", 1)
        )
        plugin.touch()
        self.assertIn(
            "Nao ha importacao completa",
            self.launch("editor", 1, extra=("Development", "reuse")),
        )
        output = self.launch("play", 1)
        self.assertIn("TEST_UBT_STOP VeroCityEditor Win64 Development", output)
        projects = list((self.checkout / "build/UE59").glob("*-*-*/VeroCity.uproject"))
        self.assertTrue(projects)
        stage = max(projects, key=lambda f: f.stat().st_ctime).parent
        self.assertTrue((stage / "Content/Python/build_orla.py").is_file())
        self.assertEqual(len(list((stage / "Art").rglob("*.fbx"))), 40)
        self.assertFalse((stage / "import-ok.txt").exists())

    @unittest.skipUnless(os.name == "nt", "cmd needs Windows")
    def test_explicit_interpreter(self):
        self.install_fixture()
        output = self.launch("diagnostico", python=sys.executable)
        self.assertIn("Python auxiliar:", output)
        self.assertIn("Unreal 5.9.1", output)


if __name__ == "__main__":
    unittest.main(verbosity=2)
