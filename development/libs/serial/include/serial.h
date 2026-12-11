#define F_CPU 16000000UL
#define BAUD 9600UL
#define UART_QUEUE_SIZE 64

void init_uart(void) __attribute__((constructor));

int _printf(const char *__fmt, ...);
#define printf(__fmt, ...) _printf(__fmt, ##__VA_ARGS__)