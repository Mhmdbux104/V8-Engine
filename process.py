with open("log.txt") as f:
    content = f.readlines()
content = [x.strip() for x in content]

white_seen = set()
white_n = 0
grey_seen = set()
grey_n = 0
for line in content:
  if "starting" in line:
    white_seen = set()
    white_n = 0
    grey_seen = set()
    grey_n = 0
  elif "done" in line:
    if len(white_seen) and len(grey_seen):
      print(line + " had " + str(white_n) + " weak cells (white), " + str(len(white_seen)) + " unique weak cells: increase: " + str(white_n / len(white_seen)))
      print(line + " had " + str(grey_n) + " weak cells (grey), " + str(len(grey_seen)) + " unique weak cells: increase: " + str(grey_n / len(grey_seen)))
    else:
      print(line + " had " + str(white_n) + " weak cells (white), " + str(len(white_seen)) + " unique weak cells")
      print(line + " had " + str(grey_n) + " weak cells (grey), " + str(len(grey_seen)) + " unique weak cells")
  elif "Weak cell" in line:
    cell = line.split(" ")[2]
    assert("0x" in cell)
    if "white" in line:
      white_seen.add(cell)
      white_n += 1
    elif "grey" in line:
      grey_seen.add(cell)
      grey_n += 1
