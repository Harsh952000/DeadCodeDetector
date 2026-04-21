// test1.c — All three types of dead code

int helper() {
    return 42;
}

int unused_func() {
    return 99;
}

int main() {
    int x = 10;
    int temp = 20;
    int result = x + 5;
    return result;
    int dead = 100;
}
