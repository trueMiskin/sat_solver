set -eu

[ -d benchmarks ] || mkdir benchmarks
for test in "02" "03";
do
    echo "params,#decisions,#propagations,#learned clauses,#deleted clauses,time (ms)" > "benchmarks/test1_uuf150-${test}.csv"
    for x in "--lbd="{3,6,9,12,15}" --short="{15,30,60}" --db="{1000,2000,4000}" --db-inc="{150,300,600};
    do
        printf -- "$x,"; ./sat_solver --no-restart --watch --csv --seq $x "tests/uuf150-${test}.cnf";
    done >> "benchmarks/test1_uuf150-${test}.csv"
    echo "params,#decisions,#propagations,#learned clauses,#deleted clauses,time (ms)" > "benchmarks/test2_uuf150-${test}.csv"
    for x in {"--seq","--jw","--vsids"}" "{"--no-restart","--geometric","--luby"};
    do
        printf -- "$x,"; ./sat_solver --watch --csv $x "tests/uuf150-${test}.cnf";
    done >> "benchmarks/test2_uuf150-${test}.csv"
done