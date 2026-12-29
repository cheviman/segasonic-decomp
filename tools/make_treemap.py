"""
Name:        make_treemap.py
Description: draws docs/treemap.png, the map of src/ the README shows: a cell a function, its area the function's lines of C
Version:     1.0.0
Created:     28-12-2026
Modified:    28-12-2026
Author:      Sebastian Toyos

Usage: py tools/make_treemap.py [FILE.png]
Needs Pillow. The functions are the ones tools/check_names.py finds; the cells are grouped by the folders and files of src/.
"""
import sys
import time
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
from check_names import ROOT, functions, without_text  # noqa: E402

WIDTH, HEIGHT = 2400, 1350
MAP = (20, 128, 2380, 1276)
BACK, PANEL, EDGE, CELL = (13, 17, 23), (22, 27, 34), (48, 54, 61), (63, 185, 80)
WHITE, GREY, DIM, DARK = (240, 246, 252), (139, 148, 158), (110, 118, 129), (12, 60, 24)
NAMES = {"sound": "sound (Z80)", "arcade": "arcade (the cabinet's)", ".": "loader"}
FONTS = {False: ("segoeui.ttf", "DejaVuSans.ttf"), True: ("segoeuib.ttf", "DejaVuSans-Bold.ttf")}


def font(size, bold=False):
	for name in FONTS[bold]:
		try:
			return ImageFont.truetype(name, size)
		except OSError:
			continue
	return ImageFont.load_default(size)


def squares(items, box):
	"""Squarified treemap: [(item, box)] of [(size, item)], the biggest first, each area in proportion to its size."""
	x0, y0, x1, y1 = box
	items = sorted(items, key=lambda each: -each[0])
	left = sum(size for size, _ in items)
	placed = []
	while items and x1 - x0 > 0 and y1 - y0 > 0:
		scale = (x1 - x0) * (y1 - y0) / left
		side = min(x1 - x0, y1 - y0)
		row, worst = [], None
		for size, item in items:
			areas = [each * scale for each, _ in row] + [size * scale]
			total = sum(areas)
			ratio = max(side * side * max(areas) / total ** 2, total ** 2 / (side * side * min(areas)))
			if worst is not None and ratio > worst:
				break
			row.append((size, item))
			worst = ratio
		thick = sum(size for size, _ in row) * scale / side
		at = y0 if x1 - x0 >= y1 - y0 else x0
		for size, item in row:
			length = size * scale / thick
			placed.append((item, (x0, at, x0 + thick, at + length) if x1 - x0 >= y1 - y0 else (at, y0, at + length, y0 + thick)))
			at += length
		if x1 - x0 >= y1 - y0:
			x0 += thick
		else:
			y0 += thick
		left -= sum(size for size, _ in row)
		items = items[len(row):]
	return placed


def title(draw, box, text, size, bold, colour, height):
	"""A group's name at its top, when it has room; the box left under it."""
	x0, y0, x1, y1 = box
	face = font(size, bold)
	if x1 - x0 < draw.textlength(text, font=face) + 8 or y1 - y0 < height * 2.5:
		return x0 + 2, y0 + 2, x1 - 2, y1 - 2
	draw.text((x0 + 5, y0 + height / 2), text, font=face, fill=colour, anchor="lm")
	return x0 + 2, y0 + height, x1 - 2, y1 - 2


def main():
	folders = {}
	for path in sorted((ROOT / "src").rglob("*.c")):
		found = [(last - first + 1, name) for name, first, last in functions(without_text(path.read_text(encoding="utf-8")))]
		if found:
			folders.setdefault(path.parent.relative_to(ROOT / "src").as_posix(), {})[path.name] = found
	count = {folder: sum(map(len, files.values())) for folder, files in folders.items()}
	size = {folder: {name: sum(lines for lines, _ in found) for name, found in files.items()} for folder, files in folders.items()}
	image = Image.new("RGB", (WIDTH, HEIGHT), BACK)
	draw = ImageDraw.Draw(image)
	draw.text((24, 20), "SegaSonic The Hedgehog (Sega, 1993): decompiled to C", font=font(42, True), fill=WHITE)
	draw.text((24, 80), "The game alone: its rules, its numbers and its bugs, with nothing of the arcade board, its processor or its memory left.",
	          font=font(22), fill=GREY)
	small, legend = font(10), font(17)
	for folder, box in squares([(sum(files.values()), folder) for folder, files in size.items()], MAP):
		draw.rectangle([box[0] + 2, box[1] + 2, box[2] - 2, box[3] - 2], fill=PANEL, outline=EDGE)
		inner = title(draw, (box[0] + 3, box[1] + 3, box[2] - 3, box[3] - 3), NAMES.get(folder, folder), 16, True, WHITE, 24)
		for name, place in squares([(lines, name) for name, lines in size[folder].items()], inner):
			cells = title(draw, (place[0] + 1, place[1] + 1, place[2] - 1, place[3] - 1), name, 12, False, GREY, 17)
			for function, cell in squares(folders[folder][name], cells):
				edges = [round(each) for each in cell]
				if edges[2] - edges[0] > 1 and edges[3] - edges[1] > 1:
					draw.rectangle([edges[0], edges[1], edges[2] - 2, edges[3] - 2], fill=CELL)
				if cell[2] - cell[0] > draw.textlength(function, font=small) + 6 and cell[3] - cell[1] > 14:
					draw.text((cell[0] + 4, cell[1] + 3), function, font=small, fill=DARK)
	total = sum(count.values())
	draw.rectangle([24, 1286, 42, 1304], fill=CELL)
	draw.text((50, 1284), "Decompiled to C, named and commented", font=legend, fill=WHITE)
	draw.text((50 + draw.textlength("Decompiled to C, named and commented", font=legend), 1284), f" · {total:,} functions", font=legend, fill=GREY)
	draw.text((24, 1318), f"One cell per function, its area the function's lines of C: {total - count['sound']:,} functions of the game (V60) and "
	          f"{count['sound']} of the sound program (Z80), grouped by the C's folders and files.", font=font(15), fill=DIM)
	draw.text((WIDTH - 24, 1318), time.strftime("%d-%m-%Y"), font=font(15), fill=DIM, anchor="ra")
	target = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "docs" / "treemap.png"
	image.save(target, optimize=True)
	print("%s: %d functions, %s" % (target, total, ", ".join("%s %d" % each for each in count.items())))


if __name__ == "__main__":
	main()
