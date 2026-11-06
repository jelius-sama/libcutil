#include <cutil.h>
#include <stdio.h>

int main() {
    printf("libcutil version %d.%d.%d\n", get_version().major,
           get_version().minor, get_version().patch);
    printf("34 + 35 = %d\n", add(34, 35));
    return 0;
}
