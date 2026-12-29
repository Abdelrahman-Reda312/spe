// The example from the course sheet, completed so that it compiles.
// The hand-written count[] / r counters are replaced by PROFILE_FUNCTION().
// Input file: four numbers - loop limits 1, 2 and 3, and the value j must
// exceed before f2 is called. The sheet uses 99 49 49 6.
#include <fstream>
#include <iostream>
#include "../src/profiler.h"
using namespace std;

int square(int x)
{
    PROFILE_FUNCTION();
    return x * x;
}

int cube(int x)
{
    PROFILE_FUNCTION();
    return x * x * x;
}

int f1(int a, int b)
{
    PROFILE_FUNCTION();
    int total = a + b;
    for (int i = 1; i <= 5; i++) {
        int s1 = square(i);
        int c1 = cube(i);
        total += s1 + c1;
    }
    return total;
}

int f2(int a, int b)
{
    PROFILE_FUNCTION();
    int total = a + b;
    for (int i = 1; i <= 5; i++) {
        int s1 = square(i);
        int c1 = cube(i);
        int c2 = cube(i);
        total += s1 + c1 + c2;
    }
    return total;
}

int main(int argc, char **argv)
{
    PROFILE_FUNCTION();
    int n1, n2, n3, threshold;
    ifstream in(argc > 1 ? argv[1] : "inputs/instructor_example.txt");
    if (!(in >> n1 >> n2 >> n3 >> threshold)) {
        cerr << "cannot read the input file" << endl;
        return 1;
    }
    for (int i = 1; i <= n1; i++) {
        int s = square(i);
        int c = cube(i);
        cout << i << " " << s << " " << c << "\n";
    }
    for (int i = 1; i <= n2; i++) {
        int s = square(i);
        cout << i << " " << s << "\n";
    }
    for (int j = 1; j <= n3; j++) {
        cout << "f1 " << f1(j, j + 1);
        if (j > threshold) cout << " f2 " << f2(j, j + 1);
        cout << "\n";
    }
    return 0;
}
