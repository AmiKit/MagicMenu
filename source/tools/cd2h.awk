# cd2h.awk - generate the C header of a .cd catalog descriptor, in place of
# CatComp, an AmigaOS binary.
#
# Emits the three sections the sources expect, gated as CatComp gates them:
#   CATCOMP_NUMBERS  -> #define MSG_x <id>
#   CATCOMP_STRINGS  -> #define MSG_x_STR "text"
#   CATCOMP_ARRAY    -> CatCompArray[], the texts by id
#
# The id of a string is its position from 0, so `(//)` is the only id spec.
# locale.library matches a compiled .catalog by id alone, so a shifted id
# silently mistranslates every string after it: append new strings.

BEGIN { n = 0; want = 0 }

/^[;#]/  { next }                       # comment
/^[ \t]*$/ { if (!want) next }          # blank outside a pending string

want == 1 {
    # A trailing backslash continues the string on the next line. Strip only
    # that marker; escapes such as the \n in "...(%s)\n\" must survive.
    s = $0
    while (s ~ /\\$/) {
        s = substr(s, 1, length(s) - 1)
        if ((getline cont) <= 0) break
        s = s cont
    }
    str[n] = s
    n++
    want = 0
    next
}

/^MSG_[A-Za-z0-9_]+[ \t]*\(/ {
    if ($0 !~ /\(\/\/\)[ \t]*$/) {
        print "cd2h: the id spec is not (//): " $0 > "/dev/stderr"
        exit 2
    }

    sub(/[ \t]*\(.*$/, "")
    name[n] = $0
    want = 1
    next
}

END {
    if (want) { print "cd2h: descriptor ends with a symbol that has no string" > "/dev/stderr"; exit 2 }

    print "/* Generated from " SRC " by cd2h.awk - do not edit. */"
    print "#ifndef MAGICMENU_CATALOG_H"
    print "#define MAGICMENU_CATALOG_H 1"
    print ""
    print "#ifndef EXEC_TYPES_H"
    print "#include <exec/types.h>"
    print "#endif"
    print ""
    print "#ifdef CATCOMP_ARRAY"
    print "#ifndef CATCOMP_NUMBERS"
    print "#define CATCOMP_NUMBERS"
    print "#endif"
    print "#ifndef CATCOMP_STRINGS"
    print "#define CATCOMP_STRINGS"
    print "#endif"
    print "#endif"
    print ""
    print "#ifdef CATCOMP_NUMBERS"
    for (i = 0; i < n; i++) printf("#define %-44s %d\n", name[i], i)
    print "#endif /* CATCOMP_NUMBERS */"
    print ""
    print "#ifdef CATCOMP_STRINGS"
    for (i = 0; i < n; i++) {
        s = str[i]
        gsub(/"/, "\\\"", s)
        printf("#define %-44s \"%s\"\n", name[i] "_STR", s)
    }
    print "#endif /* CATCOMP_STRINGS */"
    print ""
    print "#ifdef CATCOMP_ARRAY"
    print "static const STRPTR CatCompArray[] ="
    print "{"
    for (i = 0; i < n; i++)
        printf("\t(STRPTR) %s,\n", name[i] "_STR")
    print "};"
    print "#endif /* CATCOMP_ARRAY */"
    print ""
    print "#endif /* MAGICMENU_CATALOG_H */"

    printf("cd2h: %d strings, ids 0..%d\n", n, n - 1) > "/dev/stderr"
}
