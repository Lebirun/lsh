#!/usr/bin/env sh

testcase=$1







ref_sh=${REF_SH:-sh}
lsh=${LSH:-./lsh}

lsh_out=$("$lsh" "$testcase")
lsh_ret=$?

ref_out=$("$ref_sh" "$testcase")
ref_ret=$?

if [ $lsh_ret -ne $ref_ret ] || [ "$lsh_out" != "$ref_out" ]
then
	echo >&2 "$testcase: mismatch"
	echo >&2 ""
	echo >&2 "lsh: $lsh_ret"
	echo >&2 "$lsh_out"
	echo >&2 ""
	echo >&2 "ref ($ref_sh): $ref_ret"
	echo >&2 "$ref_out"
	echo >&2 ""
	exit 1
fi
