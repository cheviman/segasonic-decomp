"""
Name:        check_names.py
Description: the numbers of src/ that should be a name, and the shapes the original's program left in the C: by file
Version:     0.1.0
Created:     28-12-2026
Modified:    28-12-2026
Author:      Sebastian Toyos

Usage: py tools/check_names.py [--src SRC] [--list] [file.c ...]
Prints the counts, by kind; --list prints each line. Exit 1 while a kind of number is left.

A measure of the game's (a speed, a size, a time, a place on the screen) is a number and stays one. These are not:
pictures, palettes, drawing options, kinds, headings, stages, states, flags' bits and the cases of a switch.
A number that has to stay says why on its line, in a comment that starts with "number:".

The shapes are what still reads as the original's machine code. A cast that changes the value on purpose says why on its
line, in a comment that starts with "cut:", and is not counted; a mask or a sentinel in hexadecimal belongs in a name.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NUMBER = r"(?:0[xX][0-9A-Fa-f]+|\d+)[uU]?\b"
SETS = r"\s*(?:\|=|&=|\^=|=|==|!=|<=|>=|<|>)\s*"
KINDS = {
	"pictures": [rf"\bsprite_frame{SETS}~?({NUMBER})", rf"\bcharacter_value\([^;]*?({NUMBER})"],
	"palettes": [rf"\b\w*palette{SETS}~?({NUMBER})", rf"\bsprite_palette\s*[&|^]\s*~?({NUMBER})"],
	"drawing options": [rf"\bsprite_flags\s*(?:{SETS.strip()}|[&|^])\s*~?({NUMBER})"],
	"contact kinds": [rf"\bkind{SETS}({NUMBER})", rf"\bkind\s*=[^;=]*\?[^;]*?({NUMBER})"],
	"headings": [rf"\bdirection\s*(?:=|==|!=)\s*({NUMBER})"],
	"stages": [rf"\bstage{SETS}({NUMBER})"],
	"states and steps": [rf"\b\w*(?:state|step|phase|mode|status)\s*(?:=|==|!=)\s*({NUMBER})"],
	"flags' bits": [rf"\b\w*flags\w*\s*(?:\|=|&=|=|[&|])\s*~?({NUMBER})"],
	"cases": [rf"\bcase\s+({NUMBER})"],
}
ZERO_IS_NONE = {"pictures", "palettes", "drawing options", "contact kinds", "headings", "states and steps", "flags' bits"}
LONG = 100
SHAPES = {
	"functions that point current_object at another object": r"\bcurrent_object\s*=[^=]",
	"0xFF for yes": r"(?:=|==|!=)\s*0xFFu?\b",
	"casts between integer types": r"\(u?int(?:8|16|32|64)_t\)",
	"places and speeds as raw 16.16 numbers": r"\b0x[0-9A-Fa-f]+0000u?\b",
	"other hexadecimal numbers": r"\b0x(?![0-9A-Fa-f]+0000u?\b)[0-9A-Fa-f]+u?\b",
	"numbers read by halves": r"(?:->|\.)\w*(?:_low|_low_byte|_word|_fraction)\b",
	"spawn_arg_1 and spawn_arg_2": r"\bspawn_arg_[12]\b",
}


def without_text(text):
	"""The code with its comments blank but for the lines marked "number:", which go whole."""
	marked = {index for index, line in enumerate(text.split("\n")) if re.search(r"/\*\s*number:", line)}
	text = re.sub(r"\(u?int\d+_t\)(?=[^\n]*/\*\s*cut:)", "", text)
	text = re.sub(r"/\*.*?\*/", lambda match: re.sub(r"[^\n]", " ", match[0]), text, flags=re.S)
	return ["" if index in marked else line for index, line in enumerate(text.split("\n"))]


def functions(lines):
	"""(name, first line, last line) of each function: they open and close at the margin."""
	name, start = None, 0
	for index, line in enumerate(lines):
		if line == "{" and index:
			found = re.search(r"\b(\w+)\([^()]*\)?\s*$", lines[index - 1]) or re.search(r"\b(\w+)\(", lines[index - 1])
			name, start = (found[1] if found else None), index    # (a table's opens there too)
		elif line == "}" and name:
			yield name, start, index
			name = None


def main():
	arguments = sys.argv[1:]
	source = Path(arguments[arguments.index("--src") + 1]) if "--src" in arguments else ROOT / "src"
	listing = "--list" in arguments
	only = [each for each in arguments if each.endswith(".c")]
	paths = [path for path in sorted(source.rglob("*.c")) if not only or any(path.as_posix().endswith(each) for each in only)]
	total, shapes, by_file, empty, long = dict.fromkeys(KINDS, 0), dict.fromkeys(SHAPES, 0), {}, 0, 0
	for path in paths:
		lines = without_text(path.read_text(encoding="utf-8"))
		for name, first, last in functions(lines):
			body = lines[first + 1:last]
			empty += not "".join(body).strip()
			for index, line in enumerate(body, first + 2):
				for kind, patterns in KINDS.items():
					found = {match.start(1) for pattern in patterns for match in re.finditer(pattern, line)
						if not (kind in ZERO_IS_NONE and int(match[1].rstrip("uU"), 0) == 0)
						and not (kind in ("states and steps", "flags' bits") and int(match[1].rstrip("uU"), 0) in (1, 255))}
					if not found:
						continue
					total[kind] += len(found)
					by_file[path.name] = by_file.get(path.name, 0) + len(found)
					if listing:
						print("%s:%d: %s: %s" % (path.relative_to(source).as_posix(), index, kind, line.strip()[:150]))
			long += last - first > LONG
			if listing and last - first > LONG:
				print("%s:%d: function of %d lines: %s" % (path.relative_to(source).as_posix(), first, last - first, name))
			for shape, pattern in SHAPES.items():
				lines_with = [(index, len(re.findall(pattern, line))) for index, line in enumerate(body) if re.search(pattern, line)]
				found = sum(count for _, count in lines_with)
				shapes[shape] += min(found, 1) if shape.startswith("functions") else found
				if listing:
					for index, _ in lines_with:
						print("%s:%d: %s: %s" % (path.relative_to(source).as_posix(), index + first + 2, shape, body[index].strip()[:150]))
	print("numbers that should be a name:")
	for kind, count in total.items():
		print("  %-20s %5d" % (kind, count))
	print("  %-20s %5d   %s" % ("in all", sum(total.values()), ", ".join("%s %d" % each for each in sorted(by_file.items(), key=lambda each: -each[1])[:12])))
	print("shapes left by the original's program:")
	for shape, count in shapes.items():
		print("  %-54s %5d" % (shape, count))
	print("  %-54s %5d" % ("functions of more than %d lines" % LONG, long))
	print("  %-54s %5d" % ("functions with nothing in them", empty))
	return 1 if sum(total.values()) else 0


if __name__ == "__main__":
	sys.exit(main())
