#!/bin/bash
# CA3 test runner. Run from the project root:  bash tests/run_tests.sh
# It rebuilds the program, deletes data/shelters.dat, runs every test in order,
# writes the output to tests/CA3_test_evidence.txt and finally leaves the sample data in data/.
g++ -std=c++11 -Wall -Wextra -pedantic -o shelter src/main.cpp || exit 1
OUT=tests/CA3_test_evidence.txt
MENU='^(1\. Add new shelter|2\. View all shelters|3\. Search shelter by ID|4\. View shelter by record number|5\. Update shelter details|6\. Check in / check out people|7\. Delete shelter|8\. View shelters sorted by free places|0\. Exit)$'
rm -f data/shelters.dat data/shelters.tmp
echo "CA3 TEST EVIDENCE - Earthquake Shelter Occupancy Manager" > $OUT
echo "Generated: $(date)" >> $OUT

heading() {
    echo "" >> $OUT
    echo "================================================================" >> $OUT
    echo "$1" >> $OUT
    echo "================================================================" >> $OUT
}

run() {   # run "<title>" "<input text>"
    heading "$1"
    echo "Keyboard input (each line = Enter): $(printf "$2" | tr "\n" "~" | sed "s/~/ , /g")" >> $OUT
    echo "----------------------------------------------------------------" >> $OUT
    printf "$2" | timeout 10 ./shelter | grep -v "^$" | grep -v "=====" | grep -Ev "$MENU" >> $OUT
}

SAMPLE='1\n2\n101\nGovt School\nSector 5\n200\n150\n8\n1\n1\n102\nCommunity Hall\nModel Town\n100\n100\n1\n3\n103\nPark Tent Camp\nNorth Zone\n50\n10\n12\n1\n2\n104\nCity Public School\nGround Road\n1000\n850\n30\n1\n1\n105\nTemple Dharamshala\nOld City\n80\n30\n1\n3\n106\nRiver Bank Camp\nEast Zone\n120\n20\n25\n'

run "T1  Empty file: every option must cope with no data" \
    '2\n3\n1\n4\n5\n1\n6\n1\n7\n1\n8\n0\n'

run "T2  Create 6 shelters (General, School, Tent) + duplicate ID" \
    "${SAMPLE}1\n1\n101\n0\n"

run "T3  RESTART: data and shelter types must still be there" \
    '2\n8\n0\n'

run "T4  Validation while adding (bad ID, empty/long text, bad numbers)" \
    '1\n2\nabc\n0\n107\n\nA very very long shelter name here\nDev Hall\nZone 9\n0\n6000\n100\n150\n-1\n40\n0\n5\n2\n0\n'

run "T5  Search by ID: found and not found" \
    '3\n103\n3\n999\n0\n'

run "T6  View by record number (random access with seekg)" \
    '4\n2\n4\n0\n9\n5\n0\n'

run "T7  Safe update: confirm, cancel, limits, unknown ID" \
    '5\n101\n1\nGovt Senior School\ny\n5\n101\n3\n100\n220\ny\n5\n102\n4\n50\nn\n5\n103\n5\n0\n20\ny\n5\n102\n5\n0\n5\n101\n0\n5\n999\n5\n105\n2\nOld City Ward 1\nmaybe\ny\n2\n0\n'

run "T8  RESTART: confirmed updates saved, cancelled update not saved" \
    '2\n0\n'

run "T9  Check in / check out (operator += and -=)" \
    '6\n105\n20\ny\n6\n105\n100\n6\n105\n-60\n6\n105\n-10\nn\n6\n105\n0\n6\n102\n1\n6\n105\nabc\n-10\ny\n6\n999\n2\n0\n'

run "T10 Sorted view (operator <)" \
    '8\n0\n'

run "T11 Safe delete: not found, cancel, double confirm, first, middle, last, re-add" \
    '7\n999\n7\n105\nn\n7\n106\ny\nn\n7\n102\ny\ny\n7\n101\ny\ny\n2\n3\n102\n1\n1\n102\nRebuilt Hall\nModel Town\n100\n0\n7\n102\ny\n2\n0\n'

run "T12 RESTART: file must match the array after the deletes" \
    '2\n0\n'

heading "FILE CHECK after T12: size of data/shelters.dat"
echo "$(ls -l data/shelters.dat | awk '{print $5}') bytes = $(( $(ls -l data/shelters.dat | awk '{print $5}') / 80 )) records x 80 bytes" >> $OUT

rm -f data/shelters.dat
run "T13 Delete the only shelter, then restart" \
    '1\n1\n201\nOnly Camp\nHill Road\n10\n0\n7\n201\ny\n2\n0\n'
echo "After the delete, file size = $(ls -l data/shelters.dat | awk '{print $5}') bytes" >> $OUT
run "T13b RESTART with the empty file" '2\n0\n'

rm -f data/shelters.dat
heading "T14 Storage limit: add 50 shelters (all with the same free places), try a 51st, then sort"
INPUT=""
for i in $(seq 1 50); do INPUT="${INPUT}1\n1\n$i\nCamp $i\nArea $i\n10\n0\n"; done
INPUT="${INPUT}1\n2\n8\n0\n"
printf "$INPUT" | timeout 20 ./shelter > /tmp/t14.txt
echo "Shelters saved: $(grep -c 'Shelter saved to file' /tmp/t14.txt)" >> $OUT
grep "Storage full" /tmp/t14.txt >> $OUT
grep "Total shelters" /tmp/t14.txt >> $OUT
echo "File size = $(ls -l data/shelters.dat | awk '{print $5}') bytes (50 x 80 = 4000)" >> $OUT
awk '/^--- Shelters sorted/{f=1;next} f && /^ID:/{print $2}' /tmp/t14.txt > /tmp/ids.txt
if sort -n /tmp/ids.txt | cmp -s - /tmp/ids.txt; then echo "Sorted view: shelters with equal free places keep their file order: yes ($(wc -l < /tmp/ids.txt) listed)" >> $OUT; else echo "Sorted view: file order NOT kept" >> $OUT; fi

rm -f data/shelters.dat
run "T15 Main menu: text, out-of-range and negative choices" \
    '9\nxyz\n-1\n0\n'

heading "T16 Unsafe data files are refused (program must not corrupt them)"
mkrec() {   # one valid 80-byte record: type $1, ID 1, name A, area B, capacity 10, occupied 0, extra 0
    printf "\\x$1\\x00\\x00\\x00\\x01\\x00\\x00\\x00"; printf 'A'; head -c 29 /dev/zero
    printf 'B'; head -c 29 /dev/zero; printf '\x0a\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00'
}
refused() {   # refused "<what is wrong>"  (the file is already prepared)
    cp data/shelters.dat /tmp/before.dat
    echo "$1" >> $OUT
    printf '0\n' | timeout 10 ./shelter | grep -v "^$" >> $OUT; echo "exit code: ${PIPESTATUS[1]}" >> $OUT
    if cmp -s data/shelters.dat /tmp/before.dat; then echo "data file unchanged: yes" >> $OUT; else echo "data file unchanged: NO" >> $OUT; fi
}
head -c 144 /dev/zero > data/shelters.dat
refused "a) 144 bytes (old 72-byte format, size not a multiple of 80):"
mkrec 09 > data/shelters.dat
refused "b) valid values but unknown type code 9:"
head -c 4080 /dev/zero > data/shelters.dat
refused "c) 51 records (more than the limit of 50):"
head -c 80 /dev/zero > data/shelters.dat
refused "d) record with invalid values (ID 0, capacity 0, empty text):"
{ mkrec 01; mkrec 02; } > data/shelters.dat
refused "e) the same ID 1 in two records:"
{ printf '\x01\x00\x00\x00\x01\x00\x00\x00'; head -c 30 /dev/zero | tr '\0' 'A'; printf 'B'; head -c 29 /dev/zero
  printf '\x0a\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00'; } > data/shelters.dat
echo "f) name field of 30 letters with no end marker (must load safely, shows 29 letters):" >> $OUT
printf '2\n0\n' | timeout 10 ./shelter | grep "^ID" >> $OUT
rm -f data/shelters.dat

heading "T17 Input ends suddenly (no hang, no crash)"
echo "a) no input at all:" >> $OUT
printf '' | timeout 10 ./shelter | grep -v "^$" | grep -v "=====" | grep -Ev "$MENU" >> $OUT; echo "exit code: ${PIPESTATUS[1]}" >> $OUT
echo "b) input ends in the middle of adding a shelter:" >> $OUT
printf '1\n2\n301\nHalf Done\n' | timeout 10 ./shelter | grep -v "^$" | grep -v "=====" | grep -Ev "$MENU" >> $OUT; echo "exit code: ${PIPESTATUS[1]}" >> $OUT
echo "Data file after b): $(ls data/shelters.dat 2>&1 | head -1) (nothing was saved)" >> $OUT

heading "T18 Memory check with AddressSanitizer (leaks, bad access)"
if g++ -std=c++11 -g -fsanitize=address,undefined -o shelter_asan src/main.cpp 2>/dev/null; then
    rm -f data/shelters.dat
    printf "${SAMPLE}5\n101\n1\nNew Name\ny\n5\n102\n4\n50\nn\n6\n105\n10\ny\n7\n101\ny\ny\n7\n106\ny\nn\n8\n2\n3\n103\n4\n1\n0\n" | ./shelter_asan > /tmp/asan_out.txt 2> /tmp/asan_err.txt
    echo "Exit code: $?" >> $OUT
    if [ -s /tmp/asan_err.txt ]; then cat /tmp/asan_err.txt >> $OUT; else echo "No errors and no memory leaks reported (add, update, cancel, check-in, delete, sort, search, exit)." >> $OUT; fi
    rm -f shelter_asan
else
    echo "AddressSanitizer is not available with this compiler; this test was skipped." >> $OUT
fi

heading "T18b new / delete balance (every object created must be deleted, even if the input ends suddenly)"
g++ -std=c++11 -o shelter_cnt src/main.cpp tests/alloc_counter.cpp
rm -f data/shelters.dat
printf "${SAMPLE}0\n" | ./shelter > /dev/null
count() {   # count "<what happens>" "<input>"
    printf "%-52s %s\n" "$1" "$(printf "$2" | ./shelter_cnt 2>&1 >/dev/null | tail -1)" >> $OUT
}
count "normal session (update, check in, delete, sort):" '5\n101\n1\nNew Name\ny\n6\n105\n10\ny\n7\n106\ny\ny\n8\n0\n'
count "input ends at the menu:" ''
count "input ends while adding a shelter:" '1\n2\n301\nHalf Done\n'
count "input ends while updating (draft exists):" '5\n101\n1\nNew name'
count "input ends at the confirmation of an update:" '5\n101\n1\nNew name\n'
count "input ends at the confirmation of a check in:" '6\n105\n10\n'
count "input ends at the confirmation of a delete:" '7\n101\n'
rm -f shelter_cnt

# Leave the sample data in data/
rm -f data/shelters.dat data/shelters.tmp
printf "${SAMPLE}0\n" | ./shelter > /dev/null
echo "Done. Evidence written to $OUT"
