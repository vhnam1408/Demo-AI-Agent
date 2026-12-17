"""CLI + OllamaClient + parser + Registry + CalculatorTool; chỉ HTTP/model là giả."""
import base64
import json
import os
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

if not __debug__:
    raise SystemExit('TASK-025 tests require assertions: do not use -O/PYTHONOPTIMIZE')


def main():
    app, report_path = sys.argv[1:3]
    requests = []
    cross_origin_auth_headers = []
    same_origin_redirects = []
    expected_auth = 'Basic ' + base64.b64encode(b'eduschedule:test-secret-pw-999').decode('ascii')

    class SecondOriginHandler(BaseHTTPRequestHandler):
        def log_message(self, *_):
            pass

        def do_POST(self):
            cross_origin_auth_headers.append(self.headers.get('Authorization'))
            length = int(self.headers.get('Content-Length', '0'))
            if length > 0:
                self.rfile.read(length)
            raw = json.dumps({'model': 'cross-origin', 'done': True,
                              'message': {'role': 'assistant', 'content': json.dumps({'final_answer': 'redirected_ok'})}}).encode()
            self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.send_header('Content-Length', str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

    second_server = ThreadingHTTPServer(('127.0.0.1', 0), SecondOriginHandler)
    second_thread = threading.Thread(target=second_server.serve_forever, daemon=True)
    second_thread.start()

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *_):
            pass

        def do_POST(self):
            if self.path.startswith('/redirect'):
                same_origin_redirects.append(self.path)
                length = int(self.headers.get('Content-Length', '0'))
                if length > 0:
                    self.rfile.read(length)
                self.send_response(307)
                self.send_header('Location', '/api/chat')
                self.send_header('Content-Length', '0')
                self.end_headers()
                return
            if self.path.startswith('/cross-origin-redirect'):
                length = int(self.headers.get('Content-Length', '0'))
                if length > 0:
                    self.rfile.read(length)
                self.send_response(307)
                self.send_header('Location', f'http://127.0.0.1:{second_server.server_port}/api/chat')
                self.send_header('Content-Length', '0')
                self.end_headers()
                return
            assert self.headers.get('ngrok-skip-browser-warning') == 'true', 'Missing ngrok skip header'
            if self.path.startswith('/auth'):
                if self.headers.get('Authorization') != expected_auth:
                    raw = json.dumps({'error': 'Unauthorized'}).encode()
                    self.send_response(401)
                    self.send_header('Content-Type', 'application/json')
                    self.send_header('Content-Length', str(len(raw)))
                    self.end_headers()
                    self.wfile.write(raw)
                    return
            data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
            requests.append(data)
            model = data['model']
            observed = data['messages'][-1]['content']
            reply = {'tool_name': 'calculator', 'arguments': {'expression': '15 + 17'}}
            if model == 'recover':
                if 'Loi Tool:' in observed:
                    pass
                elif observed == 'Observation: 32':
                    reply = {'final_answer': '32'}
                else:
                    reply['arguments']['expression'] = '1 / 0'
            elif model == 'complete' and observed == 'Observation: 32':
                reply = {'final_answer': '32'}
            elif model == 'policy-deny':
                if 'denied by policy' in observed:
                    reply = {'final_answer': 'tool_was_denied'}
                else:
                    reply = {'tool_name': 'web_search', 'arguments': {'query': 'C++20'}}
            elif model == 'multi-tool':
                if 'Successfully wrote' in observed:
                    reply = {'tool_name': 'read_file', 'arguments': {'path': 'note.txt'}}
                elif 'hello-ngrok' in observed:
                    reply = {'final_answer': 'read_ok:hello-ngrok'}
                else:
                    reply = {'tool_name': 'write_file', 'arguments': {'path': 'note.txt', 'content': 'hello-ngrok'}}
            elif model == 'web-search':
                if '[web_search' in observed:
                    reply = {'final_answer': 'search_ok'}
                else:
                    reply = {'tool_name': 'web_search', 'arguments': {'query': 'SQLite'}}
            elif model == 'ics-search-policy':
                if len(requests) == 1:
                    reply = {'tool_name': 'ics_exporter', 'arguments': {
                        'events': [{
                            'summary': 'Study SQLite',
                            'start_utc': '2026-12-15T01:00:00Z',
                            'end_utc': '2026-12-15T02:00:00Z',
                            'search_query': 'SQLite'
                        }]
                    }}
                else:
                    reply = {'final_answer': 'ics_done'}
            elif model == 'sqlite-memory':
                if '"saved":true' in observed:
                    reply = {'tool_name': 'memory_search', 'arguments': {'query': 'OOP', 'limit': 5}}
                elif 'OOP final exam on Friday' in observed:
                    reply = {'final_answer': 'memory_ok'}
                else:
                    reply = {'tool_name': 'memory_save',
                             'arguments': {'memory_id': 'exam_note', 'content': 'OOP final exam on Friday'}}
            elif model == 'r10-domain':
                if len(requests) == 1:
                    reply = {'tool_name': 'task_lookup', 'arguments': {'action': 'list_all'}}
                elif len(requests) == 2 and 'TASK-R10-1' in observed:
                    reply = {'tool_name': 'schedule_solver', 'arguments': {}}
                elif len(requests) == 3 and 'Loi Tool:' not in observed:
                    reply = {'tool_name': 'conflict_checker', 'arguments': {}}
                elif len(requests) == 4 and 'Loi Tool:' not in observed:
                    reply = {'final_answer': 'r10_ok'}
                else:
                    reply = {'final_answer': 'unexpected:' + observed[:80]}
            elif model == 'deny-calc':
                if 'denied by policy' in observed:
                    reply = {'final_answer': 'calc_denied'}
                else:
                    reply = {'tool_name': 'calculator', 'arguments': {'expression': '2 + 2'}}
            elif model == 'schema-task-manager':
                if len(requests) == 1:
                    reply = {'tool_name': 'task_manager', 'arguments': {
                        'action': 'add',
                        'task': {'id': 'T_NEW', 'title': 'Write Tests', 'course_id': 'CS101', 'estimated_minutes': 45}
                    }}
                else:
                    reply = {'final_answer': 'task_added'}
            elif model == 'ics-no-proposal':
                if len(requests) == 1:
                    reply = {'tool_name': 'ics_exporter', 'arguments': {'source': 'proposal'}}
                else:
                    reply = {'final_answer': 'blocked_no_proposal'}
            elif model == 'ics-skip-checker':
                if len(requests) == 1:
                    reply = {'tool_name': 'schedule_solver', 'arguments': {}}
                elif len(requests) == 2:
                    reply = {'tool_name': 'ics_exporter', 'arguments': {'source': 'proposal'}}
                else:
                    reply = {'final_answer': 'blocked_unverified'}
            elif model == 'ics-infeasible':
                if len(requests) == 1:
                    reply = {'tool_name': 'schedule_solver', 'arguments': {}}
                elif len(requests) == 2:
                    reply = {'tool_name': 'ics_exporter', 'arguments': {'source': 'proposal'}}
                else:
                    reply = {'final_answer': 'blocked_infeasible'}
            elif model == 'r10-ics-valid':
                if len(requests) == 1:
                    reply = {'tool_name': 'task_lookup', 'arguments': {'action': 'list_all'}}
                elif len(requests) == 2:
                    reply = {'tool_name': 'schedule_solver', 'arguments': {}}
                elif len(requests) == 3:
                    reply = {'tool_name': 'conflict_checker', 'arguments': {}}
                elif len(requests) == 4:
                    reply = {'tool_name': 'ics_exporter', 'arguments': {'source': 'proposal'}}
                else:
                    reply = {'final_answer': 'r10_ics_ok'}
            elif model == 'session-a-decompose':
                if len(requests) == 1:
                    reply = {'tool_name': 'task_lookup', 'arguments': {'action': 'list_all'}}
                elif len(requests) == 2:
                    reply = {'tool_name': 'task_decomposer', 'arguments': {
                        'task_id': 'T_CAP', 'title': 'OOP Capstone', 'course_id': 'CS202',
                        'estimated_minutes': 180, 'pattern': 'software_project', 'bootstrap_workspace': True
                    }}
                else:
                    reply = {'final_answer': 'decomposed_ok'}
            content = '{bad' if model == 'bad-json' else json.dumps(reply)
            if model == 'format-repair-ok':
                if len(requests) == 1:
                    content = 'I will compute this now.\n{"tool_name":"calculator","arguments":{"expression":"15 + 17"}}'
                elif len(requests) == 2:
                    content = json.dumps({'tool_name': 'calculator', 'arguments': {'expression': '15 + 17'}})
                else:
                    content = json.dumps({'final_answer': '32'})
            elif model == 'format-repair-exhausted':
                content = 'Plain prose without valid JSON.'
            elif model == 'format-repair-no-retry-after-tool':
                if len(requests) == 1:
                    content = json.dumps({'tool_name': 'calculator', 'arguments': {'expression': '15 + 17'}})
                else:
                    content = 'The answer is 32 without JSON.'
            raw = json.dumps({'model': model, 'done': True,
                              'message': {'role': 'assistant', 'content': content}}).encode()
            if model == 'llm-error':
                self.send_response(500)
            else:
                self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.send_header('Content-Length', str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

    server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    outcomes = []
    try:
        with tempfile.TemporaryDirectory() as temp:
            output = Path(temp) / 'agent.json'

            def run(model, status, steps, max_steps=8, url_suffix='', extra_args=(), env_override=None, omit_url=False):
                requests.clear()
                env = os.environ.copy()
                for k in ('EDUSCHEDULE_BACKEND', 'EDUSCHEDULE_API_BASE_URL',
                          'EDUSCHEDULE_API_USERNAME', 'EDUSCHEDULE_API_PASSWORD', 'EDUSCHEDULE_MODEL'):
                    env.pop(k, None)
                if env_override:
                    env.update(env_override)
                cmd = [app, '--agent', '--model', model, '--goal', 'Calculate 15 + 17 using calculator',
                       '--max-steps', str(max_steps), '--output', str(output), *extra_args]
                if not omit_url:
                    cmd += ['--url', f'http://127.0.0.1:{server.server_port}{url_suffix}']
                completed = subprocess.run(cmd, capture_output=True, timeout=20, env=env)
                raw_text = output.read_text(encoding='utf-8')
                assert 'test-secret-pw-999' not in raw_text, 'Password leaked in JSON output!'
                assert b'test-secret-pw-999' not in completed.stdout and b'test-secret-pw-999' not in completed.stderr, 'Password leaked in stdout/stderr!'
                data = json.loads(raw_text)
                assert data['status'] == status, data
                assert data['steps'] == steps and len(data['events']) == steps, data
                assert data['success'] == (status == 'completed'), data
                assert completed.returncode == (0 if data['success'] else 2), completed.stderr
                outcomes.append({'name': model, 'status': 'PASS'})
                return data

            data = run('complete', 'completed', 2)
            assert data['answer'] == '32' and data['tool_calls'] == 1
            assert data['events'][0]['tool_result'] == {'success': True, 'message': '32'}
            assert requests[1]['messages'][-2]['role'] == 'assistant'
            assert requests[1]['messages'][-1]['content'] == 'Observation: 32'
            # Ngrok redirect + --insecure flag check (local HTTP only)
            same_origin_redirects.clear()
            redir = run('complete', 'completed', 2, url_suffix='/redirect', extra_args=('--insecure',))
            assert redir['answer'] == '32' and redir['tool_calls'] == 1
            assert len(same_origin_redirects) == 2, f'Redirect was not exercised: {same_origin_redirects}'
            # HTTP Basic Auth via EDUSCHEDULE_* env vars (Cell 11 contract)
            auth_env = {
                'EDUSCHEDULE_API_BASE_URL': f'http://127.0.0.1:{server.server_port}/auth',
                'EDUSCHEDULE_API_USERNAME': 'eduschedule',
                'EDUSCHEDULE_API_PASSWORD': 'test-secret-pw-999',
            }
            authed = run('complete', 'completed', 2, omit_url=True, env_override=auth_env)
            assert authed['answer'] == '32' and authed['tool_calls'] == 1
            # Wrong password -> HTTP 401 cleanly reported without leaking password
            bad_auth_env = dict(auth_env, EDUSCHEDULE_API_PASSWORD='wrong-password')
            unauthed = run('complete', 'llm_error', 1, omit_url=True, env_override=bad_auth_env)
            assert '401' in unauthed['answer'] and 'wrong-password' not in unauthed['answer']
            # Cross-origin redirect MUST NOT forward Authorization header
            cross_env = dict(auth_env, EDUSCHEDULE_API_BASE_URL=f'http://127.0.0.1:{server.server_port}/cross-origin-redirect')
            cross_origin_auth_headers.clear()
            cross = run('complete', 'completed', 1, omit_url=True, env_override=cross_env)
            assert cross['answer'] == 'redirected_ok'
            assert cross_origin_auth_headers == [None], f'Auth leaked cross-origin: {cross_origin_auth_headers}'
            # kaggle_remote forbids --insecure
            kaggle_env = {
                'EDUSCHEDULE_BACKEND': 'kaggle_remote',
                'EDUSCHEDULE_API_BASE_URL': 'https://example.ngrok-free.dev',
                'EDUSCHEDULE_API_USERNAME': 'eduschedule',
                'EDUSCHEDULE_API_PASSWORD': 'test-secret-pw-999',
            }
            rejected_tls = run('complete', 'llm_error', 1, omit_url=True, extra_args=('--insecure',), env_override=kaggle_env)
            assert 'kaggle_remote' in rejected_tls['answer']
            # Unknown EDUSCHEDULE_BACKEND must fail fast (never silently fall back to mock)
            bad_backend_env = os.environ.copy()
            bad_backend_env['EDUSCHEDULE_BACKEND'] = 'unknown_provider'
            bad_backend = subprocess.run([
                app, '--agent', '--model', 'complete', '--goal', 'test',
                '--url', f'http://127.0.0.1:{server.server_port}'
            ], capture_output=True, timeout=5, env=bad_backend_env)
            assert bad_backend.returncode == 1 and b'Backend LLM' in bad_backend.stderr, bad_backend.stderr
            outcomes.append({'name': 'unknown_backend_rejected', 'status': 'PASS'})
            # Explicit offline web_search mode tags mock_fallback + offline_mode honestly
            ws_offline = run('web-search', 'completed', 2, extra_args=(
                '--allow-tool', 'web_search', '--web-search-endpoint', 'offline'))
            assert ws_offline['answer'] == 'search_ok'
            assert 'source=mock_fallback fallback_reason=offline_mode' in ws_offline['events'][0]['tool_result']['message'], \
                ws_offline['events'][0]['tool_result']
            # Vietnamese UTF-8 --goal on Windows must serialize cleanly without JSON invalid UTF-8 crash
            requests.clear()
            vn_out = Path(temp) / 'vn_goal.json'
            vn_goal = 'Hãy sử dụng calculator để tính 15 + 17'
            clean_env = {k: v for k, v in os.environ.items() if not k.startswith('EDUSCHEDULE_')}
            vn_proc = subprocess.run([
                app, '--agent', '--model', 'complete', '--goal', vn_goal,
                '--url', f'http://127.0.0.1:{server.server_port}', '--output', str(vn_out)
            ], capture_output=True, timeout=20, env=clean_env)
            assert vn_proc.returncode == 0, vn_proc.stderr
            vn_data = json.loads(vn_out.read_text(encoding='utf-8'))
            assert vn_data['status'] == 'completed' and vn_data['answer'] == '32'
            assert vn_data['history'][1]['content'] == vn_goal
            outcomes.append({'name': 'vietnamese_utf8_cli_goal', 'status': 'PASS'})
            # Default-Deny policy check: web_search registered but not allowed
            denied = run('policy-deny', 'completed', 2)
            assert denied['answer'] == 'tool_was_denied'
            assert denied['events'][0]['tool_result']['success'] is False
            assert 'denied' in denied['events'][0]['tool_result']['message'].lower()
            # Explicit --allow-tool + --workspace multi-tool calling
            ws_dir = Path(temp) / 'ws'
            ws_dir.mkdir()
            multi = run('multi-tool', 'completed', 3, extra_args=(
                '--workspace', str(ws_dir), '--allow-tool', 'write_file', '--allow-tool', 'read_file'))
            assert multi['answer'] == 'read_ok:hello-ngrok' and multi['tool_calls'] == 2
            assert (ws_dir / 'note.txt').read_text(encoding='utf-8') == 'hello-ngrok'
            # WebSearch tool calling via --allow-tool web_search (+ schema in System Prompt)
            ws_res = run('web-search', 'completed', 2, extra_args=('--allow-tool', 'web_search'))
            assert ws_res['answer'] == 'search_ok' and ws_res['tool_calls'] == 1
            assert ws_res['events'][0]['tool_result']['success'] is True
            sys_ws = requests[0]['messages'][0]['content']
            assert 'web_search:' in sys_ws and '| Schema:' in sys_ws and '| Required: query' in sys_ws
            # Indirect WebSearch from ICSExporterTool MUST obey ToolRegistry Default-Deny Policy
            ics_pol_denied = Path(temp) / 'ics_pol_denied'
            ics_pol_denied.mkdir()
            run('ics-search-policy', 'completed', 2, extra_args=(
                '--workspace', str(ics_pol_denied), '--allow-tool', 'ics_exporter'))
            ics_denied_txt = (ics_pol_denied / 'schedule_output.ics').read_text(encoding='utf-8')
            assert 'http://' not in ics_denied_txt and 'https://' not in ics_denied_txt, \
                f'ICSExporter bypassed ToolRegistry policy to call web_search: {ics_denied_txt}'
            ics_pol_allowed = Path(temp) / 'ics_pol_allowed'
            ics_pol_allowed.mkdir()
            run('ics-search-policy', 'completed', 2, extra_args=(
                '--workspace', str(ics_pol_allowed), '--allow-tool', 'ics_exporter', '--allow-tool', 'web_search'))
            ics_allowed_txt = (ics_pol_allowed / 'schedule_output.ics').read_text(encoding='utf-8')
            assert 'https://' in ics_allowed_txt, \
                f'ICSExporter failed to attach reference URL when web_search allowed: {ics_allowed_txt}'
            # Nam standalone --db mode (SQLite MemorySave + MemorySearch without R10 triad args)
            mem_db = Path(temp) / 'nam_memory.db'
            mem_res = run('sqlite-memory', 'completed', 3, extra_args=(
                '--db', str(mem_db), '--allow-tool', 'memory_save', '--allow-tool', 'memory_search'))
            assert mem_res['task'] == 'TASK-025' and mem_res['answer'] == 'memory_ok' and mem_res['tool_calls'] == 2
            assert mem_res['events'][0]['tool_result']['success'] is True
            assert mem_res['events'][1]['tool_result']['success'] is True
            assert mem_db.is_file() and mem_db.stat().st_size > 0
            # Explicit --deny-tool calculator overrides default allow
            deny_calc = run('deny-calc', 'completed', 2, extra_args=('--deny-tool', 'calculator'))
            assert deny_calc['answer'] == 'calc_denied'
            assert deny_calc['events'][0]['tool_result']['success'] is False
            # Huy R10 domain scheduling mode (--db + --schedule + --planning-end-utc-seconds)
            r10_db = Path(temp) / 'r10_tasks.db'
            now_sec = int(time.time())
            conn = sqlite3.connect(r10_db)
            conn.executescript(
                """
                CREATE TABLE courses (course_id TEXT PRIMARY KEY, course_name TEXT NOT NULL, lecturer TEXT);
                CREATE TABLE tasks (
                    task_id TEXT PRIMARY KEY, course_id TEXT, title TEXT NOT NULL, description TEXT,
                    priority INTEGER NOT NULL DEFAULT 3, status TEXT NOT NULL DEFAULT 'To-do',
                    estimated_duration INTEGER, actual_duration INTEGER, remaining_duration INTEGER NOT NULL DEFAULT 0,
                    deadline_utc TEXT, dependencies_json TEXT NOT NULL DEFAULT '[]'
                );
                INSERT INTO courses VALUES ('CS101', 'OOP', 'GV');
                INSERT INTO tasks (task_id, course_id, title, priority, status, estimated_duration, remaining_duration, deadline_utc, dependencies_json)
                VALUES ('TASK-R10-1', 'CS101', 'Review C++26 Ranges', 2, 'To-do', 60, 60, NULL, '[]');
                """
            )
            conn.commit()
            conn.close()
            r10_sched = Path(temp) / 'r10_schedule.json'
            r10_sched.write_text(json.dumps({
                'fixed_events': [{
                    'id': 'FE-1', 'title': 'Lecture',
                    'start_utc_seconds': now_sec + 7200, 'end_utc_seconds': now_sec + 10800
                }],
                'study_sessions': []
            }), encoding='utf-8')
            r10_res = run('r10-domain', 'completed', 4, extra_args=(
                '--db', str(r10_db), '--schedule', str(r10_sched),
                '--planning-end-utc-seconds', str(now_sec + 5 * 86400)))
            assert r10_res['task'] == 'R10' and r10_res['answer'] == 'r10_ok' and r10_res['tool_calls'] == 3
            for idx in range(3):
                assert r10_res['events'][idx]['tool_result']['success'] is True, r10_res['events'][idx]
            for expected_tool in ('calculator', 'task_lookup', 'schedule_solver', 'conflict_checker'):
                assert expected_tool in r10_res['allowed_tools'], r10_res['allowed_tools']
            # R10 partial arguments must still fail fast with Huy's triad check
            partial_r10 = subprocess.run([
                app, '--agent', '--model', 'complete', '--goal', 'test',
                '--schedule', str(r10_sched)
            ], capture_output=True, timeout=5)
            assert partial_r10.returncode == 1 and b'together' in partial_r10.stderr
            outcomes.append({'name': 'r10_partial_args_rejected', 'status': 'PASS'})

            # Schema injection: only allowed tools get schema in System Prompt (denied tools hidden)
            assert 'task_manager:' not in requests[0]['messages'][0]['content']
            assert 'task_lookup:' in requests[0]['messages'][0]['content']
            assert '| Schema:' in requests[0]['messages'][0]['content']
            tm_res = run('schema-task-manager', 'completed', 2, extra_args=('--allow-tool', 'task_manager'))
            sys_prompt_tm = requests[0]['messages'][0]['content']
            assert 'task_manager:' in sys_prompt_tm and '| Schema:' in sys_prompt_tm and '| Required: action' in sys_prompt_tm
            assert 'web_search:' not in sys_prompt_tm
            assert tm_res['events'][0]['tool_result']['success'] is True

            # ICSExporter Guard Case A: no proposal yet -> refused, no ICS created
            ics_ws_a = Path(temp) / 'ics_a'
            ics_ws_a.mkdir()
            no_prop = run('ics-no-proposal', 'completed', 2, extra_args=(
                '--db', str(r10_db), '--schedule', str(r10_sched),
                '--planning-end-utc-seconds', str(now_sec + 5 * 86400),
                '--workspace', str(ics_ws_a), '--allow-tool', 'ics_exporter'))
            assert no_prop['events'][0]['tool_result']['success'] is False
            assert 'No schedule proposal' in no_prop['events'][0]['tool_result']['message']
            assert not (ics_ws_a / 'schedule_output.ics').exists()

            # ICSExporter Guard Case B: skipped conflict_checker -> refused, no ICS created
            ics_ws_b = Path(temp) / 'ics_b'
            ics_ws_b.mkdir()
            skip_chk = run('ics-skip-checker', 'completed', 3, extra_args=(
                '--db', str(r10_db), '--schedule', str(r10_sched),
                '--planning-end-utc-seconds', str(now_sec + 5 * 86400),
                '--workspace', str(ics_ws_b), '--allow-tool', 'ics_exporter'))
            assert skip_chk['events'][0]['tool_result']['success'] is True
            assert skip_chk['events'][1]['tool_result']['success'] is False
            assert 'conflict_checker' in skip_chk['events'][1]['tool_result']['message']
            assert not (ics_ws_b / 'schedule_output.ics').exists()

            # ICSExporter Guard Case C: infeasible schedule proposal -> refused, no ICS created
            infeas_db = Path(temp) / 'infeasible.db'
            c_inf = sqlite3.connect(infeas_db)
            c_inf.executescript(
                """
                CREATE TABLE courses (course_id TEXT PRIMARY KEY, course_name TEXT NOT NULL, lecturer TEXT);
                CREATE TABLE tasks (
                    task_id TEXT PRIMARY KEY, course_id TEXT, title TEXT NOT NULL, description TEXT,
                    priority INTEGER NOT NULL DEFAULT 3, status TEXT NOT NULL DEFAULT 'To-do',
                    estimated_duration INTEGER, actual_duration INTEGER, remaining_duration INTEGER NOT NULL DEFAULT 0,
                    deadline_utc TEXT, dependencies_json TEXT NOT NULL DEFAULT '[]'
                );
                INSERT INTO courses VALUES ('CS101', 'OOP', 'GV');
                INSERT INTO tasks (task_id, course_id, title, priority, status, estimated_duration, remaining_duration, deadline_utc, dependencies_json)
                VALUES ('T_HUGE', 'CS101', 'Impossible 20h Task', 1, 'To-do', 1200, 1200, NULL, '[]');
                """
            )
            c_inf.commit()
            c_inf.close()
            ics_ws_c = Path(temp) / 'ics_c'
            ics_ws_c.mkdir()
            infeas_sched = Path(temp) / 'infeas_schedule.json'
            infeas_sched.write_text(json.dumps({
                'fixed_events': [{
                    'id': 'FE_BLOCK_ALL', 'title': 'All Busy',
                    'start_utc_seconds': now_sec, 'end_utc_seconds': now_sec + 3600
                }],
                'study_sessions': []
            }), encoding='utf-8')
            inf_res = run('ics-infeasible', 'completed', 3, extra_args=(
                '--db', str(infeas_db), '--schedule', str(infeas_sched),
                '--planning-end-utc-seconds', str(now_sec + 3600),
                '--workspace', str(ics_ws_c), '--allow-tool', 'ics_exporter'))
            assert 'Infeasible' in inf_res['events'][0]['tool_result']['message'], inf_res['events'][0]
            assert inf_res['events'][1]['tool_result']['success'] is False
            assert 'infeasible' in inf_res['events'][1]['tool_result']['message'].lower(), inf_res['events'][1]
            assert not (ics_ws_c / 'schedule_output.ics').exists()

            # ICSExporter Valid Chain + Two-Session Subtask Persistence (Session A -> Session B)
            two_db = Path(temp) / 'two_sessions.db'
            c2 = sqlite3.connect(two_db)
            c2.executescript(
                """
                CREATE TABLE courses (course_id TEXT PRIMARY KEY, course_name TEXT NOT NULL, lecturer TEXT);
                CREATE TABLE tasks (
                    task_id TEXT PRIMARY KEY, course_id TEXT, title TEXT NOT NULL, description TEXT,
                    priority INTEGER NOT NULL DEFAULT 3, status TEXT NOT NULL DEFAULT 'To-do',
                    estimated_duration INTEGER, actual_duration INTEGER, remaining_duration INTEGER NOT NULL DEFAULT 0,
                    deadline_utc TEXT, dependencies_json TEXT NOT NULL DEFAULT '[]'
                );
                INSERT INTO courses VALUES ('CS202', 'OOP', 'GV');
                INSERT INTO tasks (task_id, course_id, title, priority, status, estimated_duration, remaining_duration, deadline_utc, dependencies_json)
                VALUES ('T_CAP', 'CS202', 'OOP Capstone', 1, 'To-do', 180, 180, NULL, '[]');
                """
            )
            c2.commit()
            c2.close()
            two_ws = Path(temp) / 'two_ws'
            two_ws.mkdir()

            # Session A: task_lookup -> task_decomposer (persists subtasks into SQLite)
            sess_a = run('session-a-decompose', 'completed', 3, extra_args=(
                '--db', str(two_db), '--workspace', str(two_ws),
                '--deny-tool', 'calculator', '--allow-tool', 'task_lookup', '--allow-tool', 'task_decomposer'))
            assert sess_a['events'][0]['tool_result']['success'] is True
            assert sess_a['events'][1]['tool_result']['success'] is True
            dec_json = json.loads(sess_a['events'][1]['tool_result']['message'])
            created_subtask_ids = [st['id'] for st in dec_json['subtasks']]
            assert len(created_subtask_ids) >= 2, dec_json

            # Session B (new process on same SQLite DB): task_lookup -> schedule_solver -> conflict_checker -> ics_exporter
            sess_b = run('r10-ics-valid', 'completed', 5, extra_args=(
                '--db', str(two_db), '--schedule', str(r10_sched),
                '--planning-end-utc-seconds', str(now_sec + 7 * 86400),
                '--workspace', str(two_ws), '--deny-tool', 'calculator', '--allow-tool', 'ics_exporter'))
            assert sess_b['task'] == 'R10' and sess_b['answer'] == 'r10_ics_ok' and sess_b['tool_calls'] == 4
            for idx in range(4):
                assert sess_b['events'][idx]['tool_result']['success'] is True, sess_b['events'][idx]
            lookup_b_ids = {t['id'] for t in json.loads(sess_b['events'][0]['tool_result']['message'])}
            for sid in created_subtask_ids:
                assert sid in lookup_b_ids, f'Subtask {sid} missing in Session B lookup: {lookup_b_ids}'
            solver_b_msg = sess_b['events'][1]['tool_result']['message']
            for sid in created_subtask_ids:
                assert sid in solver_b_msg, f'Subtask {sid} missing in Session B solver output'
            ics_file = two_ws / 'schedule_output.ics'
            assert ics_file.is_file(), 'Expected schedule_output.ics to be created'
            ics_text = ics_file.read_text(encoding='utf-8')
            assert 'BEGIN:VCALENDAR' in ics_text and 'END:VCALENDAR' in ics_text
            assert ics_text.count('BEGIN:VEVENT') >= len(created_subtask_ids)
            for sid in created_subtask_ids:
                assert sid in ics_text, f'Subtask {sid} missing in exported ICS'
            run('budget', 'max_steps_reached', 1, max_steps=1)
            run('repeat', 'loop_detected', 4)
            run('bad-json', 'invalid_decision', 1)
            rep_ok = run('format-repair-ok', 'completed', 3)
            assert rep_ok['answer'] == '32' and rep_ok['tool_calls'] == 1
            assert rep_ok['events'][0]['tool_result'] is None and rep_ok['events'][1]['tool_result']['message'] == '32'
            rep_ex = run('format-repair-exhausted', 'invalid_decision', 2)
            assert rep_ex['tool_calls'] == 0
            rep_after = run('format-repair-no-retry-after-tool', 'invalid_decision', 2)
            assert rep_after['tool_calls'] == 1
            run('llm-error', 'llm_error', 1)
            data = run('recover', 'completed', 3)
            assert data['events'][0]['tool_result']['success'] is False
            assert data['events'][1]['tool_result']['message'] == '32'
            for value in ['0', '-1', '1.5', '100abc']:
                bad = subprocess.run([app, '--agent', '--model', 'complete', '--goal', 'test',
                                      '--max-steps', value], capture_output=True, timeout=5)
                assert bad.returncode == 1
            outcomes.append({'name': 'invalid_cli_budget', 'status': 'PASS'})

            # Strata Bridge mock: verify /api/show + native tool_calls + strict Cell 07 pending invariant
            strata_requests = []

            class StrataBridgeHandler(BaseHTTPRequestHandler):
                def log_message(self, *_):
                    pass

                def _reply(self, code, obj):
                    raw = json.dumps(obj, ensure_ascii=False).encode('utf-8')
                    self.send_response(code)
                    self.send_header('Content-Type', 'application/json; charset=utf-8')
                    self.send_header('Content-Length', str(len(raw)))
                    self.end_headers()
                    self.wfile.write(raw)

                def do_GET(self):
                    if self.path in ('/api/tags', '/api/ps'):
                        self._reply(200, {'models': [{'name': 'qwen4-35b-a3b', 'model': 'qwen4-35b-a3b', 'context_length': 32768}]})
                    else:
                        self._reply(403, {'error': 'Endpoint not allowed'})

                def do_POST(self):
                    body = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
                    if self.path == '/api/show':
                        self._reply(200, {
                            'model': 'qwen4-35b-a3b',
                            'capabilities': ['completion', 'tools'],
                            'model_info': {'context_length': 32768},
                            'provider': 'strata',
                            'upstream_model': 'qwen4-35b-a3b-compact'
                        })
                        return
                    if self.path != '/api/chat':
                        self._reply(403, {'error': 'Endpoint not allowed'})
                        return
                    assert body.get('stream') is False, 'Strata bridge requires stream=false'
                    # Enforce Cell 07 messages_of() pending tool_call_id invariant
                    pending = {}
                    for m in body['messages']:
                        if pending:
                            assert m['role'] == 'tool', f'Missing tool result before {m["role"]}'
                        if m.get('tool_calls'):
                            for tc in m['tool_calls']:
                                pending[tc['id']] = tc['function']['name']
                        if m['role'] == 'tool':
                            cid = m.get('tool_call_id')
                            assert cid in pending, f'Unknown tool_call_id {cid}'
                            del pending[cid]
                    assert not pending, f'Unresolved pending tool calls: {pending}'
                    strata_requests.append(body)
                    if len(strata_requests) == 1:
                        assert body.get('tools'), 'Native tool mode must send tools array'
                        self._reply(200, {
                            'model': 'qwen4-35b-a3b',
                            'done': True,
                            'done_reason': 'tool_calls',
                            'prompt_eval_count': 120,
                            'eval_count': 24,
                            'message': {
                                'role': 'assistant',
                                'content': '',
                                'tool_calls': [{
                                    'id': 'call_strata_1',
                                    'type': 'function',
                                    'function': {'index': 0, 'name': 'calculator', 'arguments': {'expression': '15 * 17'}}
                                }]
                            }
                        })
                    else:
                        tool_msg = body['messages'][-1]
                        assert tool_msg['role'] == 'tool' and tool_msg['tool_call_id'] == 'call_strata_1'
                        assert tool_msg['content'] == '255'
                        self._reply(200, {
                            'model': 'qwen4-35b-a3b',
                            'done': True,
                            'done_reason': 'stop',
                            'prompt_eval_count': 160,
                            'eval_count': 12,
                            'message': {'role': 'assistant', 'content': '15 * 17 = 255'}
                        })

            strata_srv = ThreadingHTTPServer(('127.0.0.1', 0), StrataBridgeHandler)
            strata_thr = threading.Thread(target=strata_srv.serve_forever, daemon=True)
            strata_thr.start()
            try:
                strata_out = Path(temp) / 'strata_native.json'
                clean_env = {k: v for k, v in os.environ.items() if not k.startswith('EDUSCHEDULE_') and k != 'MODEL'}
                clean_env['MODEL'] = 'qwen4-35b-a3b'
                proc = subprocess.run([
                    app, '--agent', '--url', f'http://127.0.0.1:{strata_srv.server_port}',
                    '--tool-mode', 'auto', '--goal', 'Compute 15 * 17', '--output', str(strata_out)
                ], capture_output=True, text=True, timeout=30, env=clean_env)
                assert proc.returncode == 0, f'Strata native CLI failed: {proc.stderr}'
                sdata = json.loads(strata_out.read_text(encoding='utf-8'))
                assert sdata['status'] == 'completed' and sdata['tool_calling_mode'] == 'native'
                assert sdata['model_requested'] == 'qwen4-35b-a3b'
                assert sdata['tool_calls'] == 1 and '255' in sdata['answer']
                assert sdata['events'][0]['tool_result']['message'] == '255'
                outcomes.append({'name': 'strata_bridge_native_tools_and_model_env', 'status': 'PASS'})
            finally:
                strata_srv.shutdown()
                strata_srv.server_close()
                strata_thr.join()
        report = {'task': 'TASK-025', 'mode': 'http_mock', 'passed': len(outcomes),
                  'failed': 0, 'tests': outcomes}
        Path(report_path).write_text(json.dumps(report, indent=2), encoding='utf-8')
        print(json.dumps(report, indent=2))
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
        second_server.shutdown()
        second_server.server_close()
        second_thread.join()


if __name__ == '__main__':
    main()
