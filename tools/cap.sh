# Source this file, then: cap NAME 'command' ... writes captures/NAME.txt
cap() {
    name=$1; shift
    mkdir -p "$(dirname "captures/$name.txt")"
    : > "captures/$name.txt"
    for c in "$@"; do
        printf '$ %s\n' "$c" >> "captures/$name.txt"
        bash -c "$c" >> "captures/$name.txt" 2>&1
    done
}
