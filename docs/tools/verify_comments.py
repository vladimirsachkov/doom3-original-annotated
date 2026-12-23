#!/usr/bin/env python3
"""
Verify that a C/C++ file changed only by comments/whitespace (and BOM).

[EN] Strips comments from the working-tree file and from the same file in a git
     revision (default: HEAD), then compares the resulting lines token by token.
     Strings and character literals are treated as single tokens, so comment
     markers inside them (like "http://") are not confused with comments.
[RU] Удаляет комментарии из файла в рабочей копии и из того же файла в ревизии
     git (по умолчанию HEAD), затем сравнивает получившиеся строки токен-в-токен.
     Строки и символьные литералы считаются одним токеном, поэтому "//" внутри
     строки (например, "http://") не путается с комментарием.

Usage / Использование:
    python docs/tools/verify_comments.py                 # all modified *.h/*.cpp vs HEAD
    python docs/tools/verify_comments.py <files...>      # check specific files
    python docs/tools/verify_comments.py --rev <rev>     # compare working tree with <rev>
    python docs/tools/verify_comments.py --range A B     # compare two git revisions

Exit code 0 = code is identical (only comments/whitespace/BOM changed),
exit code 1 = code tokens differ or a file is missing in the base revision.
"""

import argparse
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
CODE_SUFFIXES = {".h", ".cpp", ".c", ".hpp", ".inl"}

# Tokenizer for C/C++ after comments have been stripped.
TOKEN_RE = re.compile(
    r"""
    "(?:\\.|[^"\\])*"          # string literal
  | '(?:\\.|[^'\\])*'          # character literal
  | [A-Za-z_][A-Za-z_0-9]*     # identifier / keyword
  | (?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?[A-Za-z0-9_]*   # number
  | >>=|<<=|->\*|\.\.\.|::|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=
  | \#\#                     # preprocessor token pasting
  | \S                       # any other single non-space character
    """,
    re.VERBOSE,
)


def strip_comments(text: str) -> str:
    """Remove // and /* */ comments, keeping strings, chars and newlines intact."""
    out = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            i += 2
            while i < n and text[i] not in "\r\n":
                i += 1
            continue
        if c == "/" and i + 1 < n and text[i + 1] == "*":
            i += 2
            out.append(" ")
            while i + 1 < n and not (text[i] == "*" and text[i + 1] == "/"):
                if text[i] == "\n":
                    out.append("\n")
                i += 1
            i = min(i + 2, n)
            continue
        if c in ('"', "'"):
            quote = c
            out.append(c)
            i += 1
            while i < n:
                ch = text[i]
                out.append(ch)
                if ch == "\\" and i + 1 < n:
                    out.append(text[i + 1])
                    i += 2
                    continue
                i += 1
                if ch == quote:
                    break
            continue
        out.append(c)
        i += 1
    return "".join(out)


def code_lines(text: str):
    """Return normalized code lines (comments removed, tokens joined by one space)."""
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    if text.startswith("\ufeff"):
        text = text[1:]
    stripped = strip_comments(text)
    result = []
    for raw in stripped.split("\n"):
        tokens = TOKEN_RE.findall(raw)
        if tokens:
            result.append(" ".join(tokens))
    return result


def git_show(rev: str, relpath: str):
    proc = subprocess.run(
        ["git", "show", f"{rev}:{relpath}"],
        cwd=ROOT,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if proc.returncode != 0:
        return None
    return proc.stdout.decode("utf-8", errors="replace")


def changed_files() -> list[str]:
    proc = subprocess.run(
        ["git", "diff", "--name-only", "--diff-filter=ACMR", "HEAD"],
        cwd=ROOT,
        stdout=subprocess.PIPE,
        check=True,
    )
    files = []
    for rel in proc.stdout.decode("utf-8").splitlines():
        if pathlib.Path(rel).suffix.lower() in CODE_SUFFIXES:
            files.append(rel)
    return files


def first_diff(a, b):
    for idx, (la, lb) in enumerate(zip(a, b), 1):
        if la != lb:
            return idx, la, lb
    if len(a) != len(b):
        return min(len(a), len(b)) + 1, a[len(b):len(a)] if len(a) > len(b) else "<EOF>", b[len(a):len(b)] if len(b) > len(a) else "<EOF>"
    return None


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("files", nargs="*", help="files relative to repository root")
    parser.add_argument("--rev", default="HEAD", help="base revision for working tree comparison (default: HEAD)")
    parser.add_argument("--range", nargs=2, metavar=("BASE", "TARGET"), help="compare two git revisions")
    args = parser.parse_args()

    if args.range:
        base, target = args.range
        proc = subprocess.run(["git", "diff", "--name-only", base, target], cwd=ROOT, stdout=subprocess.PIPE, check=True)
        files = [f for f in proc.stdout.decode("utf-8").splitlines() if pathlib.Path(f).suffix.lower() in CODE_SUFFIXES]
        get_left = lambda rel: git_show(base, rel)
        get_right = lambda rel: git_show(target, rel)
        label_left, label_right = base, target
    else:
        files = args.files or changed_files()
        get_left = lambda rel: git_show(args.rev, rel.replace("\\", "/"))
        get_right = lambda rel: pathlib.Path(ROOT / rel).read_text(encoding="utf-8", errors="replace")
        label_left, label_right = args.rev, "working tree"

    if not files:
        print("No C/C++ files to check.")
        return 0

    failed = 0
    for rel in files:
        rel = rel.replace("\\", "/")
        left = get_left(rel)
        right = get_right(rel)
        if left is None:
            print(f"[MISSING IN {label_left}] {rel}")
            failed += 1
            continue
        if right is None:
            print(f"[MISSING IN {label_right}] {rel}")
            failed += 1
            continue
        left_lines = code_lines(left)
        right_lines = code_lines(right)
        diff = first_diff(left_lines, right_lines)
        if diff is None:
            print(f"[OK] {rel}")
        else:
            failed += 1
            line_no, la, lb = diff
            print(f"[CODE CHANGED] {rel} (first difference at code line {line_no})")
            print(f"    {label_left}: {la[:200]}")
            print(f"    {label_right}: {lb[:200]}")

    print(f"\nChecked {len(files)} file(s), failures: {failed}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
