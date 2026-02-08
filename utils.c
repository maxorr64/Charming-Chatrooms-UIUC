/**
 * charming_chatroom
 * CS 341 - Fall 2023
 */
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

#include "utils.h"
static const size_t MESSAGE_SIZE_DIGITS = 4;
//#define MY_READ
#ifdef MY_READ
#include "user_hooks.h"
#define READ my_read
#else
#define READ read
#endif

char *create_message(char *name, char *message) {
    int name_len = strlen(name);
    int msg_len = strlen(message);
    char *msg = calloc(1, msg_len + name_len + 4);
    sprintf(msg, "%s: %s", name, message);

    return msg;
}

ssize_t get_message_size(int socket) {
    int32_t size;
    ssize_t read_bytes =
        read_all_from_socket(socket, (char *)&size, MESSAGE_SIZE_DIGITS);
    if (read_bytes == 0 || read_bytes == -1)
        return read_bytes;

    return (ssize_t)ntohl(size);
}

// You may assume size won't be larger than a 4 byte integer
ssize_t write_message_size(size_t size, int socket) {
    // Your code here
    //message in the following format:
    //<message_size><message>
    //Example:
    //0x0000000C"hello world\n"
    // 00 00 00 0C 68 65 6C 6C 6F 77 6F 72 6C 64 10
    int sizeInt = (int)size;
    sizeInt = htonl(sizeInt);
    ssize_t write_bytes =
        write_all_to_socket(socket, (char *)&sizeInt, MESSAGE_SIZE_DIGITS);
    if (write_bytes == 0 || write_bytes == -1)
        return write_bytes;

    return (ssize_t)sizeInt;
}

ssize_t read_all_from_socket(int socket, char *buffer, size_t count) {
    // Your Code Here
    ssize_t bytes_in_total = 0;
    int bytes_just_in;
    ssize_t ss_count = (ssize_t) count;
    while(bytes_in_total != ss_count) {
        bytes_just_in = READ(socket, &buffer[bytes_in_total], count-bytes_in_total);
        if(bytes_just_in == 0) {
            //Socket disconnected
            return 0;
        } else if(bytes_just_in > 0) {
            //Try and read more bytes, if necessary get more
            bytes_in_total += bytes_just_in;
            continue;
        } else if(bytes_just_in == -1 && errno == EINTR) {
            //Try again cause there was a read failure
            continue;
        } else {
            //Some other error got in the way and this whole thing is broken.
            return -1;
        }    
    }   
    return bytes_in_total;
}

ssize_t write_all_to_socket(int socket, const char *buffer, size_t count) {
    // Your Code Here
    ssize_t bytes_written_total = 0;
    int bytes_just_written = 0;
    ssize_t ss_count = (ssize_t) count;
    while(bytes_just_written != ss_count) {
        bytes_just_written = write(socket, buffer, ss_count-bytes_written_total);
        if(bytes_just_written == 0) {
            //Socket disconnected
            return 0;
        } else if(bytes_just_written > 0) {
            //Wrote some bytes, might not be all, go around the loop again to check.
            bytes_written_total += bytes_just_written;
            continue;
        } else if (bytes_just_written == -1 && errno == EINTR) {
            //There was a write error. Try again
            continue;
        } else {
            //Shouldn't get into this block, but if it does some other
            //errror has occured.
            return -1;
        }
    }
    return bytes_written_total;
}
