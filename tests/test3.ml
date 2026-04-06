// test3.ml — if/else + constant expressions
int a = 10 * 2 + 5;   // folds to 25
int b = 100 / 4;       // folds to 25
int x = 0;

if (a == b) {
    x = a + b;         // folds to 50
} else {
    x = 0;
}
print(x);
