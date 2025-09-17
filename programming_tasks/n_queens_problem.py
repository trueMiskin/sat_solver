n = int(input())

clauses = []

for row in range(n):
    clause = []
    # at least one queen in each row
    for column in range(n):
        clause.append(row*n+column+1)
    clauses.append(clause)

    for column in range(n):
        # at most one queen in each row
        for k in range(column+1, n):
            clauses.append([-(row*n+column+1), -(row*n+k+1)])
        # at most one queen in each column
        for k in range(row+1, n):
            clauses.append([-(row*n+column+1), -(k*n+column+1)])
        # at most one queen in each diagonal
        for k in range(1, n-column):
            if row+k < n and column+k < n:
                clauses.append([-(row*n+column+1), -((row+k)*n+column+k+1)])
            if row-k >= 0 and column+k < n:
                clauses.append([-(row*n+column+1), -((row-k)*n+column+k+1)])

print("p cnf", n**2, len(clauses))
for clause in clauses:
    print(" ".join(map(str, clause)), "0")
