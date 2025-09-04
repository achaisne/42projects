#ifndef SERIAL_H
#define SERIAL_H

void serial_init(void);
void serial_write_char(char c);
void serial_write_str(const char *s);
int  serial_can_read(void);
char serial_read_char(void);

#endif // SERIAL_H
