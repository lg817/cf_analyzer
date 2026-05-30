CC = gcc
CFLAGS = -Wall -O2 -I. -Iinclude
LIBS = -lcurl -lm

OBJS = main.o utils.o http_client.o json_parser.o user_api.o rating_api.o \
       submission_api.o contest_api.o analyzer.o report_generator.o multi_user.o cJSON.o

TARGET = cf_analyzer.exe

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) *.html

.PHONY: all clean