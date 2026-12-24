"""Exercise the built CLI as a standalone process."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

NEB = Path(sys.argv.pop(1)).resolve()


class CliTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)

    def neb(self, *args, status=0, cwd=None):
        env = os.environ.copy()
        env.pop("BYEOL_HOME", None)
        result = subprocess.run([str(NEB), *args], cwd=cwd or self.root, env=env,
                                capture_output=True, encoding="utf-8", timeout=10)
        self.assertEqual(result.returncode, status, result.stdout + result.stderr)
        return result

    def test_help_and_version_without_launcher(self):
        self.assertIn("Usage: neb", self.neb("--help").stdout)
        self.assertRegex(self.neb("--version").stdout, r"^neb \d+\.\d+\.\d+\n$")
        self.assertIn("success := true", self.neb("--version", "--format", "stela").stdout)

    def test_error_streams(self):
        bad = self.neb("unknown", status=2)
        self.assertEqual(bad.stdout, "")
        self.assertIn("UNEXPECTED_ARG", bad.stderr)
        doc = self.neb("unknown", "--format", "stela", status=2)
        self.assertEqual(doc.stderr, "")
        self.assertTrue(doc.stdout.startswith("schemaVer := 1\n"))
        self.assertIn("success := false", doc.stdout)
        self.assertIn('code := "UNEXPECTED_ARG"', doc.stdout)

    def manifest(self, directory, body):
        directory.mkdir(parents=True, exist_ok=True)
        (directory / "manifest.stela").write_text(body, encoding="utf-8")

    def test_project_manifest(self):
        app = self.root / "my app"
        self.manifest(app, 'name := "demo"\nver := 0.1.0\npodDir := "./vendor"\n')
        self.assertEqual(self.neb("list", "--project", str(app)).stdout, "demo 0.1.0\n")
        self.assertIn("NO_PROJECT", self.neb("list", status=1).stderr)

    def test_nearest_project(self):
        app = self.root / "app"
        self.manifest(self.root, 'name := "workspace"\nver := 0.1.0\n')
        self.manifest(app, 'name := "demo"\nver := 0.1.0\n')
        (app / "src").mkdir()
        (app / "src/main.byeol").write_text("")
        self.assertIn("demo", self.neb("list", cwd=app / "src").stdout)
        self.assertIn("workspace", self.neb("list", "--project", "..", cwd=app).stdout)
        # neither a wrong name nor a broken project falls back to the project above.
        for bad in ["src", "missing", "src/main.byeol"]:
            self.assertIn("NO_PROJECT", self.neb("list", "--project", bad, status=1, cwd=app).stderr)
        (app / "src/manifest.stela").mkdir()
        self.assertIn("NO_PROJECT", self.neb("list", status=1, cwd=app / "src").stderr)

    def test_bad_options(self):
        self.assertIn("--project needs a folder", self.neb("list", "--project", "", status=2).stderr)
        self.assertIn("doesn't take --dry-run", self.neb("list", "--dry-run", status=2).stderr)
        self.assertIn("missing argument", self.neb("install", "--source", "--dry-run", status=2).stderr)

    def test_reports_every_bad_option(self):
        errors = self.neb("list", "--unknown", "--dry-run", status=2).stderr
        self.assertIn("UNEXPECTED_ARG: unexpected argument: --unknown\n", errors)
        self.assertIn("UNUSED_OPTION: `list` doesn't take --dry-run\n", errors)

    def test_invalid_manifest(self):
        for item in ['ver := "1.0.0"', 'ver := 1.0.0\npodDir := "../elsewhere"']:
            self.manifest(self.root, 'name := "demo"\n' + item + '\n')
            self.assertIn("INVALID_MANIFEST", self.neb("list", status=1).stderr)

    def test_exact_imports(self):
        app = 'name := "demo"\nver := 0.1.0\ndef imports\n    hello := '
        self.manifest(self.root, app + '1.2.3\n')
        self.assertIn("hello 1.2.3", self.neb("list").stdout)
        for bad in ['"^1.2.3"', '1.0.0.1']:
            self.manifest(self.root, app + bad + '\n')
            self.assertIn("INVALID_MANIFEST", self.neb("list", status=1).stderr)

    def sample(self, version="1.0.0", name="hello", extra="", pod_dir=".pods"):
        self.app = self.root / "app"
        self.source = self.root / "local pod"
        self.manifest(self.app, f'name := "demo"\nver := 0.1.0\npodDir := "{pod_dir}"\n'
                                'def imports\n    hello := 1.0.0\n')
        self.manifest(self.source, f'name := "{name}"\nver := {version}\nauthor := "example"\n'
                                   'def entrypoints\n    def byeol\n        path := "./src"\n' + extra)
        (self.source / "src").mkdir(exist_ok=True)
        (self.source / "src/hello.byeol").write_text("pod hello\n", encoding="utf-8")
        self.install = ["install", "--project", str(self.app), "--source", str(self.source)]

    def test_source_must_match(self):
        self.sample()
        self.assertIn("hello 1.0.0", self.neb(*self.install, "--dry-run").stdout)
        for args, error in [({"version": "2.0.0"}, "VERSION_MISMATCH"),
                            ({"name": "other"}, "NAME_MISMATCH"),
                            ({"extra": "def imports\n    child := 1.0.0\n"}, "INDIRECT_IMPORT")]:
            self.sample(**args)
            self.assertIn(error, self.neb(*self.install, "--dry-run", status=1).stderr)
        self.assertFalse((self.app / ".pods").exists())

    def test_preview_checks_source_and_preserves_project(self):
        self.sample()
        self.assertIn("would install", self.neb(*self.install, "--dry-run").stdout)
        self.assertFalse((self.app / ".pods").exists())
        (self.source / "src/hello.byeol").unlink()
        self.assertIn("INVALID_ENTRY", self.neb(*self.install, "--dry-run", status=1).stderr)
        self.assertFalse((self.app / ".pods").exists())

    def test_existing_target_is_not_replaced(self):
        self.sample()
        target = self.app / ".pods/hello"
        self.manifest(target, 'name := "other"\nver := 0.1.0\n')
        self.assertIn("TARGET_OCCUPIED", self.neb(*self.install, "--dry-run", status=1).stderr)
        self.assertIn("other", (target / "manifest.stela").read_text())

    def test_stela_plan(self):
        self.sample()
        result = self.neb(*self.install, "--dry-run", "--format", "stela")
        self.assertEqual(result.stderr, "")
        self.assertIn("changed := true", result.stdout)
        self.assertIn('def pod\n    name := "hello"\n    ver := 1.0.0\n', result.stdout)
        self.assertFalse((self.app / ".pods").exists())

    def test_installs_only_manifest_and_entrypoint(self):
        self.sample(pod_dir="./vendor")
        (self.source / "private.txt").write_text("unrelated")
        before = (self.app / "manifest.stela").read_bytes()
        self.assertIn("installed hello 1.0.0", self.neb(*self.install).stdout)
        target = self.app / "vendor/hello"
        for item in ["manifest.stela", "src/hello.byeol"]:
            self.assertEqual((self.source / item).read_bytes(), (target / item).read_bytes())
        self.assertFalse((target / "private.txt").exists())
        self.assertEqual(before, (self.app / "manifest.stela").read_bytes())

    def test_second_install_is_a_noop(self):
        self.sample()
        self.neb(*self.install)
        target = self.app / ".pods/hello/src/hello.byeol"
        stamp = target.stat().st_mtime_ns
        self.assertIn("changed := false", self.neb(*self.install, "--format", "stela").stdout)
        self.assertEqual(target.stat().st_mtime_ns, stamp)
        self.assertFalse((self.app / ".pods/.tmp-hello").exists())

    def test_preserves_another_installation_in_progress(self):
        self.sample()
        stage = self.app / ".pods/.tmp-hello"
        stage.mkdir(parents=True)
        marker = stage / "marker"
        marker.write_text("busy")
        self.assertIn("INSTALL_BUSY", self.neb(*self.install, status=1).stderr)
        self.assertEqual(marker.read_text(), "busy")
        self.assertFalse((self.app / ".pods/hello").exists())

    @unittest.skipIf(os.name == "nt", "requires permission to create symlinks")
    def test_install_refuses_symlinks(self):
        self.sample()
        link = self.source / "src/other.byeol"
        link.symlink_to(self.app / "manifest.stela")
        self.assertIn("INVALID_ENTRY", self.neb(*self.install, status=1).stderr)
        link.unlink()
        (self.app / ".pods").symlink_to(self.root, target_is_directory=True)
        self.assertIn("TARGET_IS_LINK", self.neb(*self.install, status=1).stderr)
        self.assertFalse((self.root / "hello").exists())


if __name__ == "__main__":
    unittest.main()
