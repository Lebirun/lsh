





echo ""



echo "Tilde Expansion"



echo ~ ~/stuff ~/"stuff" "~/stuff"



echo '~/stuff' ~"/stuff" "/"~ "a"~"a"



echo ~root



a=~/stuff



echo $a



a=~/foo:~/bar:~/baz



echo $a







echo ""



echo "Parameter Expansion"



a=a



b=B



hello=hello



null=""



echo $a ${b} ">$a<"



echo \$a '$a'



echo ${a:-BAD} ${idontexist:-GOOD} ${null:-GOOD} ${idontexist:-}



echo ${a-BAD} ${idontexist-GOOD} ${null-BAD} ${null-}



echo ${c:=GOOD} $c; echo ${c:=BAD} $c; c=""; echo ${c:=GOOD} $c; unset c



echo ${c=GOOD} $c; echo ${c=BAD} $c; c=""; echo ${c=BAD} $c; unset c



echo ${a:+GOOD} ${idontexist:+BAD} ${null:+BAD} ${idontexist:+}



echo ${a+GOOD} ${idontexist+BAD} ${null+GOOD} ${null+}



echo ${





nargs() {



	echo "$#"



}







set a 'b   c' d '	e'



echo $*



nargs $*



echo "$*"



nargs "$*"



echo $@



nargs $@



echo "$@"



nargs "$@"



echo "1  $@  2"



nargs "1  $@  2"



echo ${null:-"$@"}



nargs ${null:-"$@"}



(



	IFS=':'



	asdf='a:s:d:f'



	echo $asdf



	nargs $asdf



)







echo "a



b"



echo 'a



b'



















foo=asdf



echo ${foo-bar}xyz}



foo=



echo ${foo-bar}xyz}



unset foo



echo ${foo-bar}xyz}















unset X



echo ${X:=abc}











set a b c



echo ${3:+posix}





posix=/usr/posix



echo ${



x=file.c



echo ${x%.c}.o





x=posix/src/std



echo ${x%%}







echo ""



echo "Command Substitution"



echo $(echo asdf)



echo `echo asdf`



echo $(



	echo a



	echo b



)



echo `



	echo asdf



`













