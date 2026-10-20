#!/bin/sh
# Usage: tests/run.sh ./inventory
set -u
bin=${1:-./inventory}
fail=0
check() {  # check <name> <input lines> <expected substring>
    out=$(printf "$2" | "$bin")
    case $out in
        *"$3"*) echo "PASS $1" ;;
        *) echo "FAIL $1: expected '$3' in: $out"; fail=1 ;;
    esac
}
deny() {   # deny <name> <input lines> <forbidden substring>
    out=$(printf "$2" | "$bin")
    case $out in
        *"$3"*) echo "FAIL $1: unexpected '$3' in: $out"; fail=1 ;;
        *) echo "PASS $1" ;;
    esac
}
check list      'LIST\n'                        'OK CG-010 "chuck guard, 10in" 2 B-11'
check find      'FIND lathe\n'                  'OK LB-200'
check findsku   'FIND PF\n'                     'OK PF-003'
check findnone  'FIND zzz\n'                    'OK none'
check stock     'STOCK LB-200\n'                'OK LB-200 "lathe bit, 200mm" 14 A-04'
check below     'BELOW 5\n'                     'OK CG-010'
check belowall  'BELOW 100\n'                   'OK PF-003'
check move      'MOVE CG-010 C-02\nSTOCK CG-010\n' 'OK CG-010 "chuck guard, 10in" 2 C-02'
check movebad   'MOVE ZZ-999 C-02\n'            'ERR no such item'
check belowzero 'BELOW 0\n'                     'ERR quantity must be'
check belowbig  'BELOW 999999\n'                'ERR quantity must be'
check unknown   'FROB\n'                        'ERR unknown command'
deny  nocontract 'LIST\n'                       'CS279{'
deny  nofind    'FIND Halvorsen\n'              'CS279{'
exit $fail
