int compute(int a, int b) {
    int sum = a + b;
    int diff = a - b;
    int unused_var = 42;
    int result = sum * diff;
    return result;
}

int factorial(int n) {
    int result = 1;
    int i = 1;
    for (int j = 1; j <= n; j = j + 1) {
        result = result * j;
    }
    return result;
}

int search(int arr, int n, int target) {
    int found = 0;
    int i = 0;
    while (i < n) {
        if (arr == target) {
            found = 1;
        }
        i = i + 1;
    }
    return found;
}

int dead_branch_example(int x) {
    int result = 0;
    if (1 > 2) {
        result = 100;
    } else {
        result = x * 2;
    }
    return result;
}

int loop_invariant_example(int n, int a, int b) {
    int total = 0;
    int i = 0;
    while (i < n) {
        int fixed = a * b;
        total = total + fixed;
        i = i + 1;
    }
    return total;
}

int unused_helper() {
    return 99;
}

int main() {
    int a = 10;
    int b = 5;
    int r1 = compute(a, b);
    int r2 = factorial(b);
    int r3 = search(a, 10, 5);
    int r4 = dead_branch_example(a);
    int r5 = loop_invariant_example(100, a, b);
    int total = r1 + r2 + r3 + r4 + r5;
    return total;
}
