





lla () {



	ls -la



}







alias ll="ls -l"







command -v if



echo "exists if $?"



command -v cd



echo "exits cd $?"



command -v ls



echo "exists ls $?"



command -v ll



echo "exists ll $?"



command -v lla



echo "exists lla $?"



command -v idontexists



if [ $? -ne 0 ]



then



	echo "ok"



else



	echo "ko"



fi

alias short='echo expanded'
alias long_alias_name=echo
short first && long_alias_name second
eval 'echo eval first' '&& echo eval second'
command true && echo 'command called a builtin'
