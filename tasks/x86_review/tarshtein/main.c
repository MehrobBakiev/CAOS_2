#include <stdio.h>
#include <stdint.h>

char tar[1<<25];

size_t wrap(const char* tar);

int main() {
	fread(tar, 1, sizeof(tar), stdin);
	printf("%zu\n", wrap(tar));
}
