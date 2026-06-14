from __future__ import annotations

import json
import subprocess
import tempfile
from pathlib import Path
from typing import Optional

from pydantic import Field

from checker.plugins import PluginABC, PluginOutput
from checker.exceptions import PluginExecutionFailed
from checker.utils import print_info


class MakeTestPlugin(PluginABC):
    """Plugin that runs `make test` for a task."""

    name = "make_test"

    class Args(PluginABC.Args):
        task_dir: str
        timeout: int = 180
        build_cmd: list[str] = Field(default_factory=lambda: [])
        test_cmd: list[str] = Field(default_factory=lambda: ["make", "test"])
        env: dict[str, str] = Field(default_factory=dict)
        working_dir: str | None = None
        partial_score: bool = False

    def _run(self, args: Args, *, verbose: bool = False) -> PluginOutput:
        task_dir = Path(args.task_dir)
        working_dir = Path(args.working_dir) if args.working_dir else task_dir

        print_info(f"[make_test DEBUG] plugin file: {__file__}", color="pink")
        print_info(f"[make_test DEBUG] partial_score arg = {args.partial_score!r}", color="pink")
        print_info(f"[make_test DEBUG] task_dir={task_dir} working_dir={working_dir}", color="pink")
        print_info(f"[make_test DEBUG] test_cmd={args.test_cmd}", color="pink")

        if not task_dir.exists():
            raise PluginExecutionFailed(f"Task directory does not exist: {task_dir}")

        import os
        env = os.environ.copy()
        env.update(args.env)
        env["CLICOLOR_FORCE"] = "1"

        score_path: str | None = None
        if args.partial_score:
            fd, score_path = tempfile.mkstemp(prefix="ej_score_", suffix=".json")
            os.close(fd)
            env["EJ_PARTIAL_SCORE"] = "1"
            env["EJ_SCORE_FILE"] = score_path
            print_info(
                f"[make_test DEBUG] partial scoring ON: EJ_SCORE_FILE={score_path}", color="pink"
            )
        else:
            print_info("[make_test DEBUG] partial scoring OFF (binary 0/1)", color="pink")
        if args.build_cmd:
            print_info(f"Building: {' '.join(args.build_cmd)}", color="orange")
            try:
                result = subprocess.run(
                    args.build_cmd,
                    cwd=working_dir,
                    timeout=args.timeout,
                    capture_output=True,
                    text=True,
                    env=env,
                )
                if verbose and result.stdout:
                    print_info(result.stdout)
                if result.returncode != 0:
                    output = result.stdout + result.stderr
                    print_info(output, color="red")
                    raise PluginExecutionFailed(f"Build failed with code {result.returncode}")
                print_info("Build OK", color="green")
            except subprocess.TimeoutExpired:
                raise PluginExecutionFailed(f"Build timed out after {args.timeout}s")

        print_info(f"Testing: {' '.join(args.test_cmd)}", color="orange")
        try:
            result = subprocess.run(
                args.test_cmd,
                cwd=working_dir,
                timeout=args.timeout,
                capture_output=True,
                text=True,
                env=env,
            )

            if result.stdout:
                print_info(result.stdout)

            print_info(
                f"[make_test DEBUG] test_cmd returncode={result.returncode}", color="pink"
            )

            if result.returncode != 0:
                if result.stderr:
                    print_info(result.stderr, color="red")
                raise PluginExecutionFailed(
                    f"Tests failed with code {result.returncode}",
                )

            if args.partial_score:
                return self._read_partial_score(score_path)

            print_info("Tests OK", color="green")

            return PluginOutput(
                output="All tests passed",
                percentage=1.0,
            )
        except subprocess.TimeoutExpired:
            raise PluginExecutionFailed(f"Tests timed out after {args.timeout}s")
        finally:
            if score_path is not None:
                try:
                    os.remove(score_path)
                except FileNotFoundError:
                    pass

    @staticmethod
    def _read_partial_score(score_path: str | None) -> PluginOutput:
        if not score_path:
            raise PluginExecutionFailed("Partial scoring enabled but no score file path")
        import os
        print_info(
            f"[make_test DEBUG] reading score file {score_path} "
            f"(exists={os.path.exists(score_path)})",
            color="pink",
        )
        try:
            with open(score_path, "r") as f:
                raw = f.read()
            print_info(f"[make_test DEBUG] score file content: {raw!r}", color="pink")
            data = json.loads(raw)
            score = float(data["score"])
            passed = data.get("passed")
            total = data.get("total")
        except (OSError, ValueError, KeyError, TypeError) as e:
            raise PluginExecutionFailed(f"Unable to read partial score file: {e}")

        if score <= 0:
            raise PluginExecutionFailed(f"Invalid partial score: {score}")

        print_info(f"Partial score: {passed}/{total} = {score:.2f}", color="green")

        return PluginOutput(
            output=f"Passed {passed}/{total} tests (score {score:.2f})",
            percentage=score,
        )
