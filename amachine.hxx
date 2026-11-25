/*  AMBasic - my free basic
    Copyright (C) 2013  Giuseppe Vacca

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/
#ifndef AMACHINE_H_INCLUDED
#define AMACHINE_H_INCLUDED

using namespace std;
#include <stdio.h>
#include <string>
#include <vector>

#define AMACHINE_MAX_FILES 16

enum
{
    COLOR_BLACK,
    COLOR_RED,
    COLOR_GREEN,
    COLOR_YELLOW,
    COLOR_BLUE,
    COLOR_MAGENTA,
    COLOR_CYAN,
    COLOR_WHITE,
    COLOR_BRIGHT_BLACK,
    COLOR_BRIGHT_RED,
    COLOR_BRIGHT_GREEN,
    COLOR_BRIGHT_YELLOW,
    COLOR_BRIGHT_BLUE,
    COLOR_BRIGHT_MAGENTA,
    COLOR_BRIGHT_CYAN,
    COLOR_BRIGHT_WHITE
};

class AbstractMachine
{
private:
    static AbstractMachine *singleton;
    FILE* OPENED[AMACHINE_MAX_FILES];
    AbstractMachine();

public:
    //const MaxFileOpen
    ~AbstractMachine() { delete singleton; };
    static AbstractMachine *instance();

    // this method export the functionality of the abstract machine
    // used by the basic

    // print a new line
    void print_ln();

    // print a tab char
    void print_tab();

    // print alphanum  string
    void print_alnum( string out );

    // implement beep
    void beep();

    // clear the screen
    void cls();

    // set the position of the alphanum cursor
    // TODO
    void set_alnum_cursor( int x, int y ) {};

    // set the foreground and background color of text
    void set_text_color( int fg, int bg );

    // input of a alphanum string
    void input_alnum( string& in );

    // input of a alphanum string
    void get_char( char& in );

    // trim an alphanum string
    void trim_alnum( string str);

    // load a text program basic from file in memory
    int load_text_program( vector<string>& prog, string nameFile );

    // return -1 if file don't exist
    int file_exist( string nameFile );

    // allocate a file descriptor and return its position in the array of descriptor
    // this position is the "file descriptor" in basic
    // return a negative integere if the allocate is in error
    int open_file( string nameFile, bool read, bool write, bool append );

    // close the file with the file descriptor at "position" in array of descriptor
    int close_file( int position );

    // write a buff text in file with the file descriptor at "position" in array of descriptor
    int write_buff( const char* buff, int position );

    // read a buff text of max 'len' char from file with the file descriptor at "position" in array of descriptor
    int read_buff( char* buff, int len, int position );

    // write a block of memory with length 'len' in file with the file descriptor at "position" in array of descriptor
    int write_block( const unsigned char *buff, int len, int position );

    // read a block of memory with length 'len' from file with the file descriptor at "position" in array of descriptor
    int read_block( char unsigned *buff, int len, int position );

    // check the enf of file with the file descriptor at "position" in array of descriptor
    int eof( int position );

    // set the position on file "postition" at 'postitionFile'
    int seek( long int postionFile, int position );

};

#endif
