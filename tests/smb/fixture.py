"""每个用例只启动一个隔离的只读回环共享。"""

import configparser
import logging
import multiprocessing
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time


EXPECTED = {
    "stream": ("complete 131089", 9, 1),
    "scan_failure": ("scan_failed 0", 0, 0),
    "early_eof": ("size_changed 16384", 2, 1),
    "mismatch": ("mismatch 16384", 2, 1),
    "empty": ("empty_unverified 0", 0, 0),
    "denied": ("denied 0", 1, 1),
    "disconnect": ("read_error 16384", 2, 0),
    "timeout": ("timeout 16384", 2, 0),
    "cancel": ("cancelled 16384", 1, 1),
}


def serve(scenario, root, stop, status):
    from impacket import smb3structs as smb2
    from impacket.nt_errors import STATUS_ACCESS_DENIED, STATUS_END_OF_FILE, STATUS_SUCCESS
    from impacket.smbserver import SMBSERVER

    logging.disable(logging.CRITICAL)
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
    file_closes = 0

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
                stop.wait(timeout=10)
        return original_read(*args)

    def close_request(*args):
        nonlocal file_closes
        response = original_close(*args)
        # 列举阶段也会关闭目录句柄，样本文件的关闭发生在读取之后。
        if reads and response[2] == STATUS_SUCCESS:
            file_closes += 1
        return response

    def fail_scan(*args):
        raise ConnectionAbortedError

    with status:
        with SMBSERVER(("127.0.0.1", 0), config_parser=config) as server:
            server.processConfigFile()
            if scenario == "scan_failure":
                server.hookSmb2Command(smb2.SMB2_QUERY_DIRECTORY, fail_scan)
            original_read = server.hookSmb2Command(smb2.SMB2_READ, read_request)
            original_close = server.hookSmb2Command(smb2.SMB2_CLOSE, close_request)
            # 等待请求处理器退出后再汇报计数，孤立文件描述符由子进程退出回收。
            server.daemon_threads = False
            thread = threading.Thread(target=server.serve_forever, args=(0.05,))
            thread.start()
            try:
                status.send(server.server_address[1])
                stop.wait()
            finally:
                server.shutdown()
                thread.join()
        status.send((reads, file_closes))


def exercise(probe, scenario, root):
    ctx = multiprocessing.get_context("spawn")
    stop = ctx.Event()
    receive, send = ctx.Pipe(duplex=False)
    with receive, send:
        server = ctx.Process(target=serve, args=(scenario, root, stop, send))
        server.start()
        send.close()
        try:
            if not receive.poll(5):
                raise TimeoutError("SMB 夹具未在预期时间内启动")
            command = [probe, str(receive.recv())]
            if scenario == "cancel":
                command.append("--cancel")
            env = os.environ.copy()
            env.pop("NTLM_USER_FILE", None)
            start = time.monotonic()
            result = subprocess.run(command, env=env, capture_output=True, timeout=12)
            elapsed = time.monotonic() - start
        finally:
            stop.set()
            server.join(timeout=5)
            stalled = server.is_alive()
            if stalled:
                server.kill()
                server.join()
            exit_code = server.exitcode
            server.close()
            if stalled:
                raise TimeoutError("SMB 夹具未正常退出，已终止子进程")

        # Windows 上孤立的服务端文件描述符要等到进程退出才能保证释放。
        if exit_code != 0:
            raise SystemExit(f"SMB 夹具异常退出：{exit_code}")
        reads, file_closes = receive.recv()

    expected, read_count, close_count = EXPECTED[scenario]
    actual = result.stdout.decode().strip()
    print(f"{scenario}: {actual}, reads={reads}, closes={file_closes}, elapsed={elapsed:.2f}s")
    if result.stderr:
        raise SystemExit("测试进程产生了非预期诊断，已隐藏原始输出")
    expected_code = 0 if scenario == "stream" else 1
    if (result.returncode, actual, reads, file_closes) != (
        expected_code, expected, read_count, close_count
    ):
        raise SystemExit("SMB 验证结果与预期不符")
    if scenario == "timeout" and not 1 <= elapsed < 8:
        raise SystemExit("超时未在预期窗口内生效")


def main():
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
