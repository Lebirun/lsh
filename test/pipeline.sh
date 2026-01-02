





echo "Pipeline with 1 command"



echo "a b c d"







echo "Pipeline with 2 commands"



echo "a b c d" | sed s/b/B/







echo "Pipeline with 3 commands"



echo "a b c d" | sed s/b/B/ | sed s/c/C/







echo "Pipeline with bang"



! false



echo $?







echo "Pipeline with unknown command"



idontexist



echo $? 







echo "Pipeline with subshell"



(echo "a b"; echo "c d") | sed s/c/C/









echo "Pipeline with brace group"



{ echo "a b"; echo "c d"; } | sed s/c/C/



























