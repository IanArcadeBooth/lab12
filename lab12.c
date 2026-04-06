/*
* File: lab12.c
* Author: Ian Booth
* Date: 2026/04/06
* Description: When a button is pressed on the Raspberry Pi,
* this program sends the command 'T' to an Arduino over USB serial,
* receives the latest temperature reading, and prints it to the screen.
*/

// to compile
// sudo apt install libgpiod-dev
// gcc lab12.c -o lab12 -lgpiod

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <gpiod.h>

#define SERIAL_PORT "/dev/ttyUSB0"   // change to ttyACM0 if needed
#define BAUDRATE B9600

#define GPIO_CHIP "/dev/gpiochip0"
#define BUTTON_LINE 17

#define BUFFER_SIZE 128

#define dbnc 300000
#define longDelay 100000
#define shrtDelay 50000
/*
* Description: Configures the serial port.
* @param fd File descriptor for serial port
* @return 0 on success, -1 on failure
*/
int setupSerial(int fd)
{
    struct termios options;

    if (tcgetattr(fd, &options) != 0)
    {
        perror("tcgetattr");
        return -1;
    }

    cfsetispeed(&options, BAUDRATE);
    cfsetospeed(&options, BAUDRATE);

    options.c_cflag |= (CLOCAL | CREAD);
    options.c_cflag &= ~PARENB;
    options.c_cflag &= ~CSTOPB;
    options.c_cflag &= ~CSIZE;
    options.c_cflag |= CS8;

    options.c_lflag = 0;
    options.c_oflag = 0;
    options.c_iflag = 0;

    options.c_cc[VMIN] = 0;
    options.c_cc[VTIME] = 10;

    tcflush(fd, TCIFLUSH);

    if (tcsetattr(fd, TCSANOW, &options) != 0)
    {
        perror("tcsetattr");
        return -1;
    }

    return 0;
}

/*
* Description: Reads a line from serial until newline
* @param fd Serial file descriptor
* @param buffer Output buffer
* @param maxLen Buffer size
* @return Number of characters read
*/
int readLine(int fd, char *buffer, int maxLen)
{
    int count = 0;
    char ch;
    int bytesRead;

    while (count < maxLen - 1)
    {
        bytesRead = read(fd, &ch, 1);

        if (bytesRead > 0)
        {
            if (ch == '\n')
                break;

            if (ch != '\r')
            {
                buffer[count++] = ch;
            }
        }
        else
        {
            break;
        }
    }

    buffer[count] = '\0';
    return count;
}

/*
* Description: Main program loop
* @param none
* @return 0 on success
*/
int main(void)
{
    int serialFd;
    char buffer[BUFFER_SIZE];
    int previousState = 1;
    int currentState;

    struct gpiod_chip *chip;
    struct gpiod_line *buttonLine;

    // Open serial port
    serialFd = open(SERIAL_PORT, O_RDWR | O_NOCTTY);
    if (serialFd < 0)
    {
        perror("open serial");
        return 1;
    }

    if (setupSerial(serialFd) != 0)
    {
        close(serialFd);
        return 1;
    }

    // Setup GPIO
    chip = gpiod_chip_open(GPIO_CHIP);
    if (chip == NULL)
    {
        perror("gpiod_chip_open");
        close(serialFd);
        return 1;
    }

    buttonLine = gpiod_chip_get_line(chip, BUTTON_LINE);
    if (buttonLine == NULL)
    {
        perror("gpiod_chip_get_line");
        gpiod_chip_close(chip);
        close(serialFd);
        return 1;
    }

    if (gpiod_line_request_input(buttonLine, "lab12") < 0)
    {
        perror("gpiod_line_request_input");
        gpiod_chip_close(chip);
        close(serialFd);
        return 1;
    }

    sleep(2); // allow Arduino reset

    while (1)
    {
        currentState = gpiod_line_get_value(buttonLine);

        if (currentState < 0)
        {
            perror("gpiod_line_get_value");
            break;
        }

        // Detect button press (falling edge)
        if (previousState == 1 && currentState == 0)
        {
            write(serialFd, "T", 1);
            usleep(longDelay);

            if (readLine(serialFd, buffer, BUFFER_SIZE) > 0)
            {
                printf("Temperature: %s C\n", buffer);
            }
            else
            {
                printf("No data received\n");
            }

            usleep(dbnc); // debounce
        }

        previousState = currentState;
        usleep(shrtDelay);
    }

    gpiod_chip_close(chip);
    close(serialFd);

    return 0;
}
