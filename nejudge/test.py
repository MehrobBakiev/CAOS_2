import signal
import sys
from pathlib import Path
import argparse
import subprocess
import typing as tp
import os
import re
import stat
import shlex
import glob
import time
try:
    from functools import cache
except ImportError:
    def cache(func):
        return func
from typing import Optional, Tuple
import difflib
import json
import yaml
import shutil
import resource

nejudge_path = Path(os.path.realpath(__file__)).parent


def check_ban(regex_filter, text, name='common', reason=None) -> bool:
    found = regex_filter.search(text)
    if found:
        descr = f'\nReason: {reason}' if reason else f' ({name.lower()})'
        print(f"Found banned sequence '{found[0].strip()}' by {repr(regex_filter.pattern)}{descr}\n")
        return False
    return True


def check_req(regex_filter, text, name, reason=None) -> bool:
    found = regex_filter.search(text)
    if not found:
        return False
    return True


def extract_solution_without_includes(file: str) -> str:
    lines = []
    with open(file, 'r') as f:
        for i, orig_line in enumerate(f):
            line = orig_line.strip()
            if line.startswith('#include') or line.startswith('#define') or line.startswith('#pragma'):
                continue
            elif line.startswith('#'):
                raise RuntimeError(f'Line markers are not allowed. Bad line {i}: {repr(line)}')
            else:
                lines.append(orig_line)
    return ''.join(lines)


def preprocess(file: str):
    compiler_cmd = 'g++' if file.endswith('.cpp') else 'gcc'  # Not sure if there's any difference
    proc = subprocess.run([compiler_cmd, '-E', '-'], input=extract_solution_without_includes(file).encode(),
                          capture_output=True)
    if proc.returncode != 0:
        print('Preprocessor returned error:')
        try:
            print(proc.stderr.decode())
        except UnicodeError:
            print(proc.stderr)
        exit(1)

    try:
        preprocessed = proc.stdout.decode()
    except UnicodeError:
        print('Source is binary')
        exit(1)

    lines = []
    in_source = False
    source_found = False
    for i, line in enumerate(preprocessed.splitlines(keepends=True)):
        m = re.match(r'# \d+ "(.+?)"', line)
        if m:
            # There still may be multiple <stdin> line markers,
            # e.g. if there are some comment-only lines which are stripped by the preprocessor (but not always?)
            filename = m.group(1)
            if filename == '<stdin>':
                in_source = True
                source_found = True
            else:
                in_source = False
        elif in_source:
            lines.append(line)

    if not source_found:
        raise RuntimeError('<stdin> line markers were not found in preprocessed source:\n'
                           f'\n==========\n{preprocessed}\n==========')
    return ''.join(lines)


@cache
def get_source(source_file: str, use_preprocessor_: bool = True) -> str:
    if use_preprocessor_:
        return preprocess(source_file)
    else:
        with open(source_file, 'r') as f:
            return f.read()


def check(source_file, regex_str, check_func, **extra) -> bool:
    text = get_source(source_file)
    flags = 0
    flags |= re.IGNORECASE
    flags |= re.DOTALL
    regex_filter = re.compile(regex_str, flags)
    try:
        return check_func(regex_filter, text, **extra)
    except Exception as e:
        raise RuntimeError(f'Check failed int file {source_file}') from e


def split_reason(regex: str) -> Tuple[str, Optional[str]]:
    parts = regex.rsplit(';;', 1)
    if len(parts) == 1:
        return parts[0], None
    elif len(parts) != 2:
        raise RuntimeError("Incorrect val " + regex)
    return parts  # type: ignore


def load_legacy_clang_format_file() -> str:
    with open(nejudge_path / '.clang-format-11') as f:
        return json.dumps(yaml.safe_load(f))


def check_clang_format_version(source_file: str, format_file: str) -> tp.List[str]:
    def helper(msg):
        print(f'Clang-format minimal required {required_version}. Suggested 15')
        print('To install on debian run: `apt install clang-format`')
        print()
        print('If default version is lower than required \n'
              '  install specified version that can be found by \n'
              '  `apt-cache search clang-format`')
        print('After installation link this version to clang-format. \n'
              '  For 12: \n'
              '  `ln -s /usr/bin/clang-format-12 /usr/local/bin/clang-format`')
        raise RuntimeError(msg)
    args = ['clang-format', '--version']
    proc = subprocess.run(args, capture_output=True)
    required_version = 11
    suggested_version = 15
    if proc.returncode != 0:
        helper('clang-format is not installed!!!')
    version = re.findall(r'\d+', proc.stdout.decode())
    if not version:
        helper('Unable to parse version from "' + proc.stdout.decode() + '"')
    major = int(version[0])
    if major < required_version:
        helper(f'clang-format version {major} is not supported')
    if major < suggested_version:
        print("WARNING: Use legacy clang-format file.")
        return ['python3', f'{nejudge_path}/tools/run-clang-format.py', '--style', load_legacy_clang_format_file(), source_file]
    return ['python3', f'{nejudge_path}/tools/run-clang-format.py', '--style', f'file:{format_file}', source_file]


def run_clang_format(source_file: str, format_file: str, raise_on_fail: bool = False):
    args = check_clang_format_version(source_file, format_file)
    proc = subprocess.run(args, capture_output=True)
    if proc.returncode == 0:
        return
    print('Clang-format returned error(s):')
    try:
        print(proc.stderr.decode())
    except UnicodeError:
        print(proc.stderr)
    try:
        print(proc.stdout.decode())
    except UnicodeError:
        print(proc.stdout)
    if raise_on_fail:
        raise RuntimeError("Clang-format not passed")
    fix = input('Clang-format is not passed. Fix code? (Y/n)')
    if fix and fix.lower() not in ('y', 'yes'):
        raise RuntimeError("Clang-format not passed")
    args.append('-i')

    st = os.stat(source_file, follow_symlinks=False)
    uid = st.st_uid
    gid = st.st_gid
    mode = stat.S_IMODE(st.st_mode)

    proc = subprocess.run(args, capture_output=True)
    if proc.returncode == 0:
        os.chown(source_file, uid, gid, follow_symlinks=False)
        os.chmod(source_file, mode, follow_symlinks=False)
        return
    raise RuntimeError(f"Unexpected failure while fixing code {proc.returncode}")


def check_style(source_file_wildcard: str, skip_clang_format: bool):
    found = set()

    for source_file in glob.glob(source_file_wildcard):
        if source_file.endswith('.bak') or source_file.endswith('.o') or source_file.endswith('.template'):
            continue
        if not os.path.isfile(source_file):
            print("WARNING:", source_file, "is not valid source file")
            continue
        if not skip_clang_format:
            if source_file.endswith('.c') or source_file.endswith('.cpp') or source_file.endswith('.hpp'):
                clang_format_file = nejudge_path / '.clang-format'
                if clang_format_file.is_file():
                    run_clang_format(source_file, str(clang_format_file))

        regex_checks_passed = True
        regex_filter = os.environ.get('EJ_BAN_BY_REGEX', '')
        if regex_filter:
            regex_filter, reason = split_reason(regex_filter)
            regex_checks_passed &= check(source_file, regex_filter, check_ban, reason=reason)

        for key, value in os.environ.items():
            if key.startswith('EJ_BAN_BY_REGEX_REQ_'):
                value, reason = split_reason(value)
                value = value.replace(' ', r'\s+')
                if check(source_file, value, check_req, name=key[len('EJ_BAN_BY_REGEX_REQ_'):], reason=reason):
                    found.add(key)
            elif key.startswith('EJ_BAN_BY_REGEX_BAN_'):
                value, reason = split_reason(value)
                value = value.replace(' ', r'\s+')
                regex_checks_passed &= check(source_file, value, check_ban, name=key[len('EJ_BAN_BY_REGEX_BAN_'):], reason=reason)
        if not regex_checks_passed:
            raise RuntimeError(f"Regex check failed in file {source_file}")

    for key, value in os.environ.items():
        if key.startswith('EJ_BAN_BY_REGEX_REQ_'):
            if key not in found:
                value, reason = split_reason(value)
                pre_descr = f' {key[len('EJ_BAN_BY_REGEX_REQ_'):].lower()}' if not reason else ''
                post_descr = f'\nReason: {reason}' if reason else ''
                print(f"Did not find required sequence {pre_descr} {repr(value)} {post_descr}\n")
                raise RuntimeError(f"Regex check failed in files {source_file_wildcard}")


def get_child_pid(pid: int) -> int:
    for i in range(10):
        p = subprocess.run(['ps', '--ppid', str(pid), '-o', 'pid='], capture_output=True)
        if p.stdout.strip():
            return int(p.stdout.strip())
        time.sleep(0.1)
    raise RuntimeError(f"No child process of {pid} found")


def check_exit_code(code: int, pat: str) -> bool:
    if pat == '!0':
        return code != 0
    return str(code) == pat


class Initializer:
    def __init__(self, cmd: tp.Optional[str], input_file: Path, correct_file: Path, inf_file: Path, env,
                 run_path: tp.Optional[Path], run_till_end: bool):
        self.cmd = shlex.split(cmd) if cmd else None
        if self.cmd:
            self.cmd[0] = str(Path(self.cmd[0]).absolute())
        self.input_file = input_file
        self.correct_file = correct_file
        self.inf_file = inf_file
        self.env = env
        self.run_path = run_path
        self.original_path: tp.Optional[str] = None
        self.run_till_end = run_till_end
        self.p = None

    def __enter__(self):
        if self.run_path is not None:
            if self.original_path is not None:
                raise RuntimeError('Original path exists')
            self.original_path = os.getcwd()
            os.chdir(str(self.run_path))
        if self.cmd:
            self.p = subprocess.Popen(self.cmd + ['start', str(self.input_file.absolute()),
                                                  str(self.correct_file.absolute()), str(self.inf_file.absolute())],
                                      shell=False, env=self.env)
            if not self.run_till_end:
                self.p.communicate()
                if self.p.returncode != 0:
                    raise RuntimeError(f"Failed to run initializer start {self.p.returncode}")
            else:
                time.sleep(0.1)
        return self

    def __exit__(self, exc_type, exc_val, exc_tb):
        if self.original_path is not None:
            os.chdir(str(self.original_path))
            self.original_path = None
        if self.cmd:
            if not self.run_till_end:
                self.p = subprocess.Popen(self.cmd + ['stop', str(self.input_file.absolute()),
                                                      str(self.correct_file.absolute()), str(self.inf_file.absolute())],
                                          shell=False, env=self.env)
            else:
                try:
                    self.p.send_signal(signal.SIGINT)
                except:
                    pass
            self.p.communicate()
            if not self.run_till_end and self.p.returncode != 0:
                print(f"WARN: Failed to run initializer stop {self.p.returncode}")


def create_run_dir(original: Path, static_copy: bool, dst: Path = Path('run')) -> Path:
    try:
        shutil.rmtree(dst)
    except:
        pass
    if original.exists():
        if not static_copy:
            dst.mkdir()
            for file in os.listdir(original):
                os.symlink((original / file).absolute(), dst / file)
        else:
            shutil.copytree(original, dst)
    else:
        dst.mkdir()
    dst.chmod(0o777)
    return dst.absolute()


def relative_path(run_folder: Path, path: Path) -> str:
    path = path.absolute()
    parent_cnt = 0
    while not path.is_relative_to(run_folder):
        run_folder = run_folder.parent
        parent_cnt += 1
    return '../' * parent_cnt + str(path.relative_to(run_folder))


def fix_command_path(cmd: list[str], run_path: Path, extra_params: list[str], run_valgrind: bool) -> list[str]:
    full_cmd = []
    if run_valgrind:
        full_cmd.append('valgrind')
    any_params = False
    for param in cmd:
        if param.startswith('./'):
            full_cmd.append(relative_path(run_path, Path(param)))
        elif param == 'params':
            full_cmd += [param.replace('\\t', '\t').replace('\\n', '\n') for param in extra_params]
            any_params = True
        else:
            full_cmd.append(param)
    if not any_params:
        full_cmd += [param.replace('\\t', '\t').replace('\\n', '\n') for param in extra_params]
    return full_cmd


def res_checker(test: str, res: bytes, ans: Path, checker: str):
    with open(ans, 'rb') as expected:
        to_cmp = expected.read()
    if checker == 'cmp':
        diff = list(difflib.diff_bytes(difflib.unified_diff, to_cmp.split(b'\n'), res.split(b'\n')))
        if diff:
            for line in diff:
                sys.stdout.write(line.decode(errors='replace'))
                if not line.endswith(b'\n'):
                    print()
            raise RuntimeError(f"Output missmatched on test {test}. Check \"output\" file")
    elif checker == 'sorted-lines':
        diff = list(difflib.diff_bytes(difflib.unified_diff, sorted(to_cmp.strip().split(b'\n')), sorted(res.strip().split(b'\n'))))
        if diff:
            for line in diff:
                sys.stdout.write(line.decode(errors='replace'))
                if not line.endswith(b'\n'):
                    print()
            raise RuntimeError(f"Output missmatched on test {test}. Check \"output\" file")
    elif checker == 'cmp-double':
        def parse_double(data: bytes) -> float:
            res = data.decode().strip()
            if res.startswith('0x') or res.startswith('-0x'):
                return float.fromhex(res)
            return float(res)
        eps = float(os.environ.get('EPS', 0))
        res_l = res.strip().split(b'\n')
        ans_l = to_cmp.strip().split(b'\n')
        if len(res_l) != len(ans_l):
            raise RuntimeError(f'Expected {len(res_l)} doubles, found {len(ans_l)}')
        for res_s, ans_s in zip(res_l, ans_l):
            res_f = parse_double(res_s)
            ans_f = parse_double(ans_s)
            if abs(res_f - ans_f) > eps:
                raise RuntimeError(f'{res_f} != {ans_f} for EPS={eps}')
    elif checker == 'ignore-spaces':
        res_s = res.decode().split()
        cmp_s = to_cmp.decode().split()
        if res_s != cmp_s:
            raise RuntimeError(f"Output missmatched on test {test}. Check \"output\" file")
    elif checker == 'ignore':
        return
    else:
        raise RuntimeError("Unknown checker " + checker)


def kill_solution_process(p: subprocess.Popen):
    if p.poll() is None:
        try:
            os.killpg(p.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
    try:
        p.wait(timeout=1)
    except subprocess.TimeoutExpired:
        pass


def terminate_process(p: subprocess.Popen):
    if p.poll() is None:
        try:
            p.terminate()
        except ProcessLookupError:
            pass


def run_solution(input_file: Path, correct_file: Path, inf_file: Path, cmd: str, params: str,
                 output_file: tp.Optional[str], env_add: tp.Optional[tp.Dict[str, str]],
                 interactor: tp.Optional[str], initializer: tp.Optional[str], user: tp.Optional[str],
                 meta: tp.Dict[str, tp.Any], is_pipeline: bool, dirent: Path, static_copy: bool, input_filename: str,
                 checker: str, may_fail_local: list[str], skip_tests: bool, run_initializer_till_end: bool,
                 run_valgrind: bool) -> bytes:
    test = input_file
    input_file = input_file.absolute()
    correct_file = correct_file.absolute()
    inf_file = inf_file.absolute()
    res = None

    run_path = create_run_dir(dirent, static_copy)
    params = params.replace(input_filename, relative_path(run_path, input_file))
    if meta.get('enable_subst', False):
        params = params.replace('${problem.problem_dir}', os.getcwd())
    cmd = cmd.replace(input_filename, relative_path(run_path, input_file))

    cmd = cmd.replace('test_name', 'tests/' + input_file.name.removesuffix('.dat'))
    if meta.get('disable_valgrind', False):
        run_valgrind = False
    full_cmd = fix_command_path(shlex.split(cmd), run_path, shlex.split(params), run_valgrind)
    print(shlex.join(full_cmd), flush=True)
    env = os.environ.copy()
    if env_add:
        if meta.get('enable_subst', False):
            env.update((key, val.replace('${problem.problem_dir}', os.getcwd())) for key, val in env_add.items())
        else:
            env.update(env_add)
    env.pop('EJ_SCORE_FILE', None)
    env.pop('EJ_PARTIAL_SCORE', None)
    real_time_limit = meta.get('real_time_limit', float(os.environ.get('EJUDGE_REAL_TIME_LIMIT_MS', 1000.)) / 1000)
    time_limit = meta.get('time_limit', float(os.environ.get('EJUDGE_TIME_LIMIT_MS', 1000.)) / 1000)
    timeout = real_time_limit if is_pipeline else None
    before_real_time = time.time()
    before_cpu_times = os.times()
    if interactor:
        interactor = Path(interactor).absolute()
    if checker.startswith('./'):
        checker = Path(checker).absolute()
    popen_args = {
        'stdin': subprocess.PIPE,
        'stdout': subprocess.PIPE,
        'start_new_session': True,  # Isolate process
        'env': env,
    }
    if is_pipeline:
        def parse_num(s: str | int) -> int:
            if isinstance(s, int):
                return s
            if s.endswith('K'):
                return int(s[:-1]) * 1024
            if s.endswith('M'):
                return int(s[:-1]) * 1024 * 1024
            if s.endswith('G'):
                return int(s[:-1]) * 1024 * 1024 * 1024
            return int(s)
        limit_names = {
            'max_process_count': resource.RLIMIT_NPROC,
            'max_open_file_count': resource.RLIMIT_NOFILE,
            'max_vm_size': resource.RLIMIT_AS,
            'max_rss_size': resource.RLIMIT_RSS,
        }
        limits: dict[int, int] = {
            rlimit: parse_num(meta[name])
            for name, rlimit in limit_names.items()
            if meta.get(name, None) is not None
        }
        if limits:
            def preexec_fn():
                for rlimit, limit in limits.items():
                    old = resource.getrlimit(rlimit)
                    resource.setrlimit(rlimit, (limit, limit))
                    if rlimit != resource.RLIMIT_NPROC or limit != 50:
                        print(f'Changed rlimit {rlimit} from {old} to {resource.getrlimit(rlimit)}', file=sys.stderr)

                if user:
                    import pwd
                    pw = pwd.getpwnam(user)
                    os.setgroups([])
                    os.setgid(pw.pw_gid)
                    os.setuid(pw.pw_uid)
                    os.umask(0o000)

            popen_args['preexec_fn'] = preexec_fn
    if meta.get('check_stderr', False):
        print('Use stderr instead of stdout')
        popen_args['stderr'] = popen_args.pop('stdout')
    with Initializer(initializer, input_file, correct_file, inf_file, env, run_path, run_till_end=run_initializer_till_end):
        if interactor:
            p = subprocess.Popen(full_cmd, **popen_args)
            try:
                pid = p.pid
                int_cmd = [relative_path(run_path, interactor), str(input_file),
                           'output', str(correct_file),
                           str(pid), str(inf_file) if inf_file.is_file() else '']
                print(shlex.join(int_cmd), flush=True)
                interactor_env = env.copy()
                interactor_env.update(meta.get('interactor_env', {}))
                i = subprocess.Popen(int_cmd, stdin=p.stdout.fileno(),
                                     stdout=p.stderr.fileno() if meta.get('check_stderr', False) else p.stdin.fileno(),
                                     shell=False, env=interactor_env)
                try:
                    p.stdout.close()
                    p.stdin.close()
                    try:
                        p.wait(timeout=timeout)
                        remaining_timeout = None
                        if timeout is not None:
                            remaining_timeout = max(0, real_time_limit - (time.time() - before_real_time))
                        i.wait(timeout=remaining_timeout)
                    except subprocess.TimeoutExpired:
                        kill_solution_process(p)
                        terminate_process(i)
                        try:
                            i.wait(timeout=1)
                        except subprocess.TimeoutExpired:
                            pass
                        raise RuntimeError(f'Real time limit exceed: {time.time() - before_real_time} > {real_time_limit} secs')
                    if i.returncode != 0:
                        if str(test) not in may_fail_local:
                            if os.path.isfile('output'):
                                with open('output', 'rb') as f:
                                    print(f.read().decode(errors='replace'))
                                print()
                            raise RuntimeError(f'Interactor failed with code {i.returncode} on test {input_file}')
                    with open('output', 'rb') as f:
                        res = f.read()
                finally:
                    terminate_process(i)
            finally:
                terminate_process(p)
        else:
            with open(input_file) as fin:
                popen_args['stdin'] = fin
                p = subprocess.Popen(full_cmd, **popen_args)
                try:
                    try:
                        res, err = p.communicate(timeout=timeout)
                    except subprocess.TimeoutExpired:
                        kill_solution_process(p)
                        res, err = p.communicate()
                        raise RuntimeError(f'Real time limit exceed: {time.time() - before_real_time} > {real_time_limit} secs')
                    if meta.get('check_stderr', False):
                        res = err
                finally:
                    terminate_process(p)
        if not check_exit_code(p.returncode, meta.get('exit_code', '0')):
            if str(test) not in may_fail_local:
                print(res)
                raise RuntimeError(f'Solution failed with code {p.returncode} on test {input_file}, expected: {meta.get("exit_code", "0")}')
            print(f'Solution failed with code {p.returncode} on test {input_file}, expected: {meta.get("exit_code", "0")}')
            print('May fail local. Skipped')
        if not skip_tests:
            if isinstance(checker, Path):
                if output_file:
                    if res:
                        raise RuntimeError(f'Unsupported')
                else:
                    output_file = 'fake-output.txt'
                    with open(output_file, 'wb') as f:
                        f.write(res)
                checker_cmd = [str(checker), str(input_file), output_file, str(correct_file), str(p.returncode)]
                print(shlex.join(checker_cmd))
                p = subprocess.run(checker_cmd, encoding='utf-8', input='')
                if p.returncode != 0:
                    if str(test) not in may_fail_local:
                        raise RuntimeError(f"Test {test} failed")
                    print(f"Test {test} skipped")
            else:
                if output_file:
                    if res:
                        raise RuntimeError(f'Unexpected output on test {input_file}')
                    with open(output_file, 'rb') as f:
                        res = f.read()
                try:
                    res_checker(str(test), res, correct_file, checker)
                except:
                    if str(test) in may_fail_local:
                        print(f"Test {test} skipped")
                    else:
                        with open('output', 'wb') as f:
                            f.write(res)
                        raise
        else:
            if output_file:
                if res:
                    raise RuntimeError(f'Unexpected output on test {input_file}')
                with open(output_file, 'rb') as f:
                    res = f.read()
        if output_file:
            os.remove(output_file)

    after_real_time = time.time()
    after_cpu_times = os.times()
    real_time = after_real_time - before_real_time
    if real_time > real_time_limit:
        if is_pipeline:
            raise RuntimeError(f'Real time limit exceed: {real_time} > {real_time_limit} secs')
        else:
            print('ERROR:', f'Real time limit exceed: {real_time} > {real_time_limit} secs')
    cpu_time = after_cpu_times.children_user - before_cpu_times.children_user
    if cpu_time > time_limit:
        if is_pipeline:
            raise RuntimeError(f'Time limit exceed: {cpu_time} > {time_limit} secs')
        else:
            print('ERROR:', f'Time limit exceed: {cpu_time} > {time_limit} secs')
    return res


def parse_inf_file(f):
    res = {
        'max_process_count': 50,
    }  # type: dict[str, tp.Any]

    flags = {'enable_subst', 'check_stderr', 'disable_valgrind'}

    def parse_env(val: str, env: dict):
        if not val or val.isspace():
            return
        if val[0] == '"':
            eq = val.find('=')
            if not eq:
                raise RuntimeError("Unsupported env " + repr(val))
            if val[-1] != '"':
                raise RuntimeError("Unsupported env " + repr(val))
            env[val[1: eq]] = val[eq + 1: -1]
            return
        values = val.split()
        for val in values:
            eq = val.find('=')
            if not eq:
                raise RuntimeError("Unsupported env " + repr(val))
            env[val[:eq]] = val[eq + 1:]

    def parse_param(key: str, val: tp.Any):
        if key in flags:
            if not isinstance(val, bool):
                try:
                    val = bool(int(val))
                except Exception as e:
                    raise RuntimeError(f'Unsupported flag {key}="{val}"') from e
            res[key] = val
        elif key == 'params':
            if key in res:
                raise RuntimeError("Duplicated params")
            res[key] = val
        elif key == 'environ' or key == 'compiler_env':
            key = 'environ'
            if not key in res:
                res[key] = {}
            parse_env(val, res[key])
        elif key == 'interactor_env':
            if key not in res:
                res[key] = {}
            parse_env(val, res[key])
        elif key == 'comment':
            pass
        elif key == 'time_limit_ms':
            res['time_limit'] = int(val) / 1000
        elif key == 'real_time_limit_ms':
            res['real_time_limit'] = int(val) / 1000
        elif key == 'exit_code':
            if key in res:
                raise RuntimeError("Duplicated params")
            res[key] = val
        elif key == 'max_process_count' or key == 'max_open_file_count' or key == 'max_vm_size' or key == 'max_rss_size':
            res[key] = val
        else:
            raise RuntimeError(f"Unknown inf param {key} = {val}")

    for name, val in os.environ.items():
        if name.startswith('EJ_META_ENV'):
            key = 'environ'
            if not key in res:
                res[key] = {}
            parse_env(val, res[key])
        elif name.startswith('EJ_META_'):
            parse_param(name.removeprefix('EJ_META_').lower(), val)

    for line in f.readlines():
        if not line.strip():
            continue
        if ' = ' in line:
            key, val = line.split(' = ', maxsplit=1)
            val = val.strip()
            parse_param(key, val)
        elif line.endswith(' =\n'):
            continue
        elif line.strip() in flags:
            parse_param(line.strip(), True)
        else:
            raise RuntimeError(f"Unknown param '{line.strip()}'")
    return res


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--prepare-answers', action='store_true')
    parser.add_argument('--output-file', required=False)
    parser.add_argument('--source-file', nargs='+', default=['solution.*'])
    parser.add_argument('--run-cmd', default='./solution')
    parser.add_argument('--checker', default='cmp')
    parser.add_argument('--interactor', required=False)
    parser.add_argument('--initializer', required=False)
    parser.add_argument('--initializer-run-till-end', action='store_true')
    parser.add_argument('--valgrind', action='store_true')
    parser.add_argument('--may-fail-local', nargs='+', default=[])
    parser.add_argument('--user', required=False)
    parser.add_argument('--input-filename', default='input.txt')
    parser.add_argument('--static-copy', action='store_true')
    parser.add_argument('--force-check-style', action='store_true')
    args = parser.parse_args()

    is_pipeline = bool(os.environ.get('GITLAB_CI', None))
    retests_amount = int(os.environ.get('EJ_RETESTS_AMOUNT', 1))
    args.force_check_style = os.environ.get('NEJUDGE_FORCE_CHECK_STYLE', None) == "1"

    partial_score = os.environ.get('EJ_PARTIAL_SCORE') == "1" and not args.prepare_answers
    score_file = os.environ.get('EJ_SCORE_FILE')

    if is_pipeline:
        args.may_fail_local = []
    else:
        args.user = None

    for source_file in args.source_file:
        check_style(source_file, not (args.force_check_style or not is_pipeline))

    all_tests = sorted(Path('tests').glob('*.dat'))
    if not all_tests:
        raise RuntimeError('No tests found')

    failed_tests: set[str] = set()

    for cnt in range(retests_amount):
        print(f"Trying tests #{cnt}")
        for test in all_tests:
            inf = Path(str(test).removesuffix('.dat') + '.inf')
            ans = Path(str(test).removesuffix('.dat') + '.ans')
            dirent = Path(str(test).removesuffix('.dat') + '.dir')
            static = Path('static')
            if static.is_dir():
                if dirent.is_dir():
                    raise RuntimeError("Unsupported")
                dirent = static

            meta = {}
            if inf.is_file():
                with open(inf) as f:
                    meta = parse_inf_file(f)
            if not ans.is_file() and not args.prepare_answers:
                raise RuntimeError("No answer for test " + test.name)
            try:
                res = run_solution(test, ans, inf, args.run_cmd, meta.get('params', ''), args.output_file, meta.get('environ'),
                                   args.interactor, args.initializer, args.user, meta, is_pipeline, dirent, args.static_copy,
                                   args.input_filename, args.checker, args.may_fail_local, skip_tests=args.prepare_answers,
                                   run_initializer_till_end=args.initializer_run_till_end, run_valgrind=args.valgrind)
            except RuntimeError as e:
                if not partial_score:
                    raise
                print(f"Test {test} failed: {e}")
                failed_tests.add(str(test))
                continue
            if args.prepare_answers:
                with open(ans, 'wb') as fout:
                    fout.write(res)

    if partial_score:
        total = len(all_tests)
        passed = total - len(failed_tests)
        score = passed / total if total else 0.0
        print(f"Partial scoring: {passed}/{total} tests passed (score {score:.4f})")
        if score_file:
            with open(score_file, 'w') as f:
                json.dump({'passed': passed, 'total': total, 'score': score}, f)
        return

    print("All tests passed")


if __name__ == '__main__':
    main()
