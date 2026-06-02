void terminal_write(const char *str, int len) {
    for (int i = 0; i < len; i++) {
        *(char*)(0x10000000) = str[i];
    }
}

/* Uncomment line11 - line39
 * when implementing formatted output
 */

#include <stdlib.h>  // for itoa() and utoa()
#include <string.h>  // for strlen() and strcat()
#include <stdarg.h>  // for va_start(), va_end(), va_arg() and va_copy()

int ull_len (unsigned long long value, int base) {
    if (value == 0) {
        return 1;
    }
    int length = 0;
    while (value > 0) {
        value /= base;
        length++;
    }
    return length;
}
char* ulltoa (unsigned long long value, char* buffer, int base) {
    char* pointer1 = buffer;
    const char* digits = "0123456789abcdef";
    int length = 0;
    unsigned long long cval = value;
    if (cval == 0) {
        length = 1;
    }
    while (cval > 0) {
        cval /= base;
        length++;
    }
    pointer1[length] = '\0';
    while (length > 0) {
        int remainder = value % base;
        value /= base;
        pointer1[length-1] = digits[remainder];
        length--;
    }
    return buffer;
}

void format_to_str(char* out, const char* fmt, va_list args) {
    for(out[0] = 0; *fmt != '\0'; fmt++) {
        if (*fmt != '%') {
            strncat(out, fmt, 1);
        } else {
            fmt++;
            if (*fmt == 's') {
                strcat(out, va_arg(args, char*));
            } else if (*fmt == 'c') {
                char str[1];
                str[0] = (char) va_arg(args, int);
                str[1] = '\0';
                strcat(out, str);
            } else if (*fmt == 'd') {
                itoa(va_arg(args, int), out + strlen(out), 10);
            } else if (*fmt == 'x') {
                itoa(va_arg(args,int), out + strlen(out), 16);
            } else if (*fmt == 'u') {
                utoa(va_arg(args, unsigned int), out + strlen(out), 10);
            } else if (*fmt == 'p') {
                void * pointer = va_arg(args, void*);
                unsigned long long mem_add = (unsigned long) pointer;
                strcat(out,"0x");
                ulltoa(mem_add, out + strlen(out), 16);
            } else if(*fmt == 'l' && *(fmt + 1) == 'l' && *(fmt +2) == 'u') {
                fmt++;
                fmt++;
                ulltoa(va_arg(args, unsigned long long), out + strlen(out), 10);
            }
        }
    }
}

int unsigned_int_len (unsigned int val, int base) {
    if (val == 0) {
        return 1;
    }
    int len = 0;
    while (val > 0) {
        val /= base;
        len++;
    }
    return len;
}

int format_to_str_len(const char* fmt, va_list args) {
    int len = 0;
    for(; *fmt != '\0'; fmt++) {
        if (*fmt != '%') {
            len++;
        } else {
            fmt++;
            if (*fmt == 's') {
                char* str = va_arg(args, char*);
                while (*str) {
                    len++; 
                    str++;
                }
            } else if (*fmt == 'c') {
                char c = (char) va_arg(args, int);
                len++;
            } else if (*fmt == 'd') {
                int val =  va_arg(args, int);
                if (val < 0) len++;
                unsigned int uval = (unsigned int) val;
                int base = 10;
                len += unsigned_int_len(uval, base);
            } else if (*fmt == 'x') {
                int val = va_arg(args,int);
                if (val < 0) len++;
                unsigned int uval = (unsigned int) val;
                int base = 16;
                len += unsigned_int_len(uval, base);
            } else if (*fmt == 'u') {
                unsigned int val = va_arg(args, unsigned int);
                int base = 10;
                len += unsigned_int_len(val, base);
            } else if (*fmt == 'p') {
                len += 2;
                void * pointer = va_arg(args, void*);
                unsigned long long mem_add = (unsigned long) pointer;
                len += ull_len(mem_add, 16);
            } else if(*fmt == 'l' && *(fmt + 1) == 'l' && *(fmt +2) == 'u') {
                fmt += 2;
                unsigned long long val = va_arg(args, unsigned long long);
                int base = 10;
                len += ull_len(val, base);
            }
        }
    }
    return len;
}

int printf(const char* format, ...) {
    va_list args;
    va_start(args, format);

    va_list args_copy;
    va_copy(args_copy, args);
    unsigned int len = format_to_str_len(format, args_copy);
    char *buf = malloc(len);

    format_to_str(buf, format, args);
    va_end(args);
    terminal_write(buf, strlen(buf));

    va_end(args_copy);
    free(buf);

    return 0;
}

/* Uncomment line46 - line57
 * when implementing dynamic memory allocation
 */
extern char __heap_start, __heap_end;
static char* brk = &__heap_start;
char* _sbrk(int size) {
    if (brk + size > (char*)&__heap_end) {
        terminal_write("_sbrk: heap grows too large\r\n", 29);
        return NULL;
    }

    char* old_brk = brk;
    brk += size;
    return old_brk;
}


int main() {
    char* msg = "Hello, World!\n\r";
    terminal_write(msg, 15);

    /* Uncomment this line of code
     * when implementing formatted output
     */
    printf("%s-%d is awesome! \n\r", "egos", 2000);
    printf("%c is character $ \n" , '$');
    printf("%c is character 0 \n", (char)48);
    printf("%x is integer 1234 in hexadecimal\n", 1234);
    printf("%u is the maximum of unsigned int\n", (unsigned int)0xFFFFFFFF);
    printf("%p is the hexadecimal address of the hello-world string\n", msg);
    printf("%llu is the maximum of unsigned long long\n", 0xFFFFFFFFFFFFFFFFULL);
    return 0;
}
