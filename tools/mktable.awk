# mktable.awk - turn the doc/ lookup tables into a C header.
#
#   awk -f tools/mktable.awk doc/alpha_morse.txt doc/alpha_ps2_set1.txt \
#       doc/alpha_strokes.txt doc/ascii_words.txt > src/table.h
#
# alpha_<name>.txt: "NN BBBBB nato____ value" (value runs to end of line)
# ascii_words.txt:  "0xHH c name________ [+]0xSS" (fixed columns, + = shift)

function cstr(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); return "\"" s "\"" }

FILENAME ~ /alpha_/ {
  n = substr($1, 1, 2) + 0
  nato[n] = $3
  val = substr($0, 19)
  if (FILENAME ~ /morse/) { gsub(/ /, "", val); morse[n] = val }
  else if (FILENAME ~ /ps2_set1/) set1[n] = val
  else if (FILENAME ~ /strokes/) strokes[n] = val
  next
}

FILENAME ~ /ascii_words/ {
  code = substr($0, 1, 4)
  name = substr($0, 8, 12); sub(/ +$/, "", name)
  sc = substr($0, 21)
  shift = substr(sc, 1, 1) == "+"
  na++
  acode[na] = code; aname[na] = name; aset1[na] = substr(sc, 2); ashift[na] = shift
}

END {
  print "/* table.h - generated from the doc/ tables by tools/mktable.awk; do not edit. */"
  print "#ifndef TABLE_H\n#define TABLE_H\n"
  print "struct letter_row {\n  const char *nato;\n  const char *morse;   /* '.' dit, '_' dah */\n  unsigned char set1;  /* PS/2 set 1 make code */\n  const char *strokes; /* pen paths on the 5x5 grid, \"xy-xy\", space between strokes */\n};\n"
  print "static const struct letter_row LETTER_TABLE[26] = {"
  for (i = 1; i <= 26; i++)
    printf "  /* %c */ { %s, %s, %s, %s },\n", sprintf("%c", 96 + i), cstr(nato[i]), cstr(morse[i]), set1[i], cstr(strokes[i])
  print "};\n"
  print "struct ascii_row {\n  unsigned char code;\n  const char *words;  /* lowercase letters only, space between words */\n  unsigned char set1; /* PS/2 set 1 make code, US layout */\n  unsigned char shift;\n};\n"
  printf "#define NASCII %d\n\n", na
  print "static const struct ascii_row ASCII_TABLE[NASCII] = {"
  for (i = 1; i <= na; i++)
    printf "  { %s, %s, %s, %d },\n", acode[i], cstr(aname[i]), aset1[i], ashift[i]
  print "};\n\n#endif"
}
