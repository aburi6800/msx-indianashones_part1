#!/usr/bin/env python3
"""Convert MSX BASIC PLAY MML to aburi6800 msx-PSGSoundDriver track data.

Prototype converter covering the MML subset used by INDIANA SHONES:
  T<tempo> L<length> O<octave> V<volume> notes A-G with #/+/-,
  R rests, dotted lengths, < > octave shift.
S<shape>/M<period> hardware-envelope commands are approximated with
per-frame volume steps (the driver has no envelope support); only the
decaying shape 0 used by INDIANA SHONES is modelled.

Input is either PLAY statements extracted from a .bas file (line range)
or raw MML strings given per track with --track.

Octave mapping: MSX BASIC O4A = 440Hz and the driver's tone table
also has A440 at o4 (note 45, period 254 with the 1.79MHz PSG clock).
So note = (octave-1)*12 + semitone.

Lengths are converted to 60fps frames with exact rational arithmetic and
cumulative rounding per track, so parallel tracks stay in sync.
"""

from __future__ import annotations

import argparse
import re
import sys
from fractions import Fraction

SEMITONES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
FPS = 60


def round_half_up(value: Fraction) -> int:
    return (value + Fraction(1, 2)).numerator // (value + Fraction(1, 2)).denominator


class ChannelState:
    def __init__(self) -> None:
        self.tempo = 120
        self.length = 4        # default note length denominator
        self.octave = 4
        self.volume = 8
        self.envelope_shape: int | None = None
        self.envelope_period = 255
        self.position = Fraction(0)  # in frames, exact


class TrackBuilder:
    """Builds one driver track: list of bytes plus exact duration."""

    def __init__(self) -> None:
        self.data: list[int] = [217, 0b10]  # mixing: tone on, noise off
        self.emitted_volume: int | None = None
        self.state = ChannelState()
        self.notes = 0

    def _emit_volume(self, volume: int) -> None:
        if self.emitted_volume != volume:
            self.data.append(200 + volume)
            self.emitted_volume = volume

    def _emit_note(self, note: int, frames: int) -> None:
        while frames > 255:
            self.data += [note, 255]
            frames -= 255
        self.data += [note, frames]
        self.notes += 1

    def add_tone(self, note: int | None, length_denominator: int, dots: int) -> None:
        """note=None means rest."""
        st = self.state
        quarter_frames = Fraction(60 * FPS, st.tempo)
        duration = quarter_frames * Fraction(4, length_denominator)
        dot_add = duration
        for _ in range(dots):
            dot_add /= 2
            duration += dot_add
        start = round_half_up(st.position)
        st.position += duration
        frames = round_half_up(st.position) - start
        if frames < 1:
            frames = 1
        if note is None:
            self._emit_volume(0)
            self._emit_note(0, frames)
            self.emitted_volume = None  # force re-emit on next tone
        elif not 0 <= note <= 95:
            raise ValueError(f"note number {note} out of driver range 0-95")
        elif st.envelope_shape is not None:
            self._emit_envelope_note(note, frames)
        else:
            self._emit_volume(st.volume)
            self._emit_note(note, frames)

    def _emit_envelope_note(self, note: int, frames: int) -> None:
        """Approximate PSG envelope shape 0 (decay to silence) with
        one-frame volume steps.  Envelope cycle = period * 256 PSG
        clocks (1.79MHz); volume falls 15 -> 0 over one cycle."""
        st = self.state
        cycle_frames = st.envelope_period * 256 * FPS / 1789772.5
        for i in range(frames):
            frac = i / cycle_frames if cycle_frames > 0 else 1.0
            volume = max(0, round(15 * (1.0 - frac)))
            self._emit_volume(volume)
            self._emit_note(note, 1)
        self.emitted_volume = None  # envelope retriggers per note

    @property
    def total_frames(self) -> int:
        return round_half_up(self.state.position)


TOKEN_RE = re.compile(
    r"""
    (?P<cmd>[TLOVSM<>])\s*(?P<cmdnum>\d*)
  | (?P<note>[A-GR])\s*(?P<acc>[#+\-])?\s*(?P<len>\d*)\s*(?P<dots>\.*)
    """,
    re.VERBOSE,
)


def parse_mml(mml: str, track: TrackBuilder, warnings: list[str]) -> None:
    pos = 0
    text = mml.upper()
    while pos < len(text):
        if text[pos].isspace():
            pos += 1
            continue
        m = TOKEN_RE.match(text, pos)
        if not m:
            raise ValueError(f"cannot parse MML at {mml[pos:pos + 12]!r} in {mml!r}")
        pos = m.end()
        st = track.state
        if m.group("cmd"):
            cmd, num = m.group("cmd"), m.group("cmdnum")
            if cmd == "<":
                st.octave -= 1
            elif cmd == ">":
                st.octave += 1
            elif cmd in ("S", "M"):
                if not num:
                    raise ValueError(f"{cmd} needs a number in {mml!r}")
                if cmd == "S":
                    st.envelope_shape = int(num)
                    if st.envelope_shape != 0:
                        warnings.append(
                            f"envelope shape {num} approximated as shape 0 decay")
                else:
                    st.envelope_period = int(num)
            else:
                if not num:
                    raise ValueError(f"{cmd} needs a number in {mml!r}")
                value = int(num)
                if cmd == "T":
                    st.tempo = value
                elif cmd == "L":
                    st.length = value
                elif cmd == "O":
                    st.octave = value
                elif cmd == "V":
                    if not 0 <= value <= 15:
                        raise ValueError(f"volume {value} out of range 0-15")
                    st.volume = value
                    st.envelope_shape = None  # V cancels envelope
        else:
            name = m.group("note")
            length = int(m.group("len")) if m.group("len") else st.length
            dots = len(m.group("dots"))
            if name == "R":
                track.add_tone(None, length, dots)
            else:
                semitone = SEMITONES[name]
                acc = m.group("acc")
                if acc in ("#", "+", "/"):
                    semitone += 1
                elif acc == "-":
                    semitone -= 1
                note = (st.octave - 1) * 12 + semitone
                track.add_tone(note, length, dots)


def _eval_string_expr(expr: str, variables: dict[str, str]) -> str | None:
    """Evaluate a BASIC string expression of literals, variables
    and + concatenation, e.g. "O4L8"+A$+A$.  None if unsupported."""
    parts: list[str] = []
    for term in expr.split("+"):
        term = term.strip()
        m = re.fullmatch(r'"([^"]*)"', term)
        if m:
            parts.append(m.group(1))
        elif re.fullmatch(r"[A-Za-z][A-Za-z0-9]*\$", term):
            if term.upper() not in variables:
                return None
            parts.append(variables[term.upper()])
        else:
            return None
    return "".join(parts)


def extract_play_statements(bas_text: str, line_from: int, line_to: int) -> list[list[str]]:
    """Return PLAY statements in the line range, each a list of channel MMLs.

    String variable assignments (A$="...") anywhere in the file are
    collected first, so PLAY arguments may concatenate literals and
    variables: PLAY "O4L8"+A$+A$, "O3L8"+A$+A$
    """
    variables: dict[str, str] = {}
    lines: list[tuple[int, str]] = []
    for raw in bas_text.splitlines():
        m = re.match(r"\s*(\d+)\s+(.*)", raw)
        if not m:
            continue
        lines.append((int(m.group(1)), m.group(2)))
    for _lineno, body in lines:
        for assign in re.finditer(
                r'([A-Za-z][A-Za-z0-9]*\$)\s*=\s*("[^"]*"(?:\s*\+\s*(?:"[^"]*"|[A-Za-z][A-Za-z0-9]*\$))*)',
                body):
            value = _eval_string_expr(assign.group(2), variables)
            if value is not None:
                variables[assign.group(1).upper()] = value

    statements: list[list[str]] = []
    for lineno, body in lines:
        if not line_from <= lineno <= line_to:
            continue
        for play in re.finditer(r"PLAY\s+([^:]+)", body, re.IGNORECASE):
            channels: list[str] = []
            for expr in play.group(1).split(","):
                value = _eval_string_expr(expr, variables)
                if value is None:
                    channels = []
                    break
                channels.append(value)
            if channels:
                statements.append(channels)
    return statements


def convert(statements: list[list[str]], warnings: list[str]) -> list[TrackBuilder]:
    n_tracks = max((len(s) for s in statements), default=0)
    tracks = [TrackBuilder() for _ in range(n_tracks)]
    for channels in statements:
        for i, mml in enumerate(channels):
            parse_mml(mml, tracks[i], warnings)
    return tracks


def emit_asm(label: str, tracks: list[TrackBuilder], priority: int, loop: bool) -> str:
    lines = [
        f"; Generated by mml2psgdrv.py - do not edit by hand.",
        f"SECTION rodata_user",
        f"PUBLIC _{label}",
        f"PUBLIC {label}",
        f"_{label}:",
        f"{label}:",
        f"    DB {priority}  ; priority",
    ]
    for i in range(3):
        if i < len(tracks):
            lines.append(f"    DW {label}_trk{i + 1}")
        else:
            lines.append("    DW 0")
    for i, track in enumerate(tracks):
        data = track.data + [254 if loop else 255]
        lines.append(f"{label}_trk{i + 1}:")
        for j in range(0, len(data), 16):
            chunk = ", ".join(str(b) for b in data[j:j + 16])
            lines.append(f"    DB {chunk}")
    return "\n".join(lines) + "\n"


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--bas", help="MSX BASIC source file to extract PLAY from")
    ap.add_argument("--lines", help="line range in --bas, e.g. 8510-8540")
    ap.add_argument("--track", action="append", default=[],
                    help="raw MML for one track (repeat per track)")
    ap.add_argument("--label", required=True, help="asm label for the song data")
    ap.add_argument("--priority", type=int, default=0)
    ap.add_argument("--loop", action="store_true", help="loop instead of stopping")
    ap.add_argument("-o", "--output", help="output .asm path (default: stdout)")
    args = ap.parse_args(argv)

    warnings: list[str] = []
    if args.bas:
        if not args.lines:
            ap.error("--bas needs --lines")
        line_from, line_to = (int(x) for x in args.lines.split("-", 1))
        with open(args.bas, encoding="utf-8", errors="replace") as f:
            statements = extract_play_statements(f.read(), line_from, line_to)
        if not statements:
            print(f"no PLAY statements in lines {args.lines}", file=sys.stderr)
            return 1
    elif args.track:
        statements = [[mml] for mml in args.track]
        # --track gives whole tracks, not sequential statements: transpose
        statements = [args.track]
    else:
        ap.error("give --bas/--lines or --track")

    tracks = convert(statements, warnings)
    for w in sorted(set(warnings)):
        print(f"warning: {w}", file=sys.stderr)
    for i, track in enumerate(tracks):
        print(f"track {i + 1}: {track.notes} notes, "
              f"{track.total_frames} frames ({track.total_frames / FPS:.2f}s), "
              f"{len(track.data) + 1} bytes", file=sys.stderr)

    asm = emit_asm(args.label, tracks, args.priority, args.loop)
    if args.output:
        with open(args.output, "w", encoding="utf-8") as f:
            f.write(asm)
    else:
        sys.stdout.write(asm)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
