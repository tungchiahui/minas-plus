"""每个用例只启动一个回环共享。测试数据和故障由本进程控制。"""

import configparser
import logging
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time

from impacket import smb3structs as smb2
from impacket.nt_errors import STATUS_ACCESS_DENIED, STATUS_END_OF_FILE
from impacket.smbserver import SMBSERVER


EXPECTED = {
    "stream": ("complete 131089", 9),
    "scan_failure": ("scan_failed 0", 0),
    "early_eof": ("size_changed 16384", 2),
    "mismatch": ("mismatch 16384", 2),
    "empty": ("empty_unverified 0", 0),
    "denied": ("denied 0", 1),
    "disconnect": ("read_error 16384", 2),
    "timeout": ("timeout 16384", 2),
    "cancel": ("cancelled 16384", 1),
}


def exercise(probe, scenario, root):
    config = configparser.ConfigParser(interpolation=None)
    config["global"] = {
        "server_name": "fixture", "server_os": "test", "server_domain": "test",
        "log_file": "None", "credentials_file": "", "dump_hashes": "no",
        "SMB2Support": "yes",
    }
    config["FIXTURE"] = {
        "path": str(root), "read only": "yes", "share type": "0", "comment": "",
    }
    reads = 0
    release = threading.Event()

    def read_request(*args):
        nonlocal reads
        reads += 1
        if scenario == "denied":
            return [smb2.SMB2Error()], None, STATUS_ACCESS_DENIED
        if reads == 2:
            if scenario == "early_eof":
                return [smb2.SMB2Error()], None, STATUS_END_OF_FILE
            if scenario == "disconnect":
                raise ConnectionAbortedError
            if scenario == "timeout":
                release.wait(timeout=10)
        return original_read(*args)

    def fail_scan(*args):
        raise ConnectionAbortedError

    with SMBSERVER(("127.0.0.1", 0), config_parser=config) as server:
        server.processConfigFile()
        if scenario == "scan_failure":
            server.hookSmb2Command(smb2.SMB2_QUERY_DIRECTORY, fail_scan)
        original_read = server.hookSmb2Command(smb2.SMB2_READ, read_request)
        thread = threading.Thread(target=server.serve_forever, args=(0.05,))
        thread.start()
        try:
            command = [probe, str(server.server_address[1])]
            if scenario == "cancel":
                command.append("--cancel")
            env = os.environ.copy()
            env.pop("NTLM_USER_FILE", None)
            start = time.monotonic()
            result = subprocess.run(command, env=env, capture_output=True, timeout=12)
            elapsed = time.monotonic() - start
        finally:
            release.set()
            server.shutdown()
            thread.join()

    expected, count = EXPECTED[scenario]
    actual = result.stdout.decode().strip()
    print(f"{scenario}: {actual}, reads={reads}, elapsed={elapsed:.2f}s")
    if result.stderr:
        raise SystemExit("测试进程产生了非预期诊断，已隐藏原始输出")
    expected_code = 0 if scenario == "stream" else 1
    if result.returncode != expected_code or actual != expected or reads != count:
        raise SystemExit("SMB 验证结果与预期不符")
    if scenario == "timeout" and not 1 <= elapsed < 8:
        raise SystemExit("超时未在预期窗口内生效")


def main():
    logging.disable(logging.CRITICAL)
    probe, scenario = sys.argv[1:]
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        sample = root / "样本.bin"
        data = bytes(i % 251 for i in range(131089))
        if scenario == "mismatch":
            data = data[:16384] + b"\xff" + data[16385:]
        if scenario != "empty":
            sample.write_bytes(data)
        exercise(probe, scenario, root)
        if scenario == "empty":
            intact = not list(root.iterdir())
        else:
            intact = list(root.iterdir()) == [sample] and sample.read_bytes() == data
        if not intact:
            raise SystemExit("临时共享内容发生变化")


if __name__ == "__main__":
    main()
