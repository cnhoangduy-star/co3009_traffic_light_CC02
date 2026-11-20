/*
 * test_lcd.c - owner C
 * The mock decodes the PCF8574 byte stream back into an HD44780 screen.
 */
#include "test.h"
#include "mock_hal.h"
#include "lcd.h"

TEST(autodetects_address)
{
    mock_reset();
    mock_i2c_set_lcd_addr(0x3F);
    CHECK_EQ(lcd_init(), 0x3F);
    mock_reset();
    mock_i2c_set_lcd_addr(0x21);
    CHECK_EQ(lcd_init(), 0x21);
    CHECK_EQ(lcd_is_ok(), 1);
}

TEST(no_lcd_is_not_fatal)
{
    mock_reset();
    mock_i2c_set_lcd_addr(0);
    CHECK_EQ(lcd_init(), 0);
    CHECK_EQ(lcd_is_ok(), 0);
    lcd_print_line(0, "hello");          /* must not crash */
}

TEST(print_line_shows_padded_text)
{
    mock_reset();
    lcd_init();
    lcd_print_line(0, "AUTO 1:R05 2:G03");
    lcd_print_line(1, "T:28.5C");
    CHECK_STR(mock_lcd_line(0), "AUTO 1:R05 2:G03");
    CHECK_STR(mock_lcd_line(1), "T:28.5C         ");
}

TEST(print_line_truncates_long_text)
{
    mock_reset();
    lcd_init();
    lcd_print_line(1, "0123456789ABCDEFXYZ");
    CHECK_STR(mock_lcd_line(1), "0123456789ABCDEF");
}

TEST(only_changed_chars_are_sent)
{
    mock_reset();
    lcd_init();
    lcd_print_line(0, "AUTO 1:R05 2:G03");
    mock_i2c_lcd_bytes_reset();
    lcd_print_line(0, "AUTO 1:R05 2:G03");
    CHECK_EQ(mock_i2c_lcd_bytes(), 0);          /* nothing changed */
    lcd_print_line(0, "AUTO 1:R04 2:G02");
    /* 2 chars changed, not adjacent: 2 x (cursor 4 bytes + char 4 bytes) */
    CHECK_EQ(mock_i2c_lcd_bytes(), 16);
    CHECK_STR(mock_lcd_line(0), "AUTO 1:R04 2:G02");
}

TEST(shorter_text_erases_old_tail)
{
    mock_reset();
    lcd_init();
    lcd_print_line(1, "ERR: R != G+A");
    lcd_print_line(1, "R05 G03");
    CHECK_STR(mock_lcd_line(1), "R05 G03         ");
}

TEST(set_cursor_and_print)
{
    mock_reset();
    lcd_init();
    lcd_set_cursor(1, 4);
    lcd_print("XY");
    CHECK_STR(mock_lcd_line(1), "    XY          ");
}

int main(void)
{
    printf("test_lcd (owner C)\n");
    RUN(autodetects_address);
    RUN(no_lcd_is_not_fatal);
    RUN(print_line_shows_padded_text);
    RUN(print_line_truncates_long_text);
    RUN(only_changed_chars_are_sent);
    RUN(shorter_text_erases_old_tail);
    RUN(set_cursor_and_print);
    TEST_MAIN_END();
}
