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
#ifndef AMBASIC_H_INCLUDED
#define AMBASIC_H_INCLUDED

#include "tokenizer.hxx"
#include "amtypes.hxx"
#include <vector>


class AMBasic {
private:
    bool error;
    string errorMsg;
    bool finished;
    bool beginning_of_line;
    bool fineCicloFor;
    bool endShell;
    bool ifBlock; // the pointer program is in a IF block program ( for LET statment )

    // the memory of program text; a pointer of this object is passed to the tokenizer
    vector<string> programText;

    // the memory of the single line of shell; a pointer of this object is passed to the tokenizer
    vector<string> shellText;

    //   ** colors are standard ANSI colors [ https://gist.github.com/fnky/458719343aabd01cfb17a3a4f7296797 ]
    //   0 black, 1 red, 2 green, 3 yellow, 4 blue, 5 magenta, 6 cyan, 7 white
    //   8 bright black, 9 bright red, 10 bright green, 11 bright yellow, 12 bright blue, 13 bright magenta, 14 bright cyan, 15 bright white
    //
    // foreground color
    short int fgColor;
    // background color
    short int bgColor;

    Tokenizer *tknz;

    struct Token current_tkn;

    // variable memory
    // the first index <string> id the variable name
    // the second index <string> or <float> is the variable value
    map<string, string> mem_string;
    map<string, float>  mem_number;

    // this add the "scope" to the name of variable; for principal scope the following variable is ""
    // in the procedure and function the value of addending scope is the name of procedure or function
    string scope_var;

    // structure for store info about array
    // the first index <string> id the variable name ( the array string
    // have a suffix _$ to name: ex. DIM DUMMY$(10) -> name = DUMMY_$ )
    // the second index Array is the array info value
    // es. map["array_name"] = struct_info_array
    map<string, Array> info_arr;

    // memory map for array value
    // es. map["array_name"] = var_arr[ length_of_array ] , where length_of_array = dim1* dim2
    map<string, vector<float> > mem_arr_number;
    map<string, vector<string> > mem_arr_string;

    // memory of file id
    File_id* mem_file_id[MAX_FILES];

    // memory of fields for the random access files;
    // the first element is the name of field,
    // the second is the vector that contains the element ( variable ) that compose the field
    map< string, vector<Field_element> > fields;

    // define stack of basic ******************************

    // variables stack for expression
    list<Variable> expr_var_stack;

    // simbol stack for expression
    list<short> expr_sym_stack;

    list<unsigned> gosub_stack;

    list<CycleState> cycle_stack;

    // stack for the parameters passing
    list<Variable> param_stack;

    // the two operands for the operations
    Variable first_op;
    Variable second_op;
    // result of last operation
    Variable expr_result;

    // define private methods of basic ***************************

    void init_interper();
    void init_shell_interper();

    // set the current token, modify the beginning_of_line
    void set_current_tkn();

    // VARIABLE manage function **********************************

    // define a temp variable of a const
    bool define_const(Variable *var,string val,Variable_type type);

    // assign to variable dest the value of variable with name 'name' and type
    // 'type_var' if is in memory, if not the variable 'name' is initialize
    // to the default value
    bool read_var( Variable *dest, string name, Variable_type type_var );

    // put in memory the variable 'var' or the value 'val' with name 'name'
    bool store_var( Variable var, string name);
    bool store_var( float val, string name );
    bool store_var( string val, string name );

    // check if the variable 'name' of type 'type' is in memory
    bool is_stored(string name, Variable_type type);

    // ARRAY manage function **************************************

    // define an array and stored ii in array memory with name 'name', 'type', 'cardinality',
    // and the vector size dimension 'dim_size'
    // example : ARR(5,10), dim_size[0]=5,dim_size[1]=10,define_array("ARR", VARIABLE_NUMBER, 2, dim_size)
    bool define_array( string name, Variable_type type, short cardinality, short dim_size[] );

    // return info abaut array 'name' of type 'type_var'
    // return param cardinality and dim_size[]
    // return FALSE value if the array is not found
    bool info_array( string name, Variable_type type, short &cardinality, short dim_size[] );

    // assign to variable dest the value of array with name 'name' and type
    // 'type_var' at the indices stores in'indices'
    bool read_arr( Variable *dest, string name, Variable_type type_var, short indices[] );

    // put the value 'val'
    // in the memory of array with name 'name'
    // in the index stored in indices
    bool store_elem_arr( float val, string name, short indices[] );
    bool store_elem_arr( string val, string name, short indices[] );

    // PARSER function ********************************************

    // evaluate the expression from current point of programm and return true
    // if is ok; modify: expr_result, error, and error_msg
    // ** ATTENTION **
    // set_current_tkn() is executed by evaluate_expr() before the exit
    // therefore after use the token is updated e not must be execute
    // set_current_tkn() at the exit
    void evaluate_expr(bool isParamFunc = false);

    // evaluate math or string function
    // the result is stored in expr_result
    void eval_function( short func );

    void exec_command_conditional();

    void exec_binary_operation(short op);

    void exec_unary_operation(short op);

    void exec_command();

    // FILE function **********************************************

     //! \brief check if the file id is used; set error=true
     //!
     //! \param in id int, the logical id of file
     //! \return void
     //!
     //! Check if the file with logical 'id' is used. Set error true if not.
    void file_id_used( int id );

    // create a new file id of basic
    void new_id_file( int id, string nameFile, string mode, File_type fileType);

    void free_id_file( int id );

    void write_line_txt( string bufStr, int id );

    void read_line_txt( string &bufStr, int id );

    void write_char( string bufStr, int id );

    void read_char( string &bufStr, int id );

    void write_block( const unsigned char *buffer, int len, int id );

    void read_block( unsigned char *buffer, int len, int id );

    void seek_file( long int len, int id );

    // Utility function *******************************************

    // free the memory of program text
    void freeTxtProgram();

    // increment ( or decrement ) variable 'var' of a step quantity
    void step_var( Variable *var, int step );

    string convert_to_str(float num);

    void set_error(string msg) {errorMsg=msg;error=true;return;};

    bool is_unary( short );

public:
    AMBasic();
    AMBasic( std::vector<string> program, int numLines );
    ~AMBasic(){ delete tknz; };

    void newProgram( std::string nameProgram );

    bool inError() {return error;};
    string getErrorMsg() {return errorMsg;};
    bool finish() {return finished;};

    void initPrompt();
    void shell();
    void execute();
};

#endif // AMBASIC_H_INCLUDED
