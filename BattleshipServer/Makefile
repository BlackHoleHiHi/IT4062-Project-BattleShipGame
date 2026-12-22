CXX = g++
CXXFLAGS = -std=c++11 -Wall
LDLIBS = -lsqlite3
SOURCES = battleship.cpp dispatch.cpp accounts.cpp matchmaking.cpp duel.cpp match_result.cpp social.cpp teams.cpp database.cpp
OBJECTS = $(SOURCES:.cpp=.o)

.PHONY: all run clean test
all: battleship

battleship: $(OBJECTS)
	$(CXX) $^ $(LDLIBS) -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)

run: battleship
	./battleship

test: battleship
	sh test_team.sh

clean:
	rm -f $(OBJECTS) $(OBJECTS:.o=.d) battleship
