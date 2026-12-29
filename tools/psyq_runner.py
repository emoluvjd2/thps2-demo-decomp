#!/usr/bin/env python3
"""Select and invoke the host runner used for Psy-Q Windows executables.

The checked-out ``toolchain/wibo`` binary is the fast default when it is
available and executable.  ``PSYQ_RUNNER`` (or a caller-provided CLI value)
can explicitly select another shell-style command, while ``WINE``/``wine``
remains the portable fallback.
"""

from __future__ import annotations

import os
import shlex
import signal
import subprocess
import tempfile
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Mapping, Sequence


SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_DIR = SCRIPT_DIR.parent
DEFAULT_WIBO = PROJECT_DIR / "toolchain" / "wibo"

# ASPSX loops forever printing the same error when it is given input it cannot
# parse (LF-only line endings, for example), so every Psy-Q tool run is bounded
# in time and in captured output.  Both limits can be raised from the
# environment for unusually large inputs.
DEFAULT_TOOL_TIMEOUT = float(os.environ.get("PSYQ_TOOL_TIMEOUT", "600"))
DEFAULT_TOOL_OUTPUT_LIMIT = int(os.environ.get("PSYQ_TOOL_OUTPUT_LIMIT", str(16 * 1024 * 1024)))
_POLL_SECONDS = 0.05


def _decode_lines(data: bytes) -> str:
    """Decode tool output as UTF-8 with CRLF and CR line endings read as LF."""
    return data.decode("utf-8", errors="replace").replace("\r\n", "\n").replace("\r", "\n")


@dataclass(frozen=True)
class BoundedResult:
    """Outcome of one bounded tool run.

    ``returncode`` is None when the run failed its bounds, either because it
    ran past the timeout (``timed_out``) or because its combined output grew
    past the limit (``output_limited``, also set when a process that already
    exited wrote more than the limit).  ``stdout``/``stderr`` hold at most the
    limit.
    """

    returncode: int | None
    stdout: bytes
    stderr: bytes
    timed_out: bool = False
    output_limited: bool = False

    @property
    def killed(self) -> bool:
        return self.timed_out or self.output_limited

    def stdout_text(self) -> str:
        """Decoded stdout with CRLF and CR line endings read as LF."""
        return _decode_lines(self.stdout)

    def stderr_text(self) -> str:
        """Decoded stderr with CRLF and CR line endings read as LF."""
        return _decode_lines(self.stderr)

    def text(self) -> str:
        """Decoded stdout followed by stderr."""
        return self.stdout_text() + self.stderr_text()

    def describe_kill(self) -> str:
        if self.timed_out:
            return "killed after exceeding the tool timeout"
        if self.output_limited:
            return "stopped after exceeding the tool output limit"
        return ""


def run_bounded(
    command: Sequence[str],
    *,
    timeout: float | None = None,
    output_limit: int | None = None,
    env: Mapping[str, str] | None = None,
) -> BoundedResult:
    """Run a Psy-Q tool with a wall-clock timeout and a cap on captured output.

    Output is written to temporary files rather than pipes, so a tool that
    floods its console cannot exhaust memory; the process group is killed as
    soon as the files together exceed ``output_limit`` bytes or the run
    exceeds ``timeout`` seconds.  The tool runs in its own session so a runner
    wrapper's children are killed with it.  Standard input is closed.
    """
    limit_seconds = DEFAULT_TOOL_TIMEOUT if timeout is None else timeout
    limit_bytes = DEFAULT_TOOL_OUTPUT_LIMIT if output_limit is None else output_limit
    with tempfile.TemporaryFile() as out, tempfile.TemporaryFile() as err:
        process = subprocess.Popen(
            list(command),
            stdin=subprocess.DEVNULL,
            stdout=out,
            stderr=err,
            env=None if env is None else dict(env),
            start_new_session=True,
        )
        deadline = time.monotonic() + limit_seconds
        timed_out = False
        output_limited = False
        while True:
            returncode = process.poll()
            if returncode is not None:
                break
            if os.fstat(out.fileno()).st_size + os.fstat(err.fileno()).st_size > limit_bytes:
                output_limited = True
            elif time.monotonic() > deadline:
                timed_out = True
            if timed_out or output_limited:
                try:
                    os.killpg(process.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
                process.wait()
                returncode = None
                break
            time.sleep(_POLL_SECONDS)
        if (
            returncode is not None
            and os.fstat(out.fileno()).st_size + os.fstat(err.fileno()).st_size > limit_bytes
        ):
            output_limited = True
            returncode = None
        out.seek(0)
        err.seek(0)
        stdout = out.read(limit_bytes)
        stderr = err.read(limit_bytes)
    return BoundedResult(returncode, stdout, stderr, timed_out, output_limited)


class RunnerConfigurationError(ValueError):
    """A configured Psy-Q runner command is empty or malformed."""


@dataclass(frozen=True)
class PsyqRunner:
    """Resolved host command used to launch one Psy-Q executable."""

    command: tuple[str, ...]
    source: str

    def argv(
        self,
        executable: str | os.PathLike[str],
        *arguments: str | os.PathLike[str],
    ) -> list[str]:
        """Return subprocess argv without rewriting Psy-Q path arguments."""
        return [
            *self.command,
            os.fspath(executable),
            *(os.fspath(argument) for argument in arguments),
        ]


def _split_command(command: str, source: str) -> tuple[str, ...]:
    try:
        parts = tuple(shlex.split(command))
    except ValueError as exc:
        raise RunnerConfigurationError(
            f"invalid Psy-Q runner command from {source}: {exc}"
        ) from exc
    if not parts:
        raise RunnerConfigurationError(
            f"Psy-Q runner command from {source} must not be empty"
        )
    return parts


def select_psyq_runner(
    explicit_command: str | None = None,
    *,
    environ: Mapping[str, str] | None = None,
    wibo_path: Path = DEFAULT_WIBO,
) -> PsyqRunner:
    """Resolve the runner using CLI, environment, wibo, then Wine precedence.

    ``explicit_command`` represents a CLI override.  The special value
    ``auto`` resumes normal environment/default selection, which is useful in
    wrapper scripts that always pass a runner option.
    """
    env = os.environ if environ is None else environ

    if explicit_command is not None and explicit_command.strip().lower() != "auto":
        return PsyqRunner(
            _split_command(explicit_command, "the command line"),
            "command line",
        )

    environment_command = env.get("PSYQ_RUNNER")
    if environment_command and environment_command.strip().lower() != "auto":
        return PsyqRunner(
            _split_command(environment_command, "PSYQ_RUNNER"),
            "PSYQ_RUNNER",
        )

    candidate = wibo_path.expanduser().resolve()
    if candidate.is_file() and os.access(candidate, os.X_OK):
        return PsyqRunner((str(candidate),), "executable toolchain/wibo")

    wine_command = env.get("WINE") or "wine"
    return PsyqRunner(_split_command(wine_command, "WINE"), "Wine fallback")
