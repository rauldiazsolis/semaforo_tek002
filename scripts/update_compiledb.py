import atexit
import os
import subprocess
import sys

globals()["Import"]("env")
pio_env = globals()["env"]

if (
    "compiledb" not in sys.argv
    and "clean" not in sys.argv
    and os.environ.get("PIO_SKIP_COMPILEDB") != "1"
    and not pio_env.IsCleanTarget()
):
    pioenv = pio_env["PIOENV"]

    def _update_compiledb():
        child_env = os.environ.copy()
        child_env["PIO_SKIP_COMPILEDB"] = "1"
        subprocess.run(
            [
                sys.executable,
                "-m",
                "platformio",
                "run",
                "-t",
                "compiledb",
                "-e",
                pioenv,
            ],
            env=child_env,
            check=False,
        )

    atexit.register(_update_compiledb)
