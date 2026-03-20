def generate_mask(dist):
    mask = 0

    for x in range(7):          # columns (0..6)
        for y in range(7):      # rows (0..6)
            dx = abs(x - 3)
            dy = abs(y - 3)

            if dx + dy == dist:
                bit_index = x * 8 + y   # 8-bit stride per column
                mask |= (1 << bit_index)

    return mask

def print_mask(mask):
    for y in reversed(range(7)):   # top row first
        for x in range(7):
            bit_index = x * 8 + y
            bit = (mask >> bit_index) & 1
            print(bit, end=' ')
        print()
    print()

for d in [1, 2, 3, 4]:
    m = generate_mask(d)
    print(f"dist {d}: 0x{m:016X}")

    # print_mask(m)