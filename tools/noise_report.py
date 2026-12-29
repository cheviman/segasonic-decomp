"""
Name:        noise_report.py
Description: runs the shared core's noise_report.py (tools/core) for this game: what the C still has of the CPU and of the ROM's places, against tools/noise_baseline.txt;
             then this game's check_data.py (data without a comment, members nothing reads, results and parameters nobody uses)
             and check_names.py (numbers that should be a name, and what still reads as machine code)
Version:     0.3.0
Created:     25-10-2026
Modified:    28-12-2026
Author:      Sebastian Toyos

The script is the core's (arcade-decomp, which tools/core holds); tools/game_profile.py tells it about this game.
Its usage is the core's.
"""
import runpy
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
sys.path[:0] = [str(TOOLS / "core"), str(TOOLS)]
import check_data  # noqa: E402
import check_names  # noqa: E402

failed = 0
try:
    runpy.run_path(str(TOOLS / "core" / "noise_report.py"), run_name="__main__")
except SystemExit as end:
    failed = end.code or 0
print()
source = sys.argv[sys.argv.index("--src") + 1:][:1] if "--src" in sys.argv else []
sys.argv = ["check_data.py"] + (["--src", *source] if source else [])
failed = check_data.main() or failed
print()
sys.argv = ["check_names.py"] + (["--src", *source] if source else [])
sys.exit(check_names.main() or failed)
