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
#include <stdio.h>
#include <iostream>
#include <fstream>
#include "amachine.hxx"


#define DEBUG 0

#if DEBUG
#define DEBUG_OUT(...)  cerr << __VA_ARGS__
#else
#define DEBUG_OUT(...)
#endif


const char* fgColor[] {
    "30",
    "31",
    "32",
    "33",
    "34",
    "35",
    "36",
    "37",
    "90",
    "91",
    "92",
    "93",
    "94",
    "95",
    "96",
    "97"
};

const char* bgColor[] {
    "40",
    "41",
    "42",
    "43",
    "44",
    "45",
    "46",
    "47",
    "100",
    "101",
    "102",
    "103",
    "104",
    "105",
    "106",
    "107"
};


AbstractMachine* AbstractMachine::singleton = NULL;

AbstractMachine::AbstractMachine()
{
    int position = 0;
    while( position < AMACHINE_MAX_FILES ) {
        OPENED[position] = NULL;
        position++;
    }
}

AbstractMachine* AbstractMachine::instance()
{
    if( singleton == NULL )
    {
        singleton = new AbstractMachine();
    }
    return singleton;
}

void AbstractMachine::print_ln()
{
    cout << endl;
    return;
}

void AbstractMachine::print_tab()
{
    cout << "\t";
    return;
}

void AbstractMachine::print_alnum( string out )
{
    cout << out;
    return;
}

void AbstractMachine::set_text_color( int fg, int bg )
{
    printf("\e[0;%s;%sm",fgColor[fg],bgColor[bg]);
    return;
}

void AbstractMachine::cls()
{
    printf("\e[2J\e[H");
    return;
}

void AbstractMachine::beep()
{
    cout << '\a';
    return;
}

void AbstractMachine::input_alnum( string& in )
{
    getline(cin, in);
    return;
}

void AbstractMachine::get_char( char& in )
{
    in = (char)getchar();
    return;
}

void AbstractMachine::trim_alnum( string str)
{
    // erase the left e rigth space
    std::size_t s = str.find_first_not_of(" ");
    std::size_t e = str.find_last_not_of (" ");
    if (e != string::npos) str.erase(e+1);
    if (s != string::npos) str.erase(0,s);
    return;
}

int AbstractMachine::load_text_program( vector<string>& prog, string nameFile )
{
    ifstream inf;
    string line;
    int row = 0;

    inf.open(nameFile.c_str());
    if( inf.is_open() )
    {
        while( !inf.eof() )
        {
             getline(inf, line );
             if( line.size() > 0 ) {
                 AbstractMachine::instance()->trim_alnum(line);
                 prog.push_back(line);
                 row++;
             }
        }
        inf.close();
        return row;
    }

    return -1;
}

int AbstractMachine::file_exist( string nameFile )
{
    ifstream inf;
    inf.open(nameFile.c_str());
    if( inf.is_open() )
    {
        inf.close();
        return 1;
    }

    return -1;
}

int AbstractMachine::open_file( string nameFile, bool read, bool write, bool append )
{
    string mode;

    // find the first free position in the array of file description
    int position = 0;
    while( position < AMACHINE_MAX_FILES && OPENED[position] != NULL ) {
        position++;
    }

    // too many files open
    if( position >= AMACHINE_MAX_FILES ) return -1;

    // define the mode when open file
    if( read ) mode += "r";
    if( write ) mode += "w";
    if( append ) mode += "a";

    // open file
    OPENED[position] = fopen( nameFile.c_str(), mode.c_str() );

    return ( OPENED[position] == NULL ? -1 : position );
}

int AbstractMachine::close_file( int position )
{
    if( position >= AMACHINE_MAX_FILES ) return -1;

    // check if the file is open
    if( OPENED[position] == NULL ) return -1;

    return ( fclose(OPENED[position]) == 0  ? 1 : -1  );
}

int AbstractMachine::write_buff( const char* buff, int position )
{
    if( position >= AMACHINE_MAX_FILES ) return -1;

    // check if the file is open
    if( OPENED[position] == NULL ) return -1;

    fputs(buff,OPENED[position]);

    return( ferror( OPENED[position] ) == 0 ? 0 : -1 );
}

int AbstractMachine::read_buff( char* buff, int len, int position )
{
    if( position >= AMACHINE_MAX_FILES ) return -1;

    // check if the file is open
    if( OPENED[position] == NULL ) return -1;

    fgets( buff, len, OPENED[position] );

    return( ferror( OPENED[position] ) == 0 ? 0 : -1 );
}

int AbstractMachine::write_block( const unsigned char *buff, int len, int position )
{
    if( position >= AMACHINE_MAX_FILES ) return -1;

    // check if the file is open
    if( OPENED[position] == NULL ) return -1;

    fwrite( (const unsigned char*)buff, sizeof(unsigned char), len, OPENED[position] );

    return( ferror( OPENED[position] ) == 0 ? 0 : -1 );
}

int AbstractMachine::read_block( unsigned  char* buff, int len, int position )
{
    if( position >= AMACHINE_MAX_FILES ) return -1;

    // check if the file is open
    if( OPENED[position] == NULL ) return -1;

    fread( (unsigned char*)buff, sizeof(unsigned char), len, OPENED[position] );

    return( ferror( OPENED[position] ) == 0 ? 0 : -1 );
}

int AbstractMachine::eof( int position )
{
    if( position >= AMACHINE_MAX_FILES ) return -1;

    // check if the file is open
    if( OPENED[position] == NULL ) return -1;

    return ( feof(OPENED[position]) == 0 ? 0 : -1 );
}

int AbstractMachine::seek( long int postionFile, int position )
{
	DEBUG_OUT("seek 1" << endl);
    if( position >= AMACHINE_MAX_FILES ) return -1;

    DEBUG_OUT("seek 2" << endl);
    // check if the file is open
    if( OPENED[position] == NULL ) return -1;

    DEBUG_OUT("seek 3" << endl);
    return ( fseek(OPENED[position], postionFile, SEEK_SET) == 0 ? 0 : -1 ); // return value 0 is OK
}
