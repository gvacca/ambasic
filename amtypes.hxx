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
#ifndef AMTYPES_H_INCLUDED
#define AMTYPES_H_INCLUDED

#include <list>
#include <map>
#include <string>
#include <stdlib.h>

#define AM_NUMBER float
#define AM_STRING string

#define DEFAULT_FGCOLOR 6
#define DEFAULT_BGCOLOR 4

const int MAX_ARRAY_CARDINALITY=2; // max cardinality of array

const int MAX_FILES=16;          // max files opened in AMbasic

const int MAX_FIELDS=16;         // max number of fields used in an AMbasic program

const int MAX_ELEM_FIELDS=128;   // max number of elements ( variable ) that  form a field

const int BUFFER_IO=1026;       // write/read buffer for io operation ( 1024 + 2 : plus two byte for the '\n' and '\0' )

enum Variable_type {
    TYPE_NUMBER,
    TYPE_STRING,
    TYPE_NULL
};

enum Cycle_type {
    FOR_CYCLE,
    WHILE_CYCLE,
    DO_CYCLE
};

enum File_type {
    SEQ_FILE,   // sequential files
    RND_FILE    // random access file
};

class Variable {
    public:
    Variable_type  type;
    string sval;
    float  nval;
    Variable& operator= (const Variable& p)
    {
      type=p.type;
      sval=p.sval;
      nval=p.nval;
      return *this;
    };
};

class File_id {
    public:
    File_type type;
    int id_physical;         // physical id descriptor returned from Amachine
    File_id& operator= (const File_id& p)
    {
      type=p.type;
      id_physical=p.id_physical;
      return *this;
    };
};

class Field_element { // element of FIELD for store and read variable from random file
    public:
    string nameVar;
    //unsigned char *numMem;  // representation of number memory
    Variable_type  type;
    int len;
};

class CycleState {
    public:
    string for_variable;
    Variable to_variable;
    Cycle_type type;
    unsigned row_start_cycle;
    CycleState()
    {
        row_start_cycle = -1;
    }
    CycleState& operator= (const CycleState& p)
    {
      for_variable=p.for_variable;
      to_variable=p.to_variable;
      type=p.type;
      row_start_cycle=p.row_start_cycle;
      return *this;
    };
};

/**********************************************
 *        TYPE FOR FUNCTION AND PROCEDURE     *
 *********************************************/
enum TypeFuncProc {
	FUNCTION,
	PROCEDURE
};

class HeaderFuncProc {
	public:
	string name;
	TypeFuncProc type;
	Variable_type type_return; 				// the type of return value if it's function
	short num_param; 						// number of input parameter
	vector<Variable_type> type_param;		// type of each input parameter
};

/**********************************************
*              TYPE FOR ARRAY                 *
***********************************************/
class Array {
    public:
    short cardinality;
    short dim_first, dim_second;
};
#endif
