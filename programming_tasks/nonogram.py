import resource
import subprocess


def get_next_line() -> str:
    line:str = ""
    while True:
        line = input()
        if not line.startswith("c"):
            return line

_, rows, cols = get_next_line().split()
rows, cols = int(rows), int(cols)

clauses = []


def add_clauses(numbers, variables):    
    posibilities = []
    def gen_posibilities(numbers, variables, _from, posibility):
        if len(numbers) == 0:
            posibilities.append(posibility)
            return
        for i in range(_from, len(variables)):
            if sum(numbers) + len(numbers) - 1 > len(variables) - i:
                return
            number = numbers[0]
            gen_posibilities(numbers[1:], variables, i+number+1, posibility + [(i, i+number-1)])
    
    gen_posibilities(numbers, variables, 0, [])
    
    possible_solutions = []
    for posibility in posibilities:
        solution = [-x for x in variables]
        for _start, _end in posibility:
            for i in range(_start, _end+1):
                solution[i] = variables[i]
        possible_solutions.append(solution)
    
    assert(len(possible_solutions) > 0)
    clauses.append(possible_solutions)


for row in range(rows):
    numbers = list(map(int, get_next_line().split()))
    numbers.pop() # pop zero
    variables = [x + row * cols + 1 for x in range(cols)]
    add_clauses(numbers, variables)

for col in range(cols):
    numbers = list(map(int, get_next_line().split()))
    numbers.pop() # pop zero
    variables = [col + x * cols + 1 for x in range(rows)]
    add_clauses(numbers, variables)

with open("nonogram.sat", "w") as f:
    for idx, possible_sol in enumerate(clauses):
        if idx != len(clauses) - 1:
            print("(and", file=f)
        for idx2, solution in enumerate(possible_sol):
            if idx2 != len(possible_sol) - 1:
                print("(or ", end="", file=f)
            for idx3, literal in enumerate(solution):
                if idx3 != len(solution) - 1:
                    print("(and ", end="", file=f)
                if literal < 0:
                    print(f"(not x{-literal}) ", end="", file=f)
                else:
                    print(f"x{literal} ", end="", file=f)
            for _ in range(len(solution) - 1):
                print(")", end="", file=f)
            print(file=f)
        for _ in range(len(possible_sol) - 1):
            print(")", end="", file=f)
    for _ in range(len(clauses) - 1):
        print(")", end="", file=f)

# set unlimited stack for sat_solver
resource.setrlimit(resource.RLIMIT_STACK, (resource.RLIM_INFINITY, resource.RLIM_INFINITY))
output = subprocess.check_output(["../sat_solver", "--no-restart", "-s", "nonogram.sat"])

print(output.decode("utf-8"))
print("found solution")

solution = output.decode("utf-8").splitlines()[-1].split()
for y in range(rows):
    for x in range(cols):
        print("#" if solution[y * cols + x] == "1" else " ", end="")
    print()
