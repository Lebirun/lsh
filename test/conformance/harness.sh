#!/usr/bin/env sh

dir=$(dirname "$0")



testcase="$1"



stdout="${testcase%%.sh}.stdout"









lsh=${TEST_SHELL:-${LSH:-./lsh}}







actual_out=$("$lsh" "$testcase")



actual_ret=$?







if [ -f "$stdout" ]



then



	stdout="$(cat "$stdout")"



	if [ "$stdout" != "$actual_out" ]



	then



		exit 1



	fi



fi







exit $actual_ret



