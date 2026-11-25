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
#ifndef TKN_H_INCLUDED
#define TKN_H_INCLUDED

using namespace std;

#include <string>
#include <vector>
#include <list>

enum
{
    TYPE_SYMBOL,
    TYPE_OPERATOR,
    TYPE_UNARY_OPERATOR,
    TYPE_RELAT_OPERATOR,
    TYPE_COMMAND,
    TYPE_COMMAND_ITERATIONS,
    TYPE_COMMAND_CONDITIONAL,
    TYPE_COMMAND_ACCESSORY, // ( TO, THEN, ELSE ); a line not begin with it !
    TYPE_NAME_VAR,
    TYPE_MATH_FUNCTION,
    TYPE_STRING_FUNCTION,
    TYPE_PRINT_FUNCTION,
    TYPE_FILE_FUNCTION,
    TYPE_OTHER,
    TYPE_NOTYPE
};

enum
{
    TKN_ERROR,
    TKN_ENDOFINPUT,
    TKN_ENDOFLINE,
    TKN_LABEL,
    TKN_USER_DEFINED,
    TKN_USER_FUNCTION,
    TKN_USER_PROCEDURE,
    TKN_NUMBER_CONST,
    TKN_STRING_CONST,
    TKN_NUMBER_VARIABLE,
    TKN_STRING_VARIABLE,
    TKN_COMMAND_GROUP, // beging the group og command
    TKN_LET,
    TKN_DIM,
    TKN_PRINT,
    TKN_IF,
    TKN_THEN,
    TKN_ELSE,
    TKN_FOR,
    TKN_TO,
    TKN_NEXT,
    TKN_WHILE,
    TKN_WEND,
    TKN_DO,
    TKN_UNTIL,
    TKN_INPUT,
    TKN_GET,
    TKN_ON,
    TKN_GOTO,
    TKN_GOSUB,
    TKN_RETURN,
    TKN_CALL,
    TKN_REM,
    TKN_LOAD,
    TKN_RUN,
    TKN_LIST,
    TKN_END,
    TKN_BYE,
    TKN_OPEN,
    TKN_CLOSE,
    TKN_FPRINT,
    TKN_FINPUT,
    TKN_FGETC,
    TKN_FPUTC,
    TKN_FIELD,
    TKN_FWRITE,
    TKN_FREAD,
    TKN_FSEEK,
    TKN_AS,
	TKN_DAD,
	TKN_BEEP,
	TKN_COLOR,
	TKN_DEFAULTCOLOR,
	TKN_CLS,
    TKN_SYMBOL_GROUP, // the begin of the symbol group
    TKN_COMMA,
    TKN_SEMICOLON,
    TKN_DOLLAR,
    TKN_HASH,
    TKN_LEFTSQUARE,
    TKN_RIGHTSQUARE,
    TKN_LEFTPAREN,
    TKN_RIGHTPAREN,
    TKN_OPERATOR_GROUP, // begin the group of operand
    TKN_MINUS,          // the enum value is the priority
    TKN_PLUS,
    TKN_SLASH,
    TKN_ASTR,
    TKN_POWER,
    TKN_MOD,
    TKN_OR,
    TKN_AND,
    TKN_NOT,
    TKN_EQ,
    TKN_LT,
    TKN_GT,
    TKN_LTE,
    TKN_GTE,
    TKN_NOTEQ,
    TKN_NOTKN,
    TKN_MATH_FUNCTION_GROUP, // begin the group of numeric functions
    TKN_SQR,
    TKN_SIN,
    TKN_COS,
    TKN_TAN,
    TKN_ATN,
    TKN_EXP,
    TKN_LOG,
    TKN_ABS,
    TKN_SGN,
    TKN_INT,
    TKN_RND,
    TKN_LEN,
    TKN_VAL,
    TKN_ASC,
    TKN_STRING_FUNCTION_GROUP, // begin the group of string functions
    TKN_LEFT,
    TKN_RIGHT,
    TKN_MID,
    TKN_STR,
    TKN_CHR,
    TKN_PRINT_FUNCTION_GROUP, // begin the group of string functions
    TKN_TAB,
    TKN_SPC,
    TKN_FILE_FUNCTION_GROUP, // begin the group of string functions
    TKN_EOF,
    TKN_FLDLEN
};

struct Token
{
    string keyword;
    int tokenNum;
    int tokenType;
};


class Tokenizer
{
private:
    unsigned numRows;               // number of program rows
    unsigned rowTxt;                // current row of programm;
    string currLine;                // current line of text
    unsigned lenLine;               // length of current line
    unsigned currPosLine;           // position in the current line
    vector<string> *txt;             // the pointer at program text

    list<unsigned> positionStack;   // in this stack are stored the position of tokenizer
    struct Token token;             // token found in the text

    string errorMsg;
    bool error;

    void setCurrentLine();

    bool isHash();

    string getLabel();

    bool acceptCommand( string tkn );
    bool acceptSymbol( string tkn );
    bool acceptOperator( string tkn );

    bool isSymbol( char c );

    int strcasecmp(const char *s1, const char *s2);

public:
    Tokenizer();
    Tokenizer( std::vector<string> &program );

    void initTokenizer( std::vector<string> &program );

    // load the text in memory
    // first erase the memory
    void loadTxt( std::vector<string> &program );

    // reset the tokenizer
    void reset();

    // check the beginning of line
    bool isBeginningLine();

    struct Token getToken()
    {
        return token;
    };

    // get the next token
    void next();

    // view the next char; not chance currPosLine
    // return the char or 0 if is the end of line
    char viewNextChar();

    // check the end of program
    bool finish()
    {
        return (token.tokenNum == TKN_ENDOFINPUT) || (rowTxt > numRows-1) ;
    };

    // check the end of line
    bool eol()
    {
        return (token.tokenNum == TKN_ENDOFLINE) || (currPosLine > lenLine-1) ;
    };

    bool inError()
    {
        return error;
    };

    string getErrorMsg()
    {
        return errorMsg;
    };

    int rowNumber()
    {
        return rowTxt;
    };

    void gotoRowNum( unsigned num );

    void goNextLine();

    unsigned searchLabel( string label );

    // check if the next char ia a square bracket. NB: not increment the currPosLine
    bool isNextCharSquare();

    // save the current position
    void pushPos();

    // restore the prevision position
    void popPos();

};

#endif // TKN_H_INCLUDED
