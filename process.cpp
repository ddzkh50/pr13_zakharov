#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace std;

int main(int arg1, char** arg2){
    if (arg1 > 3 || arg1 < 3){
        cout << "\nUsage: [first] [last]\n";
        return 1;
    }

    int first = atoi(arg2[1]);
    int last = atoi(arg2[2]);
    int count = 0;

    for (int i = first; i <= last; i++) {
        bool isSimple = true;

        for (int j = 2; j <= sqrt(i); j++) {
            if (i % j == 0) {
                isSimple = false;
                break;
            }
        }

        if (isSimple && i >= 2) {
            count++;
        }
    }

    cout << "\nNumber of simple numbers: " << count;
    return 0;
}
