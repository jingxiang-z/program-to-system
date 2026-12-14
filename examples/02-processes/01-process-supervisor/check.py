"""Check lifecycle results and pipe behavior; bound hangs with a timeout."""

import re
import signal
import subprocess


observation = subprocess.run(["./build/process"], input=b"\n", stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, timeout=10)
assert observation.returncode == 0, observation
assert re.search(rb"pid=\d+ parent=\d+\n", observation.stdout), observation
assert b"value=42 address=" in observation.stdout, observation
assert observation.stdout.endswith(b"value is still 42\n"), observation

starter = subprocess.run(["./build/start", "/bin/sh", "-c",
                          'printf "exec pid=%s\\n" "$$"; exit 7'],
                         stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=10)
child = re.search(rb"child pid=(\d+) value=11\n", starter.stderr)
assert child and starter.returncode == 7, starter
assert starter.stdout == b"exec pid=" + child[1] + b"\n", starter
assert b"parent value=10\n" in starter.stderr, starter
assert starter.stderr.endswith(b"child pid=" + child[1] + b" exit=7\n"), starter

for command, code, report in [
    (["/bin/echo", "hello"], 0, b" exit=0\n"),
    (["/bin/sh", "-c", "kill -TERM $$"], 143, b" signal=15\n"),
    (["/this-path-does-not-exist/worker"], 127, b" exit=127\n"),
]:
    starter = subprocess.run(["./build/start", *command], stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, timeout=10)
    assert starter.returncode == code and starter.stderr.endswith(report), starter


def run(*command, **kwargs):
    return subprocess.run(
        ["./build/launcher", *command], stderr=subprocess.PIPE, timeout=10, **kwargs
    )


result = run("/bin/sh", "-c", 'printf "worker pid=%s\\n" "$$"; exit 7',
             stdout=subprocess.PIPE)
pid = re.fullmatch(rb"worker pid=(\d+)\n", result.stdout)
assert pid and result.returncode == 7, result
assert result.stderr == b"child pid=" + pid[1] + b" exit=7\n", result

for code in (0, 3, 127):
    result = run("/bin/sh", "-c", f"exit {code}", stdout=subprocess.PIPE)
    assert result.returncode == code, result
    assert result.stderr.endswith(f" exit={code}\n".encode()), result

result = run("/bin/sh", "-c", "kill -TERM $$", stdout=subprocess.PIPE)
assert result.returncode == 143 and result.stderr.endswith(b" signal=15\n"), result

result = run("/this-path-does-not-exist/worker", stdout=subprocess.PIPE)
assert result.returncode == 127 and b"execvp:" in result.stderr, result

# Waiting before reading would block once output exceeds pipe capacity.
result = run("/usr/bin/head", "-c", "1048576", "/dev/zero", stdout=subprocess.PIPE)
assert result.returncode == 0 and result.stdout == bytes(1048576), result.returncode

# A failed output sink must not bypass collection of the child's status.
with open("/dev/full", "wb") as sink:
    result = run("/bin/echo", "hello", stdout=sink)
assert result.returncode == 1 and b"write:" in result.stderr, result
assert result.stderr.endswith(b" exit=0\n"), result

process = subprocess.Popen(["./build/launcher", "/bin/echo", "hello"],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
process.stdout.close()
assert process.wait(timeout=10) == 1
assert process.stderr.read().endswith(b" exit=0\n")
process.stderr.close()

for arguments, name, number in [
    ([], "SIGTERM", signal.SIGTERM),
    (["kill"], "SIGKILL", signal.SIGKILL),
]:
    stopped = subprocess.run(["./build/stop", *arguments], stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, timeout=10)
    assert stopped.returncode == 0 and not stopped.stderr, stopped
    lines = stopped.stdout.splitlines()
    target = re.fullmatch(rb"parent sends " + name.encode() + rb" to child pid=(\d+)",
                          lines[0])
    assert target, stopped
    assert lines[1:] == [b"child pid=" + target[1] + f" signal={number}".encode(),
                         b"child reaped"], stopped

invalid = subprocess.run(["./build/stop", "invalid"], stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, timeout=10)
assert invalid.returncode == 2 and b"usage:" in invalid.stderr, invalid

print("process, start, launcher, and stop checks passed")
