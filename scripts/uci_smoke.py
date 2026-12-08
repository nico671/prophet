#!/usr/bin/env python3
"""Exercise the supported UCI protocol paths that local validation relies on."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

from uci_client import UciEngine, UciError


def search(engine: UciEngine, command: str, depth: int, allowed: set[str] | None = None,
           multipv: int | None = None) -> None:
    engine.send(command)
    bestmove, lines = engine.expect(lambda line: line.startswith("bestmove "), "bestmove")
    if not re.fullmatch(r"bestmove [a-h][1-8][a-h][1-8][qrbn]?", bestmove):
        raise UciError(f"malformed {bestmove!r}")
    exact = [line for line in lines if re.match(rf"^info depth {depth} ", line)]
    if not exact:
        raise UciError(f"search did not complete requested depth {depth}")
    if allowed and bestmove.split()[1] not in allowed:
        raise UciError(f"searchmoves was ignored: {bestmove}")
    if multipv:
        ranks = {int(match.group(1)) for line in exact
                 if (match := re.search(r"\bmultipv (\d+)\b", line))}
        if not set(range(1, multipv + 1)).issubset(ranks):
            raise UciError(f"MultiPV {multipv} output incomplete: {exact!r}")


def check_rejected_fen_preserves_position(engine: UciEngine) -> None:
    placement = "7k/8/8/8/8/8/R7/K7"
    cycle = "a2b2 h8g8 b2a2 g8h8"
    position = f"position fen {placement} w - - 0 1 moves " + " ".join([cycle] * 4)
    engine.send("debug on")
    engine.send(position)
    engine.send("printboard")
    _, lines = engine.expect(lambda line: line.startswith("Zobrist Key: "), "initial board")
    # printboard emits eight ranks, a blank line, and six state fields.
    initial_board = lines[-15:]

    for fen in (
        "7k/8/8/8/8/8/7/K7 w - - 0 1",
        "8k/8/8/8/8/8/8/K7 w - - 0 1",
        "7k/8/8/8/8/8/K7 w - - 0 1",
        "7k/8/8/8/8/8/8/K6 w - - 0 1",
        f"{placement} w - - -1 1",
        f"{placement} w - -\t-1 1",
        f"{placement} w - - 0 -1",
        f"{placement} w - - 65536 1",
        f"{placement} w - - 0 65537",
        f"{placement} w - - 0x0 1",
    ):
        engine.send(f"position fen {fen}")
        engine.send("printboard")
        _, lines = engine.expect(lambda line: line.startswith("Zobrist Key: "), "board after FEN")
        if f"info string Failed to parse FEN: {fen}" not in lines:
            raise UciError(f"invalid FEN was accepted: {fen}")
        if lines[-15:] != initial_board:
            raise UciError(f"invalid FEN changed the board or position key: {fen}")

        # The rook endgame is an automatic draw only with the fivefold history.
        engine.send("go depth 1")
        _, lines = engine.expect(lambda line: line.startswith("bestmove "), "repetition search")
        if not any(re.match(r"^info depth 1 .* score cp 0 nodes 0\b", line) for line in lines):
            raise UciError(f"invalid FEN changed the repetition history: {fen}")
    engine.send("debug off")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--engine", required=True, type=Path)
    parser.add_argument("--timeout", type=float, default=30.0)
    args = parser.parse_args()
    engine = UciEngine(args.engine, args.timeout)
    try:
        print("UCI smoke: initialize", flush=True)
        engine.initialize()
        print("UCI smoke: rejected FEN preserves position", flush=True)
        check_rejected_fen_preserves_position(engine)
        print("UCI smoke: fixed-depth search", flush=True)
        engine.send("position startpos moves e2e4 e7e5")
        search(engine, "go depth 2", 2)
        print("UCI smoke: stop infinite search", flush=True)
        engine.send("position startpos")
        engine.send("go infinite")
        engine.send("stop")
        engine.expect(lambda line: line.startswith("bestmove "), "bestmove after stop")
        print("UCI smoke: searchmoves restriction", flush=True)
        engine.send("position startpos")
        search(engine, "go depth 2 searchmoves e2e4 d2d4", 2, {"e2e4", "d2d4"})
        print("UCI smoke: MultiPV", flush=True)
        engine.send("setoption name MultiPV value 2")
        engine.send("position startpos")
        search(engine, "go depth 2", 2, multipv=2)
        engine.quit()
    except UciError as error:
        engine.terminate()
        print(f"UCI smoke failed: {error}", file=sys.stderr)
        return 1
    print("UCI smoke passed", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
