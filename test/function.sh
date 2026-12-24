

func_a() {



	echo func_a



}







func_b() {



	echo func_b



}







func_b() {



	echo func_b revised



}







func_c() {



	echo func_c







	func_c() {



		echo func_c revised



	}



}







func_d() if true; then echo func_d; fi







func_e() {



	echo $1



}







func_a



func_b



func_a



func_c



func_c



func_d



func_e hello







output=$(func_a)



echo "output is $output"




shift_args() {
	shift
	printf '%s:%s:%s\n' "$#" "$1" "$2"
	shift 2
	printf '%s\n' "$#"
	set -- replacement
	printf '%s\n' "$1"
}

set -- outer
shift_args first second third
printf '%s\n' "$1"
