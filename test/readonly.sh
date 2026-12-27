





echo "Print read-only parameters after setting one"



readonly lsh_readonly_param=b



readonly -p | grep lsh_readonly_param | wc -l













