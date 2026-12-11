#include "serial.h"
#include "avr/interrupt.h"
#include <avr/io.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define UART_CONF_C_8_BIT       ((1 << UCSZ01) | (1 << UCSZ00))
#define GET_UART_UBRR0(baud)    ((F_CPU / (16 * baud)) - 1)
#define UART_TX_REG_EMPTY       (UCSR0A & (1 << UDRE0))

#define START_UART_TX           UCSR0B |= (1 << UDRIE0)
#define STOP_UART_TX            UCSR0B &= ~(1 << UDRIE0)

static char uart_circ_queue[UART_QUEUE_SIZE];
static bool uart_queue_full = false;
static uint8_t uart_queue_head, uart_queue_tail;

static int uart_push_char(char c){
    
    if (uart_queue_full){ // queue is full
        return EXIT_FAILURE;
    }
    uart_circ_queue[uart_queue_head] = c;
    uart_queue_head = (uart_queue_head + 1) & (UART_QUEUE_SIZE - 1);
    if (uart_queue_head == uart_queue_tail){
        uart_queue_full = true;
    }
    return EXIT_SUCCESS;
}

static int uart_pop_char(char* c){
    if ((!uart_queue_full) && (uart_queue_head == uart_queue_tail)){ // queue is empty; nothing to pop
        return EXIT_FAILURE;
    }
    *c = uart_circ_queue[uart_queue_tail];
    uart_queue_tail = (uart_queue_tail + 1) & (UART_QUEUE_SIZE - 1);
    uart_queue_full = false;
    return EXIT_SUCCESS;
}

static int uart_putchar(char c, FILE* stream){
    uart_push_char(c);
    return EXIT_SUCCESS;
}

static FILE uart_output = FDEV_SETUP_STREAM(uart_putchar, NULL, _FDEV_SETUP_WRITE);

void init_uart(void){
    UBRR0 = GET_UART_UBRR0(BAUD); 
    UCSR0C |= UART_CONF_C_8_BIT;
    UCSR0B |= (1 << TXEN0) | (1 << RXEN0);
    sei();
    stdout = &uart_output;
}

void flush_uart(void){
    START_UART_TX;
}

int _printf(const char *__fmt, ...){
    va_list args;
    va_start(args, __fmt);
    int retval = vprintf(__fmt, args);
    va_end(args);
    flush_uart();
    return retval;
}

ISR(USART_UDRE_vect){
    char c;
    if (uart_pop_char(&c) == EXIT_SUCCESS){
        UDR0 = c;
    }
    else{
        STOP_UART_TX;
    }
}