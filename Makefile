all: lab6

lab6: main.cpp part1.cpp part2.cpp lab6.h
	g++ -Wall -std=c++17 main.cpp part1.cpp part2.cpp -o lab6

clean:
	rm -f lab6
