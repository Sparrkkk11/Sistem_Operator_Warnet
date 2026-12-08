TARGET = main.exe
SRCS = main.c library/billing.c library/algorithm.c library/ui.c
CFLAGS = -Wall -Wextra -Ilibrary

all:
	@gcc $(CFLAGS) $(SRCS) -o $(TARGET)

run: all
	@$(TARGET)

clean:
	@if exist $(TARGET) del /Q /F $(TARGET)

dev: all run clean
