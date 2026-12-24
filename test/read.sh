









printf | read a



echo $?







i=0







printf "a\nb\nc\n" | while read line; do



  printf "%s\n" "${line:-blank}"







  i=$((i+1))







  [ $i -gt 10 ] && break



done







[ $i = 3 ] && echo "correct!"




(
	dir=${TMPDIR:-/tmp}/lsh-read-$$
	mkdir "$dir" || exit 1
	printf '%4093s: && echo buffered' '' > "$dir/script"
	. "$dir/script"
	status=$?
	rm -f "$dir/script"
	rmdir "$dir"
	exit "$status"
)
