





echo >&2 "Returns immediately"



(wait)







echo >&2 "Run asynchronous list and wait"



echo a &



wait $!







echo >&2 "Run two asynchronous lists in parallel and wait"



echo a &



p1=$!



echo a &



wait $p1



s1=$?



wait $!



s2=$?



echo Job 1 exited with status $s1



echo Job 2 exited with status $s2



















