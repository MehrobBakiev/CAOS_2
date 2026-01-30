#include <stdio.h>

char image[1<<25];

void wrap(char* image);

int main() {
	int size = fread(image, 1, sizeof(image), stdin);
	wrap(image);
	fwrite(image, 1, size, stdout);
}
