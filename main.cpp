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
#include "ambasic.hxx"
#include <iostream>
#include <fstream>

using namespace std;

int main(int argc, char *argv[])
{
    AMBasic* basic = new AMBasic();
    if( argc > 1)
    {
        string nameProg = string(argv[1]);
        basic->newProgram(nameProg);
        basic->execute();
        if( basic->inError() )
        {
            cerr << "AMBasic error." << endl;
            cerr << basic->getErrorMsg();
            return -1;
        }
    }
    else
        basic->shell();

    return 0;
}
