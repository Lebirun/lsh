



printf '%s\n' \|\&\;\<\>\(\)\$\`\\\"\'





printf '%s\n' *?[



printf 'arg one: %s; arg two: %s\n' with\ space with\	tab



printf 'arg one: %s; arg two: %s\n' without \



	newline



printf 'arg one: %s; arg two: %s\n' without\



whitespace 'arg two'









printf '%s\n' '|&;<>()$`\"'









printf '%s\n' "|&;<>()'\""









lval=2



rval=3



printf '%s\n' "$lval + ${rval} = $((lval+rval))"





printf '%s\n' "cmd 1: $(echo "cmd 1")"



printf '%s\n' "cmd 2: `echo "cmd 2"`"





printf '%s\n' "cmd 3: $(echo $(echo "cmd 3"))"









printf '%s\n' "cmd 4: `echo "cmd 4"`"









printf '%s\n' "\$\`\"\\\



test"





printf '%s\n' "\|\&\;\<\>\(\)\'"



