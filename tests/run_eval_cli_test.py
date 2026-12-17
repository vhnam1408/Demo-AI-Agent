"""Kiem thu CLI cua run_eval (REM-502 / REM-601):
- Kiem tra --help va bo 10 benchmark chinh thuc (4 easy, 4 medium, 2 hard).
- Kiem tra --mode offline/mock qua ToolRegistry production + FunctionalEvaluator.
- Kiem tra --mode ollama voi local mock HTTP /api/show + /api/chat (native tool calling).
- Kiem tra --mode ollama KHONG fallback sang mock khi endpoint khong ket noi duoc.
- Kiem tra exit code 0 / 1 / 2 / 3.
"""

import http.server
import json
import os
import socketserver
import subprocess
import sys
import tempfile
import threading
from pathlib import Path


def run_cli(exe: Path, args: list[str], cwd: Path | None = None, env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(exe), *args],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=60,
        cwd=str(cwd) if cwd else None,
        env=env,
    )


def check(condition: bool, message: str) -> None:
    if not condition:
        print(f"[FAIL] {message}", file=sys.stderr)
        sys.exit(1)


class MockOllamaHandler(http.server.BaseHTTPRequestHandler):
    call_count = 0

    def log_message(self, fmt: str, *args) -> None:
        pass

    def do_POST(self) -> None:
        length = int(self.headers.get("Content-Length", "0"))
        body = json.loads(self.rfile.read(length).decode("utf-8")) if length > 0 else {}

        if self.path == "/api/show":
            resp = {
                "model": body.get("model", "qwen4-35b-a3b"),
                "provider": "strata",
                "capabilities": ["completion", "tools"],
                "model_info": {"context_length": 32768},
            }
            payload = json.dumps(resp).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(payload)))
            self.end_headers()
            self.wfile.write(payload)
            return

        if self.path == "/api/chat":
            messages = body.get("messages", [])
            has_tool_result = any(m.get("role") == "tool" for m in messages)
            if not has_tool_result:
                resp = {
                    "model": body.get("model", "qwen4-35b-a3b"),
                    "message": {
                        "role": "assistant",
                        "content": "",
                        "tool_calls": [
                            {
                                "id": "call_mock_calc_1",
                                "type": "function",
                                "function": {
                                    "name": "calculator",
                                    "arguments": {"expression": "(127 * 36) + (485 / 5)"},
                                },
                            }
                        ],
                    },
                    "done": True,
                    "prompt_eval_count": 40,
                    "eval_count": 15,
                }
            else:
                resp = {
                    "model": body.get("model", "qwen4-35b-a3b"),
                    "message": {
                        "role": "assistant",
                        "content": "Ket qua la 4669.",
                    },
                    "done": True,
                    "prompt_eval_count": 60,
                    "eval_count": 10,
                }
            payload = json.dumps(resp).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(payload)))
            self.end_headers()
            self.wfile.write(payload)
            return

        self.send_response(404)
        self.end_headers()


def main() -> int:
    if len(sys.argv) != 3:
        print("Usage: run_eval_cli_test.py <path_to_run_eval> <path_to_tasks_json>", file=sys.stderr)
        return 1

    exe = Path(sys.argv[1])
    tasks_json = Path(sys.argv[2])
    repo_root = tasks_json.resolve().parent.parent
    check(exe.is_file(), f"Khong tim thay binary run_eval: {exe}")
    check(tasks_json.is_file(), f"Khong tim thay tasks.json: {tasks_json}")

    # Xac minh bo benchmark chinh thuc co it nhat 10 task voi phan bo 4 easy / 4 medium / 2 hard
    tasks_doc = json.loads(tasks_json.read_text(encoding="utf-8"))
    task_list = tasks_doc.get("tasks", [])
    total_expected = len(task_list)
    check(total_expected >= 10, f"Bo benchmark chinh thuc phai co >= 10 task, hien co {total_expected}")
    diff_counts = {"easy": 0, "medium": 0, "hard": 0}
    for t in task_list:
        diff_counts[t["difficulty"]] = diff_counts.get(t["difficulty"], 0) + 1
    check(diff_counts["easy"] >= 4 and diff_counts["medium"] >= 4 and diff_counts["hard"] >= 2,
          f"Phan bo difficulty sai: {diff_counts}")

    clean_env = dict(os.environ)
    for key in (
        "EDUSCHEDULE_BACKEND",
        "EDUSCHEDULE_API_BASE_URL",
        "EDUSCHEDULE_API_USERNAME",
        "EDUSCHEDULE_API_PASSWORD",
        "EDUSCHEDULE_MODEL",
        "MODEL",
    ):
        clean_env.pop(key, None)

    with tempfile.TemporaryDirectory(prefix="eduschedule_run_eval_cli_") as tmp:
        tmp_dir = Path(tmp)

        # 1. --help -> exit 0
        res = run_cli(exe, ["--help"], cwd=repo_root, env=clean_env)
        check(res.returncode == 0, f"--help phai tra exit 0, nhan {res.returncode}")
        for flag in ("--tasks", "--output", "--mode", "--model", "--url", "--tool-mode"):
            check(flag in res.stdout, f"--help thieu mo ta co {flag}")

        # 2. Chay offline tren toan bo tasks.json -> exit 0, xuat trajectory + eval_summary.json
        ok_out = tmp_dir / "ok_run"
        res = run_cli(
            exe,
            [
                "--mode", "offline",
                "--model", "test-offline-model",
                "--tasks", str(tasks_json),
                "--output", str(ok_out),
            ],
            cwd=repo_root,
            env=clean_env,
        )
        check(res.returncode == 0, f"Offline dat het phai tra exit 0, nhan {res.returncode}:\n{res.stdout}\n{res.stderr}")
        check(f"[1/{total_expected}] [PASS] {task_list[0]['id']}" in res.stdout, "Thieu dong tien do ca 1")
        check(f"[{total_expected}/{total_expected}] [PASS] {task_list[-1]['id']}" in res.stdout, "Thieu dong tien do ca cuoi")

        summary_path = ok_out / "eval_summary.json"
        check(summary_path.is_file(), "Thieu eval_summary.json")
        summary = json.loads(summary_path.read_text(encoding="utf-8"))
        check(summary["model"] == "test-offline-model", "Sai model trong eval_summary.json")
        check(summary["total_tasks"] == total_expected and summary["passed_tasks"] == total_expected,
              f"Sai tong ket: {summary['passed_tasks']}/{summary['total_tasks']}")
        check(summary["total_tokens"] is None, "total_tokens gia lap phai la null")
        for item in summary["results"]:
            check(item["trajectory_saved"] is True and item["trajectory_error"] == "", "Sai trang thai luu trajectory")
            traj_path = ok_out / f"trajectory_{item['task_id']}.json"
            check(traj_path.is_file(), f"Thieu file {traj_path.name}")
            traj_data = json.loads(traj_path.read_text(encoding="utf-8"))
            check(traj_data["task_id"] == item["task_id"], "Sai task_id trong file trajectory")
            check(traj_data["stop_reason"] == "completed", "Thieu stop_reason trong trajectory")

        # 3. Chay --mode ollama qua HTTP server cuc bo co /api/show + /api/chat (native tool calling)
        with socketserver.TCPServer(("127.0.0.1", 0), MockOllamaHandler) as httpd:
            port = httpd.server_address[1]
            thread = threading.Thread(target=httpd.serve_forever, daemon=True)
            thread.start()
            try:
                live_out = tmp_dir / "ollama_http_ok"
                res = run_cli(
                    exe,
                    [
                        "--mode", "ollama",
                        "--model", "qwen4-35b-a3b",
                        "--url", f"http://127.0.0.1:{port}",
                        "--tool-mode", "auto",
                        "--task-id", "BM-S01",
                        "--tasks", str(tasks_json),
                        "--output", str(live_out),
                    ],
                    cwd=repo_root,
                    env=clean_env,
                )
                check(res.returncode == 0,
                      f"--mode ollama qua HTTP server hop le phai PASS, nhan {res.returncode}:\n{res.stdout}\n{res.stderr}")
                live_summary = json.loads((live_out / "eval_summary.json").read_text(encoding="utf-8"))
                check(live_summary["passed_tasks"] == 1 and live_summary["total_tasks"] == 1,
                      "Live HTTP mock task BM-S01 phai PASS")
                check(live_summary["total_tokens"] == 125,
                      f"Token usage tu API phai duoc cong dung (expected 125, got {live_summary['total_tokens']})")
            finally:
                httpd.shutdown()

        # 4. --mode ollama voi endpoint dong -> PHAI FAIL (exit 2), tuyet doi khong fallback sang mock
        closed_out = tmp_dir / "ollama_closed"
        res = run_cli(
            exe,
            [
                "--mode", "ollama",
                "--model", "qwen4-35b-a3b",
                "--url", "http://127.0.0.1:1",
                "--timeout-ms", "2000",
                "--task-id", "BM-S01",
                "--tasks", str(tasks_json),
                "--output", str(closed_out),
            ],
            cwd=repo_root,
            env=clean_env,
        )
        check(res.returncode == 2, f"--mode ollama endpoint dong phai tra exit 2 (khong fallback mock), nhan {res.returncode}")
        closed_summary = json.loads((closed_out / "eval_summary.json").read_text(encoding="utf-8"))
        check(closed_summary["passed_tasks"] == 0, "Khong duoc PASS khi endpoint dong")

        # 5. Loi dau vao -> exit 1
        res = run_cli(exe, ["--unknown-flag", "1"], cwd=repo_root, env=clean_env)
        check(res.returncode == 1, f"Co khong hop le phai tra exit 1, nhan {res.returncode}")

        res = run_cli(exe, ["--mode", "badmode"], cwd=repo_root, env=clean_env)
        check(res.returncode == 1, f"--mode sai phai tra exit 1, nhan {res.returncode}")

        bad_tasks = tmp_dir / "bad_tasks.json"
        bad_tasks.write_text(
            json.dumps({
                "tasks": [{
                    "id": "BAD-1",
                    "difficulty": "easy",
                    "description": "d",
                    "instruction": "i",
                    "eval_type": "keyword",
                    "expected_keywords": ["a"],
                    "max_steps": 0,
                }]
            }),
            encoding="utf-8",
        )
        res = run_cli(exe, ["--tasks", str(bad_tasks), "--output", str(tmp_dir / "bad_out")], cwd=repo_root, env=clean_env)
        check(res.returncode == 1, f"Schema sai phai tra exit 1, nhan {res.returncode}")

        # 6. Co ca truot (FunctionalEvaluator phat hien dap an sai) -> exit 2, van ghi eval_summary.json
        fail_tasks = tmp_dir / "fail_tasks.json"
        fail_tasks.write_text(
            json.dumps({
                "tasks": [{
                    "id": "FAIL-FUNC-1",
                    "difficulty": "easy",
                    "description": "Ca functional co tinh sai gia tri so",
                    "instruction": "Tinh 2 + 2",
                    "eval_type": "functional",
                    "expected_keywords": [],
                    "max_steps": 3,
                    "functional": {
                        "required_tools": ["calculator"],
                        "expected_numeric_value": 4
                    },
                    "fake_script": [
                        '{"tool_name":"calculator","arguments":{"expression":"2 + 2"}}',
                        '{"final_answer":"Ket qua la 999"}'
                    ],
                }]
            }),
            encoding="utf-8",
        )
        fail_out = tmp_dir / "fail_out"
        res = run_cli(exe, ["--tasks", str(fail_tasks), "--output", str(fail_out)], cwd=repo_root, env=clean_env)
        check(res.returncode == 2, f"Co ca truot phai tra exit 2, nhan {res.returncode}: {res.stderr}")
        check("[1/1] [FAIL] FAIL-FUNC-1" in res.stdout, "Thieu dong tien do ca truot")
        fail_summary = json.loads((fail_out / "eval_summary.json").read_text(encoding="utf-8"))
        check(fail_summary["passed_tasks"] == 0 and fail_summary["total_tasks"] == 1, "Sai tong ket ca truot")

        # 7. Loi ghi file (--output tro vao file thuong) -> exit 3
        blocker = tmp_dir / "blocked_output"
        blocker.write_text("file-not-dir", encoding="utf-8")
        res = run_cli(exe, ["--tasks", str(tasks_json), "--output", str(blocker)], cwd=repo_root, env=clean_env)
        check(res.returncode == 3, f"Loi ghi output phai tra exit 3, nhan {res.returncode}: {res.stderr}")
        check("blocked_output" in res.stderr, "Thong bao loi ghi file phai chua duong dan output")

        # 8. Duong dan tieng Viet co dau & khoang trang tren Windows (DEF-007)
        vn_out = tmp_dir / "thu muc tieng Viet co dau — kết quả"
        res = run_cli(
            exe,
            ["--mode", "offline", "--tasks", str(tasks_json), "--task-id", "BM-M05", "--output", str(vn_out)],
            cwd=repo_root,
            env=clean_env,
        )
        check(res.returncode == 0, f"run_eval voi duong dan tieng Viet & BM-M05 VLM phai exit 0, nhan {res.returncode}: {res.stderr}")
        vn_summary = json.loads((vn_out / "eval_summary.json").read_text(encoding="utf-8"))
        check(vn_summary["passed_tasks"] == 1 and vn_summary["total_tasks"] == 1, "BM-M05 VLM offline phai PASS")

    print("[PASS] Tat ca ca kiem thu CLI run_eval (offline tasks, VLM, UTF-8 path, live HTTP ollama, no-fallback, exit 0/1/2/3) da vuot qua.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
