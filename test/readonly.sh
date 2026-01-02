





echo "Print read-only parameters after setting one"



readonly mrsh_readonly_param=b



readonly -p | grep mrsh_readonly_param | wc -l













