CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -D_WIN32_WINNT=0x0A00
CORE = Utils.cpp Vendor.cpp ChecklistTask.cpp TimelineEvent.cpp Expense.cpp \
       Budget.cpp User.cpp WeddingPlan.cpp Report.cpp SeedData.cpp TimelineGenerator.cpp \
       TingkatHarga.cpp PaketVendor.cpp Excel.cpp ChecklistOtomatis.cpp
DBLIB = -lmariadb -lws2_32

# Program konsol (demo), server web (dengan MySQL), dan program pengujian
all: wedora wedora_server wedora_test

wedora: main.cpp $(CORE)
	$(CXX) $(CXXFLAGS) main.cpp $(CORE) -o wedora

wedora_server: Server.cpp Database.cpp $(CORE)
	$(CXX) $(CXXFLAGS) -O1 Server.cpp Database.cpp $(CORE) -o wedora_server $(DBLIB) -pthread

wedora_test: tests.cpp $(CORE)
	$(CXX) $(CXXFLAGS) tests.cpp $(CORE) -o wedora_test

test: wedora_test
	./wedora_test

clean:
	rm -f wedora wedora_server wedora_test

.PHONY: all test clean
