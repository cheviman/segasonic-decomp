#!/usr/bin/env python3
"""
Name:        check_data.py
Description: what the C's data and functions still have to say or to drop: variables, members, structures and tables without
             a comment; members of the state nothing reads; results no caller reads and parameters no body reads, which
             is how something a processor's register held goes on from one function to the next
Version:     0.1.0
Created:     28-12-2026
Modified:    28-12-2026
Author:      Sebastian Toyos

Usage: python tools/check_data.py [--src src] [--list]     --list: each one, with its file and line

It ends with 1 when there is any. A member of a WHOLE_AND_HALVES has one comment for the whole and its halves. The members of
a structure with no name (a union's choices) count one by one. Functions marked "Unused:" are left out of the results: nothing
calls them. A member counts as read where any use of its name, or of its halves', is more than a store; READ_OTHERWISE holds
those something reads by another way.
"""
import argparse
import re
import sys
from collections import Counter
from pathlib import Path

# members only stored by their name, and why they stay
READ_OTHERWISE = {
	r"mixer_\w+|\w+_layer_(?:scroll|center|pages)\w*": "the layers' next_scrolls and mixer copy them whole for the picture",
	r"spawn_arg_2_low": "the low half of spawn_arg_2",
	r"service_inputs_\w+": "what an unused function leaves (read_service_inputs)",
	r"credit_pool_coins": "the cabinet's coins (arcade/) stay as the original has them",
}
HEADERS = ("ram.h", "state_game.h", "state_objects.h", "sound/sound.h")
COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
WORDS = r"(?:const\s+|volatile\s+|unsigned\s+|signed\s+)*(?:struct\s+|enum\s+|union\s+)?"
MEMBER = re.compile(r"^\s*(?:extern\s+)?" + WORDS + r"\w+(?:\s+const)?[\s*]+(?:const\s+)?\**(\w+)\s*(?:\[[^\]]*\])*\s*(?::\s*\w+\s*)?(?:,[^;()]*)?;")
FUNCTION_POINTER = re.compile(r"\(\s*\*\s*(?:const\s+)?(\w+)\s*(?:\[[^\]]*\])*\s*\)\s*\(")
HALVES = re.compile(r"\s*WHOLE_AND_HALVES\(\s*" + WORDS + r"\w+[\s*]+(\w+)")
LAST_ARGUMENT = re.compile(r"^\s*(?:const\s+)?\w+[\s*]+(\w+)\)+\s*;?\s*\}?;?\s*$")
HEAD = re.compile(r"^([A-Za-z_][\w \*]*?[ \*])(\w+)\((.*)\)$")
CALL = re.compile(r"\b([a-z]\w*)\b(\s*\()?")


def blank(text):
    """The text with its comments as spaces: the lines stay where they are."""
    return COMMENT.sub(lambda found: re.sub(r"[^\n]", " ", found[0]), text)


def read(path):
    return path.read_text(encoding="utf-8").replace("\r\n", "\n")


def braces(code):
    """{line that opens: line that closes}"""
    pairs, open_lines = {}, []
    for number, line in enumerate(code):
        for brace in re.findall(r"[{}]", line):
            if brace == "{":
                open_lines.append(number)
            elif open_lines:
                pairs.setdefault(open_lines.pop(), number)
    return pairs


def data(text):
    """[(name, line number from 0, whether it has a comment)] of what a header declares."""
    lines, code = text.split("\n"), blank(text).split("\n")
    pairs, found, path = braces(code), [], []

    def commented(number):
        above = lines[number - 1].rstrip() if number else ""
        return "/*" in lines[number] or (above.endswith("*/") and not code[number - 1].strip())

    for number, line in enumerate(code):
        while path and number > path[-1][1]:
            path.pop()
        if line.lstrip().startswith("#"):
            continue
        if "{" in line and pairs.get(number, number) != number:
            end = pairs[number]
            head = number if re.search(r"\b(?:struct|union|enum)\b", line) else number - 1
            tag = re.search(r"\b(?:struct|union)\s+(\w+)\s*\{?\s*$", code[head])
            after = re.search(r"\}\s*(\w+)\s*(?:\[[^\]]*\])*\s*;", code[end])
            name = None
            if re.search(r"\benum\b", code[head]):
                path.append((None, end, True))
                continue
            if tag and not path:
                name = tag[1]
                found.append((name, head, commented(head)))
            elif after:
                name = after[1]
                found.append((".".join([part for part, _, _ in path if part] + [name]), head, commented(head) or "/*" in lines[end]))
            path.append((name, end, False))
            continue
        if any(numbers for _, _, numbers in path) or not (path or line.startswith("extern")):
            continue
        match = HALVES.match(line) or FUNCTION_POINTER.search(line) or MEMBER.match(line)
        if not match and "LOW_HIGH(" in line and line.strip() != "LOW_HIGH(":
            match = re.search(r"\b(?:u?int\d+_t|bool)\s+(\w+)", line)
        if not match and path:
            match = LAST_ARGUMENT.match(line)
        if match:
            found.append((".".join([part for part, _, _ in path if part] + [match[1]]), number, commented(number)))
    return found


def unread(whole, others):
    """The members of the state no code reads: each use is a store that is a statement alone."""
    members, halves = {}, {}
    for name in HEADERS[1:]:
        for path, number, _ in data(whole[name]):
            members.setdefault(path.split(".")[-1], f"{name}:{number + 1}: {path}")
        for match in re.finditer(r"WHOLE_AND_HALVES\(([^()]*)\)", blank(whole[name])):
            three = [re.findall(r"\w+", part)[-1] for part in match[1].split(",")]
            halves.update({one: three for one in three})
    stores, reads = Counter(), Counter()
    for name, text in list(whole.items()) + list(others.items()):
        for line in [] if name in HEADERS else blank(text).split("\n"):
            for match in re.finditer(r"(?:->|\.)(\w+)", line):
                before, after = line[:match.start()], line[match.end():]
                alone = (re.fullmatch(r"\s*(?:(?:case [^:?]+|default):\s*|else\s+)?[\w>.\[\] +*()&-]*", before)
                         and not re.search(r"\b(?:if|while|for|return|switch)\b", before) and before.count("(") == before.count(")"))
                stored = alone and re.match(r"(?:\[[^\]]*\])*\s*(?:=(?!=)|[-+|&^*/]=|<<=|>>=|\+\+;|--;)", after)
                (stores if stored else reads)[match[1]] += 1
    return [place for member, place in members.items()
            if any(stores[one] for one in halves.get(member, [member])) and not any(reads[one] for one in halves.get(member, [member]))
            and not any(re.fullmatch(pattern, member) for pattern in READ_OTHERWISE)]


def parameters(arguments):
    """The names of a function's parameters."""
    for part in re.sub(r"\[[^\]]*\]", "", arguments).split(","):
        pointer = re.search(r"\(\s*\*\s*(\w+)\s*\)", part)
        words = re.findall(r"\w+", part)
        if pointer:
            yield pointer[1]
        elif len(words) > 1:
            yield words[-1]


def functions(sources):
    """({name: (file, line, type, arguments, body)}, the names some code reads the result of, or takes)"""
    defined, wanted = {}, Counter()
    for name, text in sources.items():
        lines = text.split("\n")
        for number, line in enumerate(lines[:-1]):
            match = HEAD.match(line) if lines[number + 1] == "{" and line[:1] not in ("", "\t", " ", "#", "{", "}") else None
            if match:
                end = next(at for at in range(number + 2, len(lines)) if lines[at] == "}")
                defined[match[2]] = (name, number + 1, match[1], match[3], "\n".join(lines[number + 2:end]))
    for text in sources.values():
        previous = ""
        for line in text.split("\n"):
            inside, body = line[:1] in ("\t", " "), line.strip()
            lead = re.match(r"(?:(?:case [^:?]+|default):\s*|else\s+|do\s+)*", body).end()
            for match in CALL.finditer(body):
                alone = match[2] and match.start() == lead and body.endswith(";") and (not previous or previous.endswith((";", "{", "}", ":", "else", "do", ")")))
                if match[1] in defined and (inside or not match[2]) and not alone:
                    wanted[match[1]] += 1
            previous = body or previous
    return defined, wanted


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--src", default=str(Path(__file__).resolve().parent.parent / "src"))
    parser.add_argument("--list", action="store_true")
    options = parser.parse_args()
    root = Path(options.src)
    whole = {path.relative_to(root).as_posix(): read(path) for path in sorted(root.rglob("*.[ch]"))}
    total, bare = 0, []
    for name in HEADERS:
        found = data(whole[name])
        total += len(found)
        bare += [f"{name}:{number + 1}: {what}" for what, number, commented in found if not commented]
    defined, wanted = functions({name: blank(text) for name, text in whole.items()})
    unused = {match[1] for text in whole.values()
              for match in re.finditer(r"/\* Unused(?:(?!\*/).)*\*/\n[^\n]*?\b(\w+)\([^\n]*\)\n\{", text, re.S)}
    others = {path.as_posix(): read(path) for folder in ("runtime", "ports") for path in sorted((root.parent / folder).rglob("*.[ch]"))
              if path.name != "state_table.c"}    # (the tests' list of every member)
    stored = unread(whole, others)
    results, idle = [], []
    for function, (name, line, kind, arguments, body) in sorted(defined.items(), key=lambda entry: entry[1][:2]):
        words = set(re.findall(r"\w+", body))
        if not re.fullmatch(r"(?:static |inline )*void ", kind) and not wanted[function] and function not in unused:
            results.append(f"{name}:{line}: {function}")
        idle += [f"{name}:{line}: {function}: {word}" for word in parameters(arguments) if word not in words]
    for title, entries in (("data without a comment", bare), ("members nothing reads", stored), ("results no caller reads", results),
                           ("parameters no body reads", idle)):
        print(f"{title}: {len(entries)}" + (f" of {total}" if entries is bare else ""))
        for entry in entries if options.list else []:
            print("  " + entry)
    return 1 if bare or stored or results or idle else 0


if __name__ == "__main__":
    sys.exit(main())
