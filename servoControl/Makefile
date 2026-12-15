# Compiles Spider Robot program

TARGET = spider

CROSS_COMPILE = arm-linux-gnueabihf-
CFLAGS = -g -Wall -pthread -std=gnu++11 -I ${SOCEDS_DEST_ROOT}/ip/altera/hps/altera_hps/hwlib/include
LDFLAGS =  -g -Wall -pthread  -lstdc++  -lrt
CC = $(CROSS_COMPILE)g++

all: $(TARGET)

server: server.o
	$(CC) $(LDFLAGS) $^ -o $@

client: client.o
	$(CC) $(LDFLAGS) $^ -o $@

$(TARGET): Main.o LightAlignment.o MMap.o LEDControl.o Motor.o SpiderLeg.o LightSensors.o LightDecision.o MovingAverage.o
	$(CC) $(LDFLAGS)  $^ -o $@ 

%.o : %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

# Build from sources rather than reusing the repo's prebuilt object files.
ALIGN_SOURCES = Main.cpp LightAlignment.cpp MMap.cpp Motor.cpp SpiderLeg.cpp LightSensors.cpp LightDecision.cpp MovingAverage.cpp

.PHONY: align
align:
	$(CC) $(CFLAGS) $(ALIGN_SOURCES) $(LDFLAGS) -o spider-align

.PHONY: clean
clean:
	rm -f $(TARGET) *.a *.o *~
