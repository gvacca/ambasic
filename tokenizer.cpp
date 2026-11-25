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
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <iostream>
#include "tokenizer.hxx"

#define DEBUG 0

#if DEBUG
#define DEBUG_OUT(...)  cout << "tknz: " << __VA_ARGS__
#else
#define DEBUG_OUT(...)
#endif

const struct Token keyword_command[] {
    {"LET", TKN_LET, TYPE_COMMAND},
    {"DIM", TKN_DIM, TYPE_COMMAND},
    {"PRINT", TKN_PRINT, TYPE_COMMAND},
    {"IF",TKN_IF, TYPE_COMMAND_CONDITIONAL},
    {"THEN",TKN_THEN, TYPE_COMMAND_ACCESSORY},
    {"ELSE",TKN_ELSE, TYPE_COMMAND_ACCESSORY},
    {"FOR",TKN_FOR, TYPE_COMMAND_ITERATIONS},
    {"TO",TKN_TO, TYPE_COMMAND_ACCESSORY},
    {"NEXT",TKN_NEXT, TYPE_COMMAND_ITERATIONS},
    {"WHILE",TKN_WHILE, TYPE_COMMAND_ITERATIONS},
    {"WEND",TKN_WEND, TYPE_COMMAND_ITERATIONS},
    {"DO",TKN_DO, TYPE_COMMAND_ITERATIONS},
    {"UNTIL",TKN_UNTIL, TYPE_COMMAND_ITERATIONS},
    {"INPUT",TKN_INPUT, TYPE_COMMAND},
    {"GET",TKN_GET, TYPE_COMMAND},
    {"ON",TKN_ON, TYPE_COMMAND},
    {"GOTO",TKN_GOTO, TYPE_COMMAND},
    {"GOSUB",TKN_GOSUB, TYPE_COMMAND},
    {"RETURN",TKN_RETURN, TYPE_COMMAND},
    {"REM",TKN_REM, TYPE_COMMAND},
    {"LOAD",TKN_LOAD, TYPE_COMMAND},
    {"RUN",TKN_RUN, TYPE_COMMAND},
    {"LIST",TKN_LIST, TYPE_COMMAND},
    {"END",TKN_END, TYPE_COMMAND},
    {"BYE",TKN_BYE, TYPE_COMMAND},
    {"OPEN",TKN_OPEN, TYPE_COMMAND},
    {"CLOSE",TKN_CLOSE, TYPE_COMMAND},
    {"FPRINT",TKN_FPRINT, TYPE_COMMAND},
    {"FINPUT",TKN_FINPUT, TYPE_COMMAND},
    {"FGETC",TKN_FGETC, TYPE_COMMAND},
    {"FPUTC",TKN_FPUTC, TYPE_COMMAND},
    {"FIELD",TKN_FIELD, TYPE_COMMAND},
    {"FWRITE",TKN_FWRITE, TYPE_COMMAND},
    {"FREAD",TKN_FREAD, TYPE_COMMAND},
    {"FSEEK",TKN_FSEEK, TYPE_COMMAND},
    {"AS",TKN_AS, TYPE_COMMAND},
    {"DAD",TKN_DAD, TYPE_COMMAND},
	{"BEEP",TKN_BEEP, TYPE_COMMAND},
	{"COLOR",TKN_COLOR,TYPE_COMMAND},
	{"DEFAULTCOLOR",TKN_DEFAULTCOLOR,TYPE_COMMAND},
	{"CLS",TKN_CLS,TYPE_COMMAND},
	{"CALL",TKN_CALL, TYPE_COMMAND}, // TODO should implement the CALL command
    {"SQR",TKN_SQR,TYPE_MATH_FUNCTION},
    {"SIN",TKN_SIN,TYPE_MATH_FUNCTION},
    {"COS",TKN_COS,TYPE_MATH_FUNCTION},
    {"TAN",TKN_TAN,TYPE_MATH_FUNCTION},
    {"ATN",TKN_ATN,TYPE_MATH_FUNCTION},
    {"EXP",TKN_EXP,TYPE_MATH_FUNCTION},
    {"LOG",TKN_LOG,TYPE_MATH_FUNCTION},
    {"ABS",TKN_ABS,TYPE_MATH_FUNCTION},
    {"SGN",TKN_SGN,TYPE_MATH_FUNCTION},
    {"INT",TKN_INT,TYPE_MATH_FUNCTION},
    {"RND",TKN_RND,TYPE_MATH_FUNCTION},
    {"LEN",TKN_LEN,TYPE_MATH_FUNCTION},
    {"VAL",TKN_VAL,TYPE_MATH_FUNCTION},
    {"ASC",TKN_ASC,TYPE_MATH_FUNCTION},
    {"LEFT",TKN_LEFT,TYPE_STRING_FUNCTION},
    {"RIGHT",TKN_RIGHT,TYPE_STRING_FUNCTION},
    {"MID",TKN_MID,TYPE_STRING_FUNCTION},
    {"STR",TKN_STR,TYPE_STRING_FUNCTION},
    {"CHR",TKN_CHR,TYPE_STRING_FUNCTION},
    {"TAB",TKN_TAB,TYPE_PRINT_FUNCTION},
    {"SPC",TKN_SPC,TYPE_PRINT_FUNCTION},
    {"EOF",TKN_EOF,TYPE_FILE_FUNCTION},
    {"FLDLEN",TKN_FLDLEN,TYPE_FILE_FUNCTION},

    {"", TKN_ERROR,-1}
};

const struct Token keyword_symbol[] {
    {",",TKN_COMMA, TYPE_SYMBOL},
    {";",TKN_SEMICOLON, TYPE_SYMBOL},
    {"(",TKN_LEFTPAREN, TYPE_SYMBOL},
    {")",TKN_RIGHTPAREN, TYPE_SYMBOL},
    {"[",TKN_LEFTSQUARE, TYPE_SYMBOL},
    {"]",TKN_RIGHTSQUARE, TYPE_SYMBOL},
    {"", TKN_ERROR,-1}
};

const struct Token keyword_operator[] {
    {"+",TKN_PLUS, TYPE_OPERATOR},
    {"-",TKN_MINUS, TYPE_OPERATOR},
    {"AND",TKN_AND, TYPE_OPERATOR},
    {"OR",TKN_OR, TYPE_OPERATOR},
    {"NOT",TKN_NOT, TYPE_UNARY_OPERATOR},
    {"*",TKN_ASTR, TYPE_OPERATOR},
    {"/",TKN_SLASH, TYPE_OPERATOR},
    {"%",TKN_MOD, TYPE_OPERATOR},
    {"^",TKN_POWER, TYPE_OPERATOR},
    {"<",TKN_LT, TYPE_RELAT_OPERATOR},
    {">",TKN_GT, TYPE_RELAT_OPERATOR},
    {"=",TKN_EQ, TYPE_RELAT_OPERATOR},
    {"<>",TKN_NOTEQ, TYPE_RELAT_OPERATOR},
    {"<=",TKN_LTE, TYPE_RELAT_OPERATOR},
    {">=",TKN_GTE, TYPE_RELAT_OPERATOR},
    {"", TKN_ERROR,-1}
};

char symbol[] = ",;()$+-*/%<>=^[]";

Tokenizer::Tokenizer()
{
    errorMsg="";
    error=false;
    rowTxt=0;
    numRows=0;
    currPosLine=0;
    lenLine=0;
    currLine="";
    txt = NULL;
}

Tokenizer::Tokenizer( std::vector<string> &program )
{
    txt = NULL;
    loadTxt( program );
    reset();
}

void Tokenizer:: initTokenizer( std::vector<string> &program )
{
    txt = NULL;
    loadTxt( program );
    reset();
}

void Tokenizer::loadTxt( std::vector<string> &program )
{
    txt = &program;

    return;
}

void Tokenizer::reset()
{
    errorMsg="";
    error=false;
    rowTxt=0;
    numRows=0;
    currLine="";
    lenLine=0;
    if( txt != NULL )
    {
        if( txt->size() > 0 ) currLine=(*txt)[rowTxt];
        numRows=txt->size();
    }
    currPosLine=0;
    return;
}

bool Tokenizer::isBeginningLine()
{
    return ( currPosLine == 0);
}

char Tokenizer::viewNextChar()
{
    if(currPosLine >= lenLine){
        return 0;
    }
    else{
        return currLine[ currPosLine ];
    }
}

// private method
bool Tokenizer::isHash()
{
    return ( currLine[ currPosLine ] == '#' );
}

void Tokenizer::setCurrentLine()
{
    currLine = (*txt)[ rowTxt ];
    currPosLine = 0;
    return;
}

string Tokenizer::getLabel()
{
    return currLine.substr( currPosLine );
}

bool Tokenizer::isSymbol(char c )
{
    return ( strchr( symbol, c ) != NULL );
}

bool Tokenizer::acceptCommand( string tkn )
{
    struct Token const *tknSym;
    token.tokenType=-1;
    token.tokenNum=TKN_ERROR;
    for( tknSym = keyword_command; tknSym->keyword != ""; tknSym++)
    {
        if( strcasecmp(tkn.c_str(),tknSym->keyword.c_str()) == 0 )
        {
            token.tokenNum = tknSym->tokenNum;
            token.tokenType = tknSym->tokenType;
            return true;
        }
    }
    return false;
}

bool Tokenizer::acceptSymbol( string tkn )
{
    struct Token const *tknSym;
    token.tokenType=-1;
    token.tokenNum=TKN_ERROR;
    for( tknSym = keyword_symbol; tknSym->keyword != ""; tknSym++)
    {
        if( tkn == tknSym->keyword )
        {
            token.tokenNum = tknSym->tokenNum;
            token.tokenType = tknSym->tokenType;
            return true;
        }
    }
    return false;
}

bool Tokenizer::acceptOperator( string tkn )
{
    struct Token const *tknSym;
    token.tokenType=-1;
    token.tokenNum=TKN_ERROR;
    for( tknSym = keyword_operator; tknSym->keyword != ""; tknSym++)
    {
        if( strcasecmp(tkn.c_str(),tknSym->keyword.c_str()) == 0 )
        {
            token.tokenNum = tknSym->tokenNum;
            token.tokenType = tknSym->tokenType;
            return true;
        }
    }
    return false;
}

void Tokenizer::goNextLine()
{
    gotoRowNum(rowTxt+1);
    return;
}

void Tokenizer::gotoRowNum( unsigned num )
{
    if( num > numRows-1 )
    {
        token.keyword = "";
        token.tokenNum = TKN_ENDOFINPUT;
        token.tokenType = TYPE_OTHER;
        return;
    }
    rowTxt=num;
    currLine = (*txt)[ rowTxt ];
    currPosLine = 0;
    return;
}

void Tokenizer::next()
{
    lenLine = currLine.length();
    token.keyword="";
    token.tokenNum=TKN_ERROR;
    token.tokenType=-1;

    // jump the empty line : AN 3
    if(lenLine==0)
    {
        rowTxt++;
        setCurrentLine();
        lenLine = currLine.length();
    }

    // cancel space
    while( (currPosLine <= lenLine-1) && (currLine[currPosLine] == ' ') )
    {
        currPosLine++;
    }

    //DEBUG_OUT("len_line:"<<lenLine<<" line: "<<currLine<<" currline:" <<  currPosLine << " row:" << rowTxt << endl);

    // check the end of program
    if( rowTxt > (numRows-1) )
    {
        token.keyword = "";
        token.tokenNum = TKN_ENDOFINPUT;
        token.tokenType = TYPE_OTHER;
        return;
    }

    // che if is the end of line or text
    if( currPosLine > (lenLine -1) )
    {
        if( rowTxt >= (numRows-1) )
        {
            token.keyword = "";
            token.tokenNum = TKN_ENDOFINPUT;
            token.tokenType = TYPE_OTHER;
            return;
        }
        // if not, goes the next line
        rowTxt++;
        setCurrentLine();
        token.keyword = "";
        token.tokenNum = TKN_ENDOFLINE;
        token.tokenType = TYPE_OTHER;
        return;
    }

    if( isBeginningLine() && isHash() )
    {
        // get the label
        currPosLine++;
        token.keyword = getLabel();
        DEBUG_OUT("label: "<<token.keyword<<endl);
        token.tokenNum = TKN_LABEL;
        token.tokenType = TYPE_OTHER;
        currPosLine = lenLine-1;
        return;
    }
    // get a const number
    else if( isdigit( currLine[currPosLine] ) || currLine[currPosLine] == '.' )
    {
        while( (currPosLine <= lenLine-1) &&
                ( isdigit( currLine[currPosLine] ) ||
                currLine[currPosLine] == '.') )
        {
            token.keyword += currLine[currPosLine];
            currPosLine++;
        }
        // if the next char of a number is a alpha error !
        if(currPosLine <= lenLine-1)
        {
            if( isalpha(currLine[currPosLine]) )
            {
                error=true;
                errorMsg="TOKENIZER:wrong number.";
                return;
            }
        }
        token.tokenNum = TKN_NUMBER_CONST;
        token.tokenType = TYPE_NAME_VAR;
        DEBUG_OUT( "token const |" << token.keyword <<"|"<< endl );
        return;
    }
    // get a constant string
    else if( currLine[currPosLine] == '"')
    {
        currPosLine++;
        while( (currPosLine <= lenLine-1) &&
                currLine[currPosLine] != '"')
        {
            token.keyword += currLine[currPosLine];
            currPosLine++;
        }
        if( (currPosLine==lenLine-1) && currLine[currPosLine] != '"' )
        {
            error=true;
            errorMsg="TOKENIZER:string not ended.";
            return;
        }
        currPosLine++;
        token.tokenNum = TKN_STRING_CONST;
        token.tokenType = TYPE_NAME_VAR;
        DEBUG_OUT( "token const |" << token.keyword <<"|"<< endl );
        return;
    }
    // get the not alpfanum symbol
    else if( isSymbol(currLine[currPosLine]) )
    {
        DEBUG_OUT( "next: simbolo " << endl );
        bool twoChar = isSymbol(currLine[currPosLine+1]); // controllo se è un simbolo di due caratteri  <> >= <=
        token.keyword += currLine[currPosLine];
        currPosLine++;
        DEBUG_OUT( "next: valore keyword " << token.keyword << endl );
        DEBUG_OUT( "next: valore keyword successivo" << currLine[currPosLine+1] << endl );

        // check the symbol
        if( acceptSymbol(token.keyword) )
        {
            DEBUG_OUT( "next: token symbol |" << token.keyword <<"|"<< endl );
            return;
        }

        if(twoChar)
        {
            if( currLine[currPosLine] == '>' || currLine[currPosLine] == '=' ) // vengono accettati solo <> >= <=
            {
                token.keyword += currLine[currPosLine];
                currPosLine++;
            }
            //token.keyword = currLine[currPosLine];
            DEBUG_OUT( "next: token char |" << token.keyword <<"|"<< endl );

        }
        // is a operator ?
        if( acceptOperator(token.keyword) )
        {
            DEBUG_OUT( "next: token operator |" << token.keyword <<"|"<< endl );
            return;
        }

        // isn't a right symbol
        error=true;
        errorMsg="TOKENIZER:symbol not accepted.";
        return;
    }
    // the group of alphanum char can be a command
    // a literal operator ( AND, OR, NOT ), a string variable name if '$' if
    // postfix, a label if '#' is postfix or a numeric variable name
    else if(isalpha(currLine[currPosLine]))
    {
        while( (currPosLine <= lenLine-1) &&
                isalnum( currLine[currPosLine] ))
        {
            token.keyword += currLine[currPosLine];
            currPosLine++;
        }
        // is a literal operator ?
        if( acceptOperator(token.keyword) )
        {
            DEBUG_OUT( "token operator |" << token.keyword <<"|"<< endl );
            return;
        }

        //controllo che sia un comando
        if( acceptCommand(token.keyword) )
        {
            DEBUG_OUT( "token command |" << token.keyword <<"|"<< endl );
            if( token.tokenType == TYPE_STRING_FUNCTION )
            {
                if( currLine[currPosLine] == '$' )
                {
                    currPosLine++;
                    return;
                }
                // isn't a right symbol
                error=true;
                errorMsg="TOKENIZER:wrong string function.";
                return;
            }
            return;
        }

        // is a string or a numeric variable name
        if( currLine[currPosLine] == '$' )
        {
            token.tokenNum = TKN_STRING_VARIABLE;
            token.tokenType = TYPE_NAME_VAR;
            currPosLine++;
        }
        // is a label
        else if( currLine[currPosLine] == '#' )
        {
            token.tokenNum = TKN_LABEL;
            token.tokenType = TYPE_OTHER;
            currPosLine++;
        }
        // is a user defined keyword ( such as procedure or function name )
        else if( currLine[currPosLine] == '@' )
        {
            token.tokenNum = TKN_USER_DEFINED;
            token.tokenType = TYPE_OTHER;
            currPosLine++;
        }

        else
        {
            token.tokenNum = TKN_NUMBER_VARIABLE;
            token.tokenType = TYPE_NAME_VAR;
        }
        DEBUG_OUT( "token finale |" << token.keyword <<"|"<< endl );
        return;
    }

    // the char is wrong
    token.tokenNum = TKN_ERROR;
    token.tokenType = -1;
    error=true;
    errorMsg="TOKENIZER:char not accepted.";
    DEBUG_OUT( "char not accept|" << currLine[currPosLine] <<"|"<< endl );

    return;
}

unsigned Tokenizer::searchLabel( string label )
{
    DEBUG_OUT( "cerco la label |" << label << "|" << endl );
    string hashLabel = string("#")+label;

    for( unsigned i=0; i < numRows-1; i++ )
    {
        if( (*txt)[i] == hashLabel ) return i;
    }
    error = true;
    errorMsg = "TOKENIZER:label not found.";
    return 0;
}

bool Tokenizer::isNextCharSquare()
{
    return viewNextChar() == '[';
}


int Tokenizer::strcasecmp(const char *s1, const char *s2)
{
    const unsigned char *us1 = (const unsigned char *)s1, *us2 = (const unsigned char *)s2;

    while (tolower(*us1) == tolower(*us2))
    {
        if (*us1++ == '\0') return 0;
        us2++;
    }
    return (tolower(*us1) - tolower(*us2));
}

void Tokenizer::pushPos()
{
    positionStack.push_back( rowTxt );
    positionStack.push_back( currPosLine );
    positionStack.push_back( lenLine );
}


void Tokenizer::popPos()
{
    rowTxt = positionStack.back();
    positionStack.pop_back();
    currPosLine = positionStack.back();
    positionStack.pop_back();
    rowTxt = positionStack.back();
    positionStack.pop_back();
}

