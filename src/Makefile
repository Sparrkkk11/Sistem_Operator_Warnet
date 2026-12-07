TARGET = main.exe
SRCS = main.c library/billing.c
CFLAGS = -Ilibrary

all:
	@gcc $(CFLAGS) $(SRCS) -o $(TARGET)

run: all
	@./$(TARGET)

clean:
	@del /Q /F $(TARGET)

dev: all run clean