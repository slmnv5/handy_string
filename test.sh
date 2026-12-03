#!/bin/bash

clear
rm *.so *.bin 2>/dev/null

gcc -Wall -Wextra -g -fsanitize=address,undefined handy_string.c test.c -o test.bin

./test.bin



