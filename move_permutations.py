import itertools

D_UP = 0
D_DOWN = 1
D_LEFT = 2
D_RIGHT = 3

def swap_left_right(perm):
    return tuple(
        D_RIGHT if x == D_LEFT else
        D_LEFT if x == D_RIGHT else
        x
        for x in perm
    )

# Start with all permutations in a set
remaining = set(itertools.permutations([D_UP, D_DOWN, D_LEFT, D_RIGHT]))

result = []

while remaining:
    # Take one permutation
    perm = remaining.pop()
    result.append(perm)

    # Compute its mirror (LEFT <-> RIGHT)
    mirror = swap_left_right(perm)

    # If mirror still exists, output it next and remove it
    if mirror in remaining:
        remaining.remove(mirror)
        result.append(mirror)

names = ["D_UP", "D_DOWN", "D_LEFT", "D_RIGHT"]

# Print results
for i, perm in enumerate(result):
    print("{" + ", ".join(names[x] for x in perm) + "},")
