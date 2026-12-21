#!/usr/bin/env python3
"""Plain single-process multi-thread Soar scaling demo.

Spins up multiple worker threads inside ONE OS process. Each worker thread
creates an embedded listenerless Soar kernel (CreateKernelInCurrentThread,
port=0) hosting multiple independent agents running the unit-test Towers of
Hanoi agent via staggered RunSelf() slices (not synchronized across agents).
"""

import argparse
import os
import sys
import threading
import time
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_AGENT = (
    REPO_ROOT
    / "UnitTests"
    / "SoarTestAgents"
    / "FunctionalTests_testTowersOfHanoiFast.soar"
)


def import_soar_sml(build_dir: str | None):
    candidates = [Path(build_dir)] if build_dir else [REPO_ROOT / "out"]
    for directory in candidates:
        if directory.is_dir():
            sys.path.insert(0, str(directory))
            if hasattr(os, "add_dll_directory"):
                os.add_dll_directory(str(directory))
    import Python_sml_ClientInterface as sml  # type: ignore

    return sml


def run_trial(sml, rules: str, num_threads: int, agents_per_thread: int) -> tuple[float, int]:
    start_barrier = threading.Barrier(num_threads + 1)
    done_barrier = threading.Barrier(num_threads + 1)
    decisions_per_worker = [0] * num_threads
    errors: list[str] = []

    def worker(tid: int) -> None:
        kernel = sml.Kernel.CreateKernelInCurrentThread(True, 0)
        if kernel.HadError():
            errors.append(f"thread {tid}: {kernel.GetLastErrorDescription()}")
            start_barrier.wait()
            done_barrier.wait()
            return

        agents = []
        for idx in range(agents_per_thread):
            ag = kernel.CreateAgent(f"agent_{idx}")
            ag.SetOutputLinkChangeTracking(False)
            ag.ExecuteCommandLine("watch 0")
            ag.ExecuteCommandLine(rules)
            if not ag.GetLastCommandLineResult():
                errors.append(f"thread {tid} agent_{idx}: failed to load rules")
            agents.append(ag)

        start_barrier.wait()

        # Step agents independently on staggered slices until each halts
        for idx, ag in enumerate(agents):
            ag.RunSelf(13 * (idx + 1) + tid)
        for ag in agents:
            ag.RunSelfForever()

        done_barrier.wait()

        total_dcs = 0
        stats = sml.ClientAnalyzedXML()
        for idx, ag in enumerate(agents):
            ag.ExecuteCommandLineXML("stats", stats)
            dcs = stats.GetArgInt(sml.sml_Names.kParamStatsCycleCountDecision, -1)
            if dcs <= 0:
                errors.append(f"thread {tid} agent_{idx}: unexpected decision count {dcs}")
            total_dcs += dcs

        decisions_per_worker[tid] = total_dcs
        kernel.Shutdown()

    threads = [threading.Thread(target=worker, args=(t,)) for t in range(num_threads)]
    for th in threads:
        th.start()

    start_barrier.wait()
    t0 = time.perf_counter()
    done_barrier.wait()
    elapsed = time.perf_counter() - t0

    for th in threads:
        th.join()

    if errors:
        raise RuntimeError("; ".join(errors))
    return elapsed, sum(decisions_per_worker)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", default=None, help="Directory containing Soar SML Python bindings")
    parser.add_argument("--agent-file", type=Path, default=DEFAULT_AGENT, help="Single-file .soar agent to run")
    parser.add_argument("--total-agents", type=int, default=32, help="Total independent agents per trial")
    parser.add_argument("--threads", type=int, nargs="+", default=[1, 2, 4, 8], help="Worker thread counts to test")
    args = parser.parse_args()

    sml = import_soar_sml(args.build_dir)
    rules = args.agent_file.read_text(encoding="utf-8")

    print(f"PID {os.getpid()} | Agent: {args.agent_file.name} | Total independent agents: {args.total_agents}")
    print(f"{'Threads':>7}  {'Agents/Thr':>10}  {'Total DCs':>11}  {'Wall (s)':>9}  {'DCs/sec':>12}  {'Speedup':>8}")
    print("-" * 67)

    base_elapsed = None
    for nthreads in args.threads:
        if args.total_agents % nthreads != 0:
            continue
        per_thread = args.total_agents // nthreads
        elapsed, total_dcs = run_trial(sml, rules, nthreads, per_thread)
        if base_elapsed is None:
            base_elapsed = elapsed
        speedup = base_elapsed / elapsed if elapsed > 0 else 0.0
        print(
            f"{nthreads:>7d}  {per_thread:>10d}  {total_dcs:>11,d}  "
            f"{elapsed:>9.3f}  {total_dcs / elapsed:>12,.0f}  {speedup:>7.2f}x"
        )


if __name__ == "__main__":
    main()
