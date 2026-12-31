#!/usr/bin/env bash
#
#  Regression test suite for toke, detok, romheaders, macrom and sparcrom.
#
#  Usage:  run-tests.sh [options]
#
#    -b DIR, --bindir DIR   Directory holding the toke, detok, romheaders,
#                           macrom and sparcrom binaries.  Default: the build
#                           directories of this source tree.
#    --builddir DIR         Use the binaries of a build with "make OBJDIR=DIR",
#                           one directory per program, for example
#                           DIR/toke/toke and DIR/sparcrom/sparcrom.
#    -u, --update           Regenerate the expected results instead of
#                           comparing against them.  Review the resulting
#                           "git diff" before committing it!
#    -k, --keep             Keep the scratch directory the tests ran in.
#    -h, --help             Show this help.
#
#  The tests run in a scratch copy of this directory.  Every directory with
#  a TestArgs file is a test category, and romheaders is run on every .rom
#  image in the RomHeaders directory (its exit status is recorded at the end
#  of the .RomHdr file); the results (.Log, .fc, .DeTok,
#  .RomHdr, .fl, .fl.missing and .P files) are compared to the ones in the
#  "expected" directory.  Then every .fc file and .rom image is turned into
#  Forth source with "detok -s" and with "detok -m -s", and toke must turn
#  that source back into the same bytes.  The exit status is non-zero if anything differs.
#
#  TestArgs format (originally by David L. Paktor):
#      Lines starting with  #  are comments, and are ignored.
#      Blank lines are also allowed, and are also ignored.
#      Valid lines have up to four comma-separated fields:
#             Test-file base-name(s)
#             Result-file label
#             Extra command-line switches
#             A shell command, to be run after, for specific verification
#                 of this test.  It runs in the test's directory, and its
#                 output is appended to the test's .Log file.  It is the
#                 last field, so it may contain commas.
#      An unspecified intermediate field must be represented as an empty
#          field separated by commas from the fields preceding and following.
#      The -v (verbose) switch is always used.  However, if the command field
#          starts with +V, the -v switch is not used for this test.
#      The Test-file base-name field may have multiple base-names, to run a
#          multiple-file batch command.  In that case, the Result-file label
#          applies only to the .Log file.
#

set -u

SRCDIR=$(cd "$(dirname "$0")" && pwd -P)
TOPDIR=$(dirname "$SRCDIR")
EXPECTED=$SRCDIR/expected

BINDIR=
BUILDDIR=$TOPDIR
UPDATE=false
KEEP=false

usage() {
	sed -n '3,17s/^#  \{0,1\}//p' "$0"
	exit "$1"
}

while [ $# -gt 0 ]; do
	case $1 in
	-b|--bindir)	BINDIR=$2; shift ;;
	--builddir)	BUILDDIR=$2; shift ;;
	-u|--update)	UPDATE=true ;;
	-k|--keep)	KEEP=true ;;
	-h|--help)	usage 0 ;;
	*)		usage 1 >&2 ;;
	esac
	shift
done

if [ "$(id -u)" = 0 ]; then
	echo "error: the test suite cannot run as root;" \
	     "some tests depend on unreadable files." >&2
	exit 2
fi

WORKDIR=$(mktemp -d "${TMPDIR:-/tmp}/fcode-tests.XXXXXX") || exit 2
WORKDIR=$(cd "$WORKDIR" && pwd -P)
cleanup() {
	# Some tests remove read permissions; restore them so we can clean up.
	chmod -R u+rwX "$WORKDIR" 2>/dev/null
	if $KEEP; then
		echo "Test results kept in $WORKDIR"
	else
		rm -rf "$WORKDIR"
	fi
}
trap cleanup EXIT

# Make the binaries callable by bare name, so that argv[0] (which shows
# up in usage and getopt messages) is always just "toke" etc.
mkdir "$WORKDIR/bin"
for prog in toke detok romheaders macrom sparcrom; do
	if [ -n "$BINDIR" ]; then
		bin=$BINDIR/$prog
	else
		bin=$BUILDDIR/$prog/$prog
	fi
	if [ ! -x "$bin" ]; then
		echo "error: $bin not found; build it first." >&2
		exit 2
	fi
	ln -s "$(cd "$(dirname "$bin")" && pwd -P)/$prog" "$WORKDIR/bin/$prog"
done
# The scripts use the binaries above, through the PATH.
ln -s "$TOPDIR/scripts/dump-pci-rom" "$WORKDIR/bin/dump-pci-rom"
ln -s "$TOPDIR/scripts/dump-mac-rom" "$WORKDIR/bin/dump-mac-rom"
ln -s "$TOPDIR/scripts/dump-sparc-rom" "$WORKDIR/bin/dump-sparc-rom"

# Copy the tests, but not the expected results or the scripts.
mkdir "$WORKDIR/tests"
(cd "$SRCDIR" && tar cf - --exclude=./expected --exclude=./run-tests.sh \
	--exclude=./Makefile .) | (cd "$WORKDIR/tests" && tar xf -) || exit 2
# The source tree may be read-only, but the tests write into their copy.
chmod -R u+w "$WORKDIR/tests"

export PATH="$WORKDIR/bin:$PATH"
export LC_ALL=C
export TZ=UTC
# Fixed timestamp for [fcode-date] and [fcode-time]
export SOURCE_DATE_EPOCH=1161626838	# Mon, 23 Oct 2006 18:07:18 UTC

# The kinds of files the tests produce
is_result() {
	case $1 in
	*.Log|*.fc|*.DeTok|*.RomHdr|*.fl|*.fl.missing|*.P) return 0 ;;
	esac
	return 1
}

# Run all tests of the category in the current directory.
run_category() {
	local dir=$1 line ttargs label switches script vflg
	local tfths fcfils outfile ttarg log fc t missing

	while IFS= read -r line <&3; do
		case $line in
		\#*|'') continue ;;
		esac
		# Split into the four fields; the command gets the rest of
		# the line, commas and all.
		IFS=, read -r ttargs label switches script <<< "$line"
		ttargs=$(echo $ttargs)
		label=$(echo $label)
		[ -z "$ttargs" ] && continue

		vflg=-v
		set -f
		set -- $script
		set +f
		if [ "${1:-}" = "+V" ]; then
			vflg=
			script=${script#*+V}
		fi

		tfths=
		fcfils=
		missing=false
		for t in $ttargs; do
			if [ ! -f "$t.fth" ]; then
				echo "File not found: $dir/$t.fth (update $dir/TestArgs)"
				missing=true
			fi
			tfths="$tfths $t.fth"
			fcfils="$fcfils $t.fc"
		done
		$missing && { FAILURES=$((FAILURES + 1)); continue; }

		set -- $ttargs
		ttarg=$1
		outfile=
		if [ -n "$label" ]; then
			label=.$label
			if [ $# -eq 1 ]; then
				fcfils=$ttarg$label.fc
				outfile="-o $fcfils"
			fi
		fi
		log=$ttarg$label.Log

		set -f
		echo toke $vflg $switches $outfile $tfths > "$log"
		set +f
		echo >> "$log"
		eval "toke $vflg $switches $outfile $tfths" >> "$log" 2>&1

		for fc in $fcfils; do
			[ -f "$fc" ] || continue
			detok -v -o "$fc" > "${fc%.fc}.DeTok" 2>&1
			if grep -q 'PCI Header identified' "${fc%.fc}.DeTok"; then
				romheaders "$fc" > "${fc%.fc}.RomHdr" 2>&1
			fi
		done

		if [ -n "$(echo $script)" ]; then
			(eval "$script") >> "$log" 2>&1
		fi
		TESTS=$((TESTS + 1))
	done 3< TestArgs
}

# Remove the parts of the output that legitimately change from one
# version, machine or run to the next.
normalize() {
	sed -E \
	    -e '/Welcome to (toke|detok) - /d' \
	    -e '/\(C\) Copyright /d' \
	    -e '/This program is free software; you may redistribute it/d' \
	    -e '/GNU General Public License v2\. This program has absolutely/d' \
	    -e '/Written by Stefan Reinauer/d' \
	    -e '/^(\/bin\/)?sh: /d' \
	    -e "s#$WORKDIR/tests#@TESTDIR@#g" \
	    -e "s/^toke: (invalid|illegal) option -- '?([^']*)'?\$/toke: invalid option -- \\2/" \
	    "$1" > "$1.tmp" && mv "$1.tmp" "$1"
}

TESTS=0
FAILURES=0

cd "$WORKDIR/tests" || exit 2
# The results are found by being newer than .start.  Backdate it, and the test
# files even further, since some filesystems only store whole seconds.
find . -type f -exec touch -t 200001010000 {} +
touch -t 200001020000 "$WORKDIR/.start"
for targs in $(find . -name TestArgs | sort); do
	dir=$(dirname "$targs")
	dir=${dir#./}
	(cd "$dir" && run_category "$dir"; echo "$TESTS $FAILURES" > "$WORKDIR/.counts")
	read -r TESTS FAILURES < "$WORKDIR/.counts"
done

if ! (cd "$WORKDIR" && sh "$SRCDIR/extract.sh"); then
	echo "FAIL: romheaders extraction"
	FAILURES=$((FAILURES + 1))
fi
TESTS=$((TESTS + 1))

# romheaders tests: dump every ROM image in the RomHeaders directory,
# and detokenize the ones that contain FCode and the broken ones made
# for detok (Dtk*.rom).
for rom in $(find RomHeaders -name '*.rom' | LC_ALL=C sort); do
	romheaders "$rom" > "${rom%.rom}.RomHdr" 2>&1
	echo "romheaders exit status: $?" >> "${rom%.rom}.RomHdr"
	case "$rom" in
	*/Dtk*.rom)
		dtk=true ;;
	*)
		dtk=false
		grep -q 'Code Type:.*Open Firmware' "${rom%.rom}.RomHdr" && dtk=true ;;
	esac
	if $dtk; then
		detok -v -o "$rom" > "${rom%.rom}.DeTok" 2>&1
		echo "detok exit status: $?" >> "${rom%.rom}.DeTok"
	fi
	TESTS=$((TESTS + 1))
done

# detok -i must decode images whose FCode or PCI length exceeds the file.
if ! (cd "$WORKDIR" && sh "$SRCDIR/ignore-length.sh"); then
	echo "FAIL: detok -i with oversized lengths"
	FAILURES=$((FAILURES + 1))
fi
TESTS=$((TESTS + 1))

# Legacy headers and Sun checksums must give source, not just raw bytes.
if ! (cd "$WORKDIR" && sh "$SRCDIR/sun-header.sh"); then
	echo "FAIL: Sun FCode headers"
	FAILURES=$((FAILURES + 1))
fi
TESTS=$((TESTS + 1))

if ! (cd "$WORKDIR" && sh "$SRCDIR/sparcrom.sh"); then
	echo "FAIL: SPARC OpenBoot ROMs"
	FAILURES=$((FAILURES + 1))
fi
TESTS=$((TESTS + 1))

# Round trip: for every FCode file and ROM image, detok -s must print
# source that toke turns back into the same bytes, and so must detok -m -s,
# which reads it as the FCode of Apple's Open Firmware.  This runs outside
# the tests directory, so it adds no result files.
mkdir "$WORKDIR/roundtrip"
for f in $(find . -type f \( -name '*.fc' -o -name '*.rom' \) | LC_ALL=C sort); do
	[ -r "$f" ] || continue
	for m in "" -m; do
		n=$(echo "${f#./}$m" | tr / _)
		detok $m -s "$f" > "$WORKDIR/roundtrip/$n.fth" 2>&1
		(cd "$WORKDIR/roundtrip" && toke -o "$n.out" "$n.fth" > "$n.Log" 2>&1)
		if ! cmp -s "$f" "$WORKDIR/roundtrip/$n.out"; then
			echo "FAIL: ${f#./}: detok $m -s and toke do not give the same bytes"
			FAILURES=$((FAILURES + 1))
		fi
		TESTS=$((TESTS + 1))
	done
done

# detok -s -i decompiles broken-length images into valid Forth for toke.
if ! (cd "$WORKDIR" && sh "$SRCDIR/source-ignore-length.sh"); then
	echo "FAIL: detok -s -i with broken lengths"
	FAILURES=$((FAILURES + 1))
fi
TESTS=$((TESTS + 1))

if ! (cd "$WORKDIR" && sh "$SRCDIR/vocabulary.sh"); then
	echo "FAIL: FCode vocabulary"
	FAILURES=$((FAILURES + 1))
fi
TESTS=$((TESTS + 1))

# Collect the results: every result file created or changed by the tests.
chmod -R u+rwX "$WORKDIR/tests"
find . -type f -newer "$WORKDIR/.start" | sed 's#^\./##' | LC_ALL=C sort |
while IFS= read -r f; do
	is_result "$f" && echo "$f"
done > "$WORKDIR/results"

while IFS= read -r f; do
	case $f in
	*.fc) ;;
	*) normalize "$f" ;;
	esac
done < "$WORKDIR/results"

if $UPDATE; then
	rm -rf "$EXPECTED"
	mkdir -p "$EXPECTED"
	tar cf - -T "$WORKDIR/results" | (cd "$EXPECTED" && tar xf -)
	echo "Updated $(wc -l < "$WORKDIR/results" | tr -d ' ') expected" \
	     "results from $TESTS tests in $EXPECTED"
	exit 0
fi

if [ ! -d "$EXPECTED" ]; then
	echo "error: $EXPECTED does not exist; run with --update first." >&2
	exit 2
fi

(cd "$EXPECTED" && find . -type f | sed 's#^\./##' | LC_ALL=C sort) \
	> "$WORKDIR/expected"

while IFS= read -r f; do
	if [ ! -f "$f" ]; then
		echo "FAIL: $f: expected, but not produced"
		FAILURES=$((FAILURES + 1))
	elif ! cmp -s "$EXPECTED/$f" "$f"; then
		echo "FAIL: $f: differs from expected result"
		case $f in
		*.fc)	cmp "$EXPECTED/$f" "$f" ;;
		*)	diff -u "$EXPECTED/$f" "$f" | sed -n '3,40p' ;;
		esac
		FAILURES=$((FAILURES + 1))
	fi
done < "$WORKDIR/expected"

while IFS= read -r f; do
	if [ ! -f "$EXPECTED/$f" ]; then
		echo "FAIL: $f: produced, but not expected"
		FAILURES=$((FAILURES + 1))
	fi
done < "$WORKDIR/results"

echo "$TESTS tests, $(wc -l < "$WORKDIR/expected" | tr -d ' ') result files," \
     "$FAILURES failures."
[ "$FAILURES" -eq 0 ]
