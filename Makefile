CC = gcc
CFLAGS = -Wall -Wextra -O2 -g -Iinclude -pthread
LDFLAGS = -pthread

# 源文件
SRCS = src/main.c \
       src/forward/engine.c \
       src/memory/zerocopy.c \
       src/lockless/queue.c \
       src/hal/hal_core.c \
       src/hal/hal_broadcom.c \
       src/hal/tcam.c \
       src/driver/dma_driver.c \
       src/driver/interrupt.c

# 目标文件
OBJS = $(SRCS:.c=.o)

# 可执行文件
TARGET = coreforward

# 默认目标
all: $(TARGET) demo

# 链接主程序
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)
	@echo "Build complete: $(TARGET)"

# 编译演示程序
demo: src/demo_interview.c $(filter-out src/main.o, $(OBJS))
	$(CC) $(CFLAGS) src/demo_interview.c $(filter-out src/main.o, $(OBJS)) -o demo_interview $(LDFLAGS)
	@echo "Build complete: demo_interview"

# 编译
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# 清理
clean:
	rm -f $(OBJS) $(TARGET) demo_interview
	@echo "Clean complete"

# 运行主程序
run: $(TARGET)
	./$(TARGET)

# 运行演示程序
demo-run: demo
	./demo_interview

# 调试
debug: CFLAGS += -DDEBUG -fsanitize=address
debug: LDFLAGS += -fsanitize=address
debug: clean $(TARGET)

.PHONY: all clean run demo demo-run debug

