#!/usr/bin/env python3
"""Prints the clangd diagnostics of C++ files, as an editor shows them.

The build does not report everything that clangd does.
For example, `MissingIncludes: Strict` in `.clangd` is checked only by clangd.
This script runs the clangd on PATH over the Language Server Protocol, so it uses `.clangd` and
`build/compile_commands.json` exactly as an editor does.

Usage:
    tools/clangd-diagnostics.py [file ...]

Without files, it checks every C++ file that git tracks.
It exits with 1 when there is a diagnostic.
"""

import json
import os
import queue
import subprocess
import sys
import threading
import time
from urllib.parse import unquote, urlparse

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# clangd sends no message to say that it is done with a file.
# After every file has diagnostics, the script waits until clangd is quiet for this long.
QUIET_SECONDS = 5
TIMEOUT_SECONDS = 600


def tracked_files():
    output = subprocess.run(["git", "ls-files", "*.cpp", "*.h"], cwd=ROOT, check=True, capture_output=True, text=True)
    return output.stdout.split()


def send(stream, message):
    body = json.dumps(message).encode()
    stream.write(b"Content-Length: %d\r\n\r\n" % len(body) + body)
    stream.flush()


def read_messages(stream, messages):
    while True:
        length = None
        while True:
            line = stream.readline()
            if not line:
                messages.put(None)
                return
            if line in (b"\r\n", b"\n"):
                break
            name, _, value = line.partition(b":")
            if name.strip().lower() == b"content-length":
                length = int(value)
        messages.put(json.loads(stream.read(length)))


def uri_of(path):
    return "file://" + path


def path_of(uri):
    return unquote(urlparse(uri).path)


def main():
    files = [os.path.abspath(f) for f in (sys.argv[1:] or [os.path.join(ROOT, f) for f in tracked_files()])]

    clangd = subprocess.Popen(["clangd", "--log=error"], cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    messages = queue.Queue()
    threading.Thread(target=read_messages, args=(clangd.stdout, messages), daemon=True).start()

    def wait_for(predicate, timeout):
        try:
            while True:
                message = messages.get(timeout=timeout)
                if message is None or predicate(message):
                    return message
        except queue.Empty:
            return None

    send(clangd.stdin, {"jsonrpc": "2.0", "id": 1, "method": "initialize",
                        "params": {"processId": os.getpid(), "rootUri": uri_of(ROOT), "capabilities": {}}})
    wait_for(lambda m: m.get("id") == 1, TIMEOUT_SECONDS)
    send(clangd.stdin, {"jsonrpc": "2.0", "method": "initialized", "params": {}})

    for path in files:
        with open(path, encoding="utf-8") as f:
            text = f.read()
        send(clangd.stdin, {"jsonrpc": "2.0", "method": "textDocument/didOpen",
                            "params": {"textDocument": {"uri": uri_of(path), "languageId": "cpp", "version": 1, "text": text}}})

    # clangd can publish the diagnostics of a file more than once. The last ones count.
    diagnostics = {}
    deadline = time.time() + TIMEOUT_SECONDS
    while time.time() < deadline:
        waiting = len(diagnostics) < len(files)
        message = wait_for(lambda m: m.get("method") == "textDocument/publishDiagnostics",
                           max(0, deadline - time.time()) if waiting else QUIET_SECONDS)
        if message is None:
            break
        diagnostics[path_of(message["params"]["uri"])] = message["params"]["diagnostics"]

    clangd.kill()

    found = False
    for path in files:
        if path not in diagnostics:
            print(f"{os.path.relpath(path, ROOT)}: clangd sent no diagnostics", file=sys.stderr)
            found = True
            continue
        for d in diagnostics[path]:
            found = True
            line = d["range"]["start"]["line"] + 1
            code = f" [{d['code']}]" if "code" in d else ""
            print(f"{os.path.relpath(path, ROOT)}:{line}:{code} {d['message'].splitlines()[0]}")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
