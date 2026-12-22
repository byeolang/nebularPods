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

    def neb(self, *args, status=0):
        env = os.environ.copy()
        env.pop("BYEOL_HOME", None)
        result = subprocess.run([str(NEB), *args], cwd=self.root, env=env,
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
        self.assertIn("INVALID_ARGUMENT", bad.stderr)
        doc = self.neb("unknown", "--format", "stela", status=2)
        self.assertEqual(doc.stderr, "")
        self.assertTrue(doc.stdout.startswith("schemaVer := 1\n"))
        self.assertIn("success := false", doc.stdout)
        self.assertIn('code := "INVALID_ARGUMENT"', doc.stdout)

    def manifest(self, directory, body):
        directory.mkdir(parents=True, exist_ok=True)
        (directory / "manifest.stela").write_text(body, encoding="utf-8")

    def test_project_manifest(self):
        app = self.root / "my app"
        self.manifest(app, 'name := "demo"\nver := 0.1.0\npodDir := "./vendor"\n')
        self.assertEqual(self.neb("list", "--project", str(app)).stdout, "demo 0.1.0\n")
        self.assertIn("NO_PROJECT", self.neb("list", status=1).stderr)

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


if __name__ == "__main__":
    unittest.main()
