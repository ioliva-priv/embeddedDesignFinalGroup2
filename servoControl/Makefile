# Build on the DE10-Nano with make. For cross-compiling, supply CROSS_COMPILE.
TARGET = spider
CROSS_COMPILE ?=
CXX = $(CROSS_COMPILE)g++
CXXFLAGS = -g -Wall -pthread -std=gnu++11
LDLIBS = -pthread -lrt

ifdef SOCEDS_DEST_ROOT
CPPFLAGS += -I$(SOCEDS_DEST_ROOT)/ip/altera/hps/altera_hps/hwlib/include
endif

SOURCES = Main.cpp LightAlignment.cpp MMap.cpp Motor.cpp SpiderLeg.cpp \
          LightSensors.cpp LightDecision.cpp MovingAverage.cpp

# The repo includes old binaries and objects. Always build spider from source.
.PHONY: all $(TARGET) clean
all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $^ $(LDFLAGS) $(LDLIBS) -o $@

server: server.o
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

client: client.o
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) server.o client.o *~
