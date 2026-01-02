



















echo "-> if..fi with true condition"



if true



then



	echo pass



fi







echo "-> if..fi with false condition"



if false



then



	echo >&2 "fail: This branch should not have run" && exit 1



fi



echo pass







echo "-> if..else..fi with true condition"



if true



then



	echo pass



else



	echo >&2 "fail: This branch should not have run" && exit 1



fi







echo "-> if..else..fi with false condition"



if false



then



	echo >&2 "fail: This branch should not have run" && exit 1



else



	echo pass



fi







echo "-> if..else..fi with true condition"



if true



then



	echo pass



else



	echo >&2 "fail: This branch should not have run" && exit 1



fi







echo "-> if..else..elif..fi with false condition"



if false



then



	echo >&2 "fail: This branch should not have run" && exit 1



elif true



then



	echo pass



else



	echo >&2 "fail: This branch should not have run" && exit 1



fi







echo "-> test exit status"



if true



then



	( exit 10 )



else



	( exit 20 )



fi



[ $

if false



then



	( exit 10 )



else



	( exit 20 )



fi



[ $





echo "-> test alternate syntax"





if true; then true; fi



if true; then true; else true; fi



if true; then true; elif true; then true; else true; fi



