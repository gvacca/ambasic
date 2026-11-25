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
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <sstream>
#include <iostream>
#include "ambasic.hxx"
#include "amachine.hxx"

#define DEBUG 0

#if DEBUG
#define DEBUG_OUT(...)  cerr << "basic: " << __VA_ARGS__
#else
#define DEBUG_OUT(...)
#endif

AMBasic::AMBasic(std::vector<string> program, int numLines) {
	srand(time(0));
	bgColor = DEFAULT_BGCOLOR;
	fgColor = DEFAULT_FGCOLOR;
	tknz = new Tokenizer(program);
	init_interper();
}

AMBasic::AMBasic() {
	srand(time(0));
	bgColor = DEFAULT_BGCOLOR;
	fgColor = DEFAULT_FGCOLOR;
	tknz = new Tokenizer();
	init_interper();
}

void AMBasic::newProgram(string nameProgram) {
	int rows;

	freeTxtProgram();
	rows = AbstractMachine::instance()->load_text_program(programText,
			nameProgram);
	if (rows < 1) {
		set_error("AMBasic:error loading program.");
		return;
	}
	tknz->initTokenizer(programText);
	init_interper();
}

void AMBasic::init_interper() {
	errorMsg = "";
	error = false;
	finished = false;
	fineCicloFor = false;
	mem_string.clear();
	mem_number.clear();
	scope_var = "";
	expr_var_stack.clear();
	expr_sym_stack.clear();
	gosub_stack.clear();
	cycle_stack.clear();
	param_stack.clear();

	int position = 0;
	while (position < MAX_FILES) {
		mem_file_id[position] = NULL;
		position++;
	}

	if (tknz)
		tknz->reset();
}

void AMBasic::init_shell_interper() {
	errorMsg = "";
	error = false;
	finished = false;
	fineCicloFor = false;
	scope_var = "";
	expr_var_stack.clear();
	expr_sym_stack.clear();
	gosub_stack.clear();
	cycle_stack.clear();
	param_stack.clear();

	int position = 0;
	while (position < MAX_FILES) {
		mem_file_id[position] = NULL;
		position++;
	}

	if (tknz)
		tknz->reset();
}

void AMBasic::freeTxtProgram() {
	programText.clear();
	return;
}

// interactive sheel for AMBasic
void AMBasic::shell() {
	string cmd;

	initPrompt();
	endShell = false;
	while (!endShell) {
		shellText.clear();
		AbstractMachine::instance()->print_alnum("Ready.");
		AbstractMachine::instance()->print_ln();
		// get a command
		AbstractMachine::instance()->input_alnum(cmd);

		if (cmd.size() != 0) {
			shellText.push_back(cmd);
			tknz->initTokenizer(shellText);
			init_shell_interper();
			execute();
		}

		// if an error, print it
		if (inError()) {
			AbstractMachine::instance()->print_alnum("AMBasic error.");
			AbstractMachine::instance()->print_ln();
			AbstractMachine::instance()->print_alnum(getErrorMsg());
			AbstractMachine::instance()->print_ln();
		}

		cmd = "";
	}
}

void AMBasic::execute() {
	ifBlock = false;
	// prendo il primo token
	set_current_tkn();

	while (!tknz->inError() && !tknz->finish() && !finish() && !error) {
		string nameVar;
		DEBUG_OUT("execute token iniziale " << current_tkn.keyword << endl);

		switch (current_tkn.tokenType) {
		case TYPE_NAME_VAR:
		case TYPE_COMMAND:
			exec_command();
			break;
		case TYPE_COMMAND_ITERATIONS:
			exec_command();
			break;
		case TYPE_COMMAND_CONDITIONAL:
			exec_command_conditional();
			break;
		case TYPE_COMMAND_ACCESSORY:
			// this commands must not be at the beginning of line
			if (beginning_of_line) {
				set_error("AMBasic:syntax error.");
				break;
			}
			break;
		case TYPE_OTHER:
			if (current_tkn.tokenNum == TKN_ENDOFLINE) {
				set_current_tkn();
			}
			break;
		default:
			set_error("AMBasic:unkwon command syntax error.");
			break;
		}
	}
}

void AMBasic::exec_command() {
	unsigned lineLabel, lineToReturn, lineWhile;
	bool print_comma = false, letArray = false, onGoto = false, onGosub = false;
	string nameVar;
	Variable_type typeVarLet;
	CycleState cycle;
	short cardinalityArray = 0;
	short arrayIdx[MAX_ARRAY_CARDINALITY];
	float opNum1, opNum2;
	string opStr1, opStr2;

	switch (current_tkn.tokenNum) {
	case TKN_END:
		finished = true;
		tknz->reset();
		break;
	case TKN_DIM:
		DEBUG_OUT("commando DIM" << endl);
		// next token must be a variable name
		set_current_tkn();
		if (current_tkn.tokenNum == TKN_NUMBER_VARIABLE
				|| current_tkn.tokenNum == TKN_STRING_VARIABLE) {
			short card = 1;
			string arrayName = current_tkn.keyword;
			// find the type of array
			Variable_type arrayType =
					(current_tkn.tokenNum == TKN_NUMBER_VARIABLE) ?
							TYPE_NUMBER : TYPE_STRING;
			short dimSize[MAX_ARRAY_CARDINALITY];

			set_current_tkn();
			if (current_tkn.tokenNum != TKN_LEFTPAREN) // get a left parenthesis
					{
				set_error("AMBasic: syntax error.");
				break;
			}
			set_current_tkn();
			do {
				// the next token must be a number constant, and it is the size
				// of the current dimension
				if (current_tkn.tokenNum == TKN_NUMBER_CONST) {
					define_const(&expr_result, current_tkn.keyword,
							TYPE_NUMBER);
					dimSize[card - 1] = expr_result.nval;
				} else {
					set_error(
							"AMBasic: syntax error, dimension must be a number const.");
					break;
				}
				set_current_tkn();
				// now check if is a comma for another dimension
				if (current_tkn.tokenNum == TKN_COMMA) {
					// for each comma, increment the cardinality
					card++;
					if (card > MAX_ARRAY_CARDINALITY) {
						set_error("AMBasic:too many dimensions for DIM.");
						break;
					}
					set_current_tkn();
				}
			} while (current_tkn.tokenNum != TKN_RIGHTPAREN);
			define_array(arrayName, arrayType, card, dimSize);
		} else {
			set_error("AMBasic:DIM syntax error.");
		}
		set_current_tkn();
		break;
	case TKN_PRINT:
		DEBUG_OUT("exec print "<<endl);
		set_current_tkn();
		print_comma = (current_tkn.tokenNum == TKN_COMMA);
		do {
			DEBUG_OUT("exec print KEYWORD: "<<current_tkn.keyword<<endl);

			// if there is a comma, skip
			if (print_comma) {
				AbstractMachine::instance()->print_tab();
				set_current_tkn();
				print_comma = (current_tkn.tokenNum == TKN_COMMA);
			}

			if (current_tkn.tokenNum == TKN_ENDOFLINE)
				break;

			// evalute axpression after print
			evaluate_expr();
			if (error)
				break;

			if (expr_result.type == TYPE_NUMBER) {
				AbstractMachine::instance()->print_alnum(
						convert_to_str(expr_result.nval));
				//cout << convert_to_str(expr_result.nval) << endl;
			} else {
				DEBUG_OUT("stampo string"<<endl);
				AbstractMachine::instance()->print_alnum(expr_result.sval);
				//cout << expr_result.sval << endl;
			}
			print_comma = (current_tkn.tokenNum == TKN_COMMA);

		} while (print_comma);
		AbstractMachine::instance()->print_ln();
		set_current_tkn();
		break;
    case TKN_DEFAULTCOLOR:
        DEBUG_OUT("exec defaultcolor "<<endl);
        AbstractMachine::instance()->set_text_color(DEFAULT_FGCOLOR,DEFAULT_BGCOLOR);
        set_current_tkn();
        break;
    case TKN_CLS:
        DEBUG_OUT("exec cls "<<endl);
        AbstractMachine::instance()->cls();
        set_current_tkn();
        break;
    case TKN_COLOR:
        DEBUG_OUT("exec color "<<endl);
        set_current_tkn();

		// first parameter
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
					set_error("AMBasic: COLOR syntax error, expected first const or number variable.");
			break;
		}

		opNum1 = expr_result.nval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: COLOR missing comma");
		}
		// salto la virgola
		set_current_tkn();

		// second parameter
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error(
					"AMBasic: COLOR syntax error, expected second const or number variable..");
			break;
		}

		opNum2 = expr_result.nval;

        AbstractMachine::instance()->set_text_color((int)opNum1,(int)opNum2);

		set_current_tkn();
        // END COLOR
        break;
	case TKN_FOR:
		DEBUG_OUT("exec for "<<endl);
		cycle.type = FOR_CYCLE;
		set_current_tkn();
		if (current_tkn.tokenNum != TKN_NUMBER_VARIABLE) {
			set_error(
					"AMBasic: FOR syntax error, expected first number variable.");
			break;
		}

		cycle.for_variable = current_tkn.keyword;
		set_current_tkn();
		if (current_tkn.tokenNum != TKN_EQ) {
			set_error("AMBasic: FOR syntax error, expected an assignment.");
			break;
		}
		set_current_tkn();
		evaluate_expr();
		if (error)
			break;
		store_var(expr_result, cycle.for_variable);
		// la first_op is the FOR variable
		first_op = expr_result;

		// expect token TO
		if (current_tkn.tokenNum != TKN_TO) {
			set_error("AMBasic: FOR syntax error, TO expected.");
			break;
		}
		set_current_tkn();
		if (current_tkn.tokenNum != TKN_NUMBER_VARIABLE
				&& current_tkn.tokenNum != TKN_NUMBER_CONST) {
			set_error(
					"AMBasic: FOR syntax error, expected number variable after TO.");
			break;
		}
		// second_op is the variable TO
		if (current_tkn.tokenNum == TKN_NUMBER_VARIABLE) {
			read_var(&second_op, current_tkn.keyword, TYPE_NUMBER);
		} else {
			define_const(&second_op, current_tkn.keyword, TYPE_NUMBER);
		}
		// if at the first pass the FOR variable is greater than TO variable
		// jump to the NEXT statement else save this variables in the cycle stack
		if (first_op.nval > second_op.nval) {
			bool foundNext = false;
			set_current_tkn();
			while (!tknz->inError() && !tknz->finish() && !foundNext) {
				foundNext = (current_tkn.tokenNum == TKN_NEXT);
				set_current_tkn();
			}

			if (!foundNext) {
				set_error("AMBasic: FOR syntax error, FOR without NEXT.");
			} else {
				// excecute jump
				DEBUG_OUT("execute jump "<<endl);
				tknz->gotoRowNum(tknz->rowNumber() + 1);
				fineCicloFor = true;
			}
		} else {
			cycle.to_variable = second_op;
			cycle.row_start_cycle = tknz->rowNumber();
			cycle_stack.push_front(cycle);
		}
		set_current_tkn();
		break;
	case TKN_NEXT:
		DEBUG_OUT("exec next "<<endl);
		// check if in the cycle stack the last item is a FOR
		if (cycle_stack.empty()) {
			set_error("AMBasic: NEXT syntax error, expected a cycle.");
			break;
		}
		cycle = cycle_stack.front();
		if (!(cycle.type == FOR_CYCLE)) {
			set_error("AMBasic: NEXT syntax error, expected a FOR.");
			break;
		} else {
			read_var(&first_op, cycle.for_variable, TYPE_NUMBER);
			DEBUG_OUT("variabili nel NEXT: preso il first " << first_op.nval << endl);
			second_op = cycle.to_variable;
			//step_var(&first_op,1);
			first_op.nval += 1;
			DEBUG_OUT("variabili nel NEXT: for " << first_op.nval << " to " << second_op.nval<<endl);
			if (first_op.nval > second_op.nval) {
				DEBUG_OUT("fine ciclo "<<endl);
				cycle_stack.pop_front();
				fineCicloFor = true;
				//tknz->goNextLine();
			} else {
				DEBUG_OUT("NON fine ciclo "<<endl);
				store_var(first_op, cycle.for_variable);
				tknz->gotoRowNum(cycle.row_start_cycle + 1);
			}
		}
		DEBUG_OUT("Token fine ciclo "<<endl);
		set_current_tkn();
		// controllo se c'e' la variabile del ciclo
		if (current_tkn.tokenNum == TKN_NUMBER_VARIABLE && fineCicloFor) {
			if (current_tkn.keyword != cycle.for_variable) {
				set_error(
						"AMBasic: NEXT syntax error, expected last FOR variable.");
				break;
			}
			set_current_tkn();
		}
		fineCicloFor = false;
		break;
	case TKN_WHILE:
		DEBUG_OUT("exec WHILE at row num "<<tknz->rowNumber()<<endl);
		// evaluate immediately the expression
		lineWhile = tknz->rowNumber();
		set_current_tkn();
		evaluate_expr();
		if (error)
			break;

		// if the result is FALSE jump to to the next statement WEND
		if (expr_result.nval == 0) {
			// found the next WEND
			bool foundWend = false;
			set_current_tkn();
			while (!tknz->inError() && !tknz->finish() && !foundWend) {
				foundWend = (current_tkn.tokenNum == TKN_WEND);
				set_current_tkn();
			}

			if (!foundWend) {
				set_error("AMBasic: WHILE syntax error, WHILE without WEND.");
			} else {
				// found WEND
				// erase this while cycle from stack if exist
				CycleState erase_cycle;
				if (!cycle_stack.empty())
					erase_cycle = cycle_stack.front();
				if (erase_cycle.type == WHILE_CYCLE
						|| erase_cycle.row_start_cycle == lineWhile) {
					DEBUG_OUT("erase from cycle_stack  "<<endl);
					cycle_stack.pop_front();
				}

				// excecute jump at the statement after the WEND ( not +1 because there is a set_current_tkn() that do it )
				tknz->gotoRowNum(tknz->rowNumber());
			}
		} else {
			CycleState in_stack_cycle;

			cycle.type = WHILE_CYCLE;
			cycle.row_start_cycle = lineWhile;
			// check if this WHILE cycle is already in the cycle stack
			if (!cycle_stack.empty())
				in_stack_cycle = cycle_stack.front();
			if (in_stack_cycle.type != WHILE_CYCLE
					|| in_stack_cycle.row_start_cycle != lineWhile) {
				DEBUG_OUT("save in cycle_stack  "<<endl);
				cycle_stack.push_front(cycle);
			}
		}
		set_current_tkn();
		break;
	case TKN_WEND:
		// check if in the cycle stack the last item is a WHILE
		if (cycle_stack.empty()) {
			set_error("AMBasic: WHILE syntax error, expected a WEND.");
			break;
		}
		cycle = cycle_stack.front();
		if (cycle.type != WHILE_CYCLE) {
			set_error("AMBasic: WHILE syntax error, expected a WEND.");
		} else {
			// excecute jump at the statement where is the WHILE
			DEBUG_OUT("wend goto to while row number "<<cycle.row_start_cycle<<endl);
			tknz->gotoRowNum(cycle.row_start_cycle);
		}
		set_current_tkn();
		break;
	case TKN_DO:
		DEBUG_OUT("exec DO "<<endl);
		// save the info about the DO cycle
		cycle.type = DO_CYCLE;
		DEBUG_OUT("exec DO salvo al alinea "<<tknz->rowNumber()<<endl);
		cycle.row_start_cycle = tknz->rowNumber();
		cycle_stack.push_front(cycle);

		set_current_tkn();
		break;
	case TKN_UNTIL:
		DEBUG_OUT("exec UNTIL "<<endl);
		set_current_tkn();
		// evaluate immediately the expression
		evaluate_expr();
		if (error)
			break;

		cycle = cycle_stack.front();
		if (cycle.type != DO_CYCLE) {
			set_error("AMBasic: UNTIL syntax error, expected a DO.");
		}

		// if the result is TRUE teminate the cycle
		if (expr_result.nval != 0) {
			DEBUG_OUT("UNTIL go next line "<<endl);
			// erase from the stack this cycle
			cycle_stack.pop_front();
			//tknz->goNextLine();
			break;
		} else {
			DEBUG_OUT("UNTIL go DO line "<<cycle.row_start_cycle<<endl);
			// excecute jump at the statement after the DO statement
			tknz->gotoRowNum(cycle.row_start_cycle + 1);
		}
		set_current_tkn();
		break;
	case TKN_INPUT:
		set_current_tkn();
		// mi aspetto una variabile
		if (current_tkn.tokenType != TYPE_NAME_VAR) {
			set_error(
					"AMBasic: input syntax error, expected a string or variable.");
			break;
		}
		// if the string is a const, print it
		if (current_tkn.tokenNum == TKN_STRING_CONST) {
			define_const(&expr_result, current_tkn.keyword, TYPE_STRING);
			AbstractMachine::instance()->print_alnum(expr_result.sval);
			set_current_tkn();
			// now expect a comma
			if (current_tkn.tokenNum != TKN_COMMA) {
				set_error("AMBasic: input syntax error, expected a comma.");
				break;
			}
			set_current_tkn();
		}

		if (current_tkn.tokenNum == TKN_STRING_VARIABLE
				|| current_tkn.tokenNum == TKN_NUMBER_VARIABLE) {
			// the name of input variable is in the current_tkn.keyword
			string inStr;
			AbstractMachine::instance()->input_alnum(inStr);
			define_const(&expr_result, inStr,
					current_tkn.tokenNum == TKN_STRING_VARIABLE ?
							TYPE_STRING : TYPE_NUMBER);
			store_var(expr_result, current_tkn.keyword);
		} else {
			set_error(
					"AMBasic: input syntax error, expected a input variable.");
			break;
		}
		set_current_tkn();
		break;
	case TKN_GET:
		set_current_tkn();
		// mi aspetto una variabile
		if (current_tkn.tokenType != TYPE_NAME_VAR) {
			set_error("AMBasic: get syntax error, expected a variable.");
			break;
		} else {
			// the name of input variable is in the current_tkn.keyword
			char inChr;
			AbstractMachine::instance()->get_char(inChr);
			string inStr(1, inChr);
			if (current_tkn.tokenNum == TKN_STRING_VARIABLE) {
				define_const(&expr_result, inStr, TYPE_STRING);
				store_var(expr_result, current_tkn.keyword);
			} else if (current_tkn.tokenNum == TKN_NUMBER_VARIABLE) {
				if (isdigit(inChr)) {
					define_const(&expr_result, inStr, TYPE_NUMBER);
					store_var(expr_result, current_tkn.keyword);
				} else {
					set_error("AMBasic: get illegal input, expected a number.");
					break;
				}
			} else {
				set_error("AMBasic: get syntax error, expected a variable.");
				break;
			}
		}

		set_current_tkn();
		break;
	case TKN_ON:
		DEBUG_OUT("exec on "<<endl);
		set_current_tkn();
		evaluate_expr();

		if (error)
			break;

		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: syntax error, on expected a variable number.");
			break;
		}
		// remember: after an evaluate_expr don't call set_current_tkn()
		if (current_tkn.tokenNum == TKN_GOTO) {
			DEBUG_OUT("exec on goto"<<endl);
			onGoto = true;
		} else if (current_tkn.tokenNum == TKN_GOSUB) {
			DEBUG_OUT("exec on gosub"<<endl);
			onGosub = true;
		} else {
			set_error("AMBasic: syntax error, on expected goto or gosub.");
			break;
		}
		// now get the label at position of the ON value
		if (onGoto || onGosub) {
			bool labelFound = false;
			short idxLabel = 1;
			short onLabel = (short) expr_result.nval;
			do {
				set_current_tkn();
				if (!(current_tkn.tokenNum == TKN_LABEL)) {
					set_error("AMBasic:syntax error, on without label.");
					break;
				}
				lineLabel = tknz->searchLabel(current_tkn.keyword);
				labelFound = (idxLabel == onLabel);
				if (labelFound)
					break;

				set_current_tkn();
				if (!(current_tkn.tokenNum == TKN_COMMA)) {
					set_error("AMBasic:syntax error, on without comma.");
					break;
				}
				idxLabel++;
			} while (idxLabel <= onLabel);

			if (labelFound) {
				lineLabel = tknz->searchLabel(current_tkn.keyword);
				if (tknz->inError()) {
					set_error(tknz->getErrorMsg());
					break;
				}
				if (onGoto) {
					tknz->gotoRowNum(lineLabel + 1);
				} else {
					// save the line after the gobus in the stack
					gosub_stack.push_front(tknz->rowNumber());
					tknz->gotoRowNum(lineLabel + 1);
				}
			} else {
				set_error(
						"AMBasic:syntax error, on value exceeds number of label.");
				break;
			}
		}
		set_current_tkn();
		break;
	case TKN_GOTO:
		set_current_tkn();
		if (!(current_tkn.tokenNum == TKN_LABEL)) {
			set_error("AMBasic:syntax error, goto without label.");
			break;
		}
		lineLabel = tknz->searchLabel(current_tkn.keyword);
		if (tknz->inError()) {
			set_error(tknz->getErrorMsg());
			break;
		}
		tknz->gotoRowNum(lineLabel + 1);
		set_current_tkn();
		break;
	case TKN_GOSUB:
		set_current_tkn();
		if (!(current_tkn.tokenNum == TKN_LABEL)) {
			set_error("AMBasic:syntax error, gosub without labe.l");
			break;
		}
		lineLabel = tknz->searchLabel(current_tkn.keyword);
		if (tknz->inError()) {
			set_error(tknz->getErrorMsg());
			break;
		}
		// save the line after the gosub in the stack
		gosub_stack.push_front(tknz->rowNumber());
		tknz->gotoRowNum(lineLabel + 1);
		set_current_tkn();
		break;
	case TKN_RETURN:
		DEBUG_OUT("RETURN" <<endl);
		// if find a token RETURN and find nothing in the gosub stack, error !
		if (gosub_stack.size() == 0) {
			set_error("AMBasic: RETURN without GOSUB.");
			break;
		}
		lineToReturn = gosub_stack.front();
		DEBUG_OUT( "return to line " << lineToReturn << endl );
		tknz->gotoRowNum(lineToReturn + 1);
		gosub_stack.pop_front();
		set_current_tkn();
		break;
	case TKN_OPEN:
		DEBUG_OUT("execute OPEN" <<endl);
		set_current_tkn();

		// first parameter
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: OPEN syntax error, id file must be a number.");
			break;
		}

		opNum1 = expr_result.nval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: OPEN missing comma");
		}
		// salto la virgola
		set_current_tkn();

		// second parameter
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_STRING) {
			set_error(
					"AMBasic: OPEN syntax error, name file must be a string.");
			break;
		}

		opStr1 = expr_result.sval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: OPEN missing comma");
		}
		// salto la virgola
		set_current_tkn();

		// third parameter
		evaluate_expr();
		if (error)
			break;

		// expect a string variable
		if (expr_result.type != TYPE_STRING) {
			set_error("AMBasic: OPEN syntax error, mode must be a string.");
			break;
		}
		opStr2 = expr_result.sval;
		// salto la virgola
		set_current_tkn();

		// fourth parameter
		evaluate_expr();
		if (error)
			break;

		// expect a string number
		if (expr_result.type != TYPE_NUMBER) {
			set_error(
					"AMBasic: OPEN syntax error, type file must be a number.");
			break;
		}
		opNum2 = expr_result.nval;

		// create the id file
		DEBUG_OUT("Open par :" << opNum1 << "," << opStr1 << "," << opStr2 << "," << opNum2 << endl);
		new_id_file((int) opNum1, opStr1, opStr2,
				((int) opNum2 == 0) ? SEQ_FILE : RND_FILE);
		if (error)
			break;

		set_current_tkn();
		break;
	case TKN_CLOSE:
		DEBUG_OUT("execute CLOSE" <<endl);
		set_current_tkn();

		evaluate_expr();

		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error(
					"AMBasic: CLOSE syntax error, id must be a number constant or variable.");
			break;
		}

		free_id_file((int) expr_result.nval);
		if (error)
			break;

		set_current_tkn();
		break;
	case TKN_FPRINT:
		DEBUG_OUT("execute FPRINT" <<endl);
		set_current_tkn();

		// first parameter
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error(
					"AMBasic: FPRINT syntax error, id file must be a number.");
			break;
		}

		opNum1 = expr_result.nval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: FPRINT missing comma");
		}

		set_current_tkn();
		// second parameter
		evaluate_expr();
		if (error)
			break;

		// mi aspetto una variabile o costante stringa
		if (expr_result.type == TYPE_STRING) {
			write_line_txt(expr_result.sval, (int) opNum1);
		} else {
			set_error(
					"AMBasic: FPRINT syntax error, expected a string constant or variable.");
			break;
		}
		set_current_tkn();
		break;
	case TKN_FINPUT:
		DEBUG_OUT("execute FINPUT" <<endl);
		set_current_tkn();

		// first parameter
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error(
					"AMBasic: FINPUT syntax error, id file must be a number.");
			break;
		}

		opNum1 = expr_result.nval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: FINPUT missing comma");
		}

		// second parameter, must be a variable
		set_current_tkn();

		// mi aspetto una variabile stringa
		if (current_tkn.tokenNum == TKN_STRING_VARIABLE) {
			string bufStr;
			read_line_txt(bufStr, (int) opNum1);
			store_var(bufStr, current_tkn.keyword);
		} else {
			set_error(
					"AMBasic: FPRINT syntax error, expected a string variable.");
			break;
		}
		set_current_tkn();
		break;
	case TKN_FPUTC:
		DEBUG_OUT("execute FPUTC" <<endl);
		set_current_tkn();

		// first parameter
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: FPUTC syntax error, id file must be a number.");
			break;
		}

		opNum1 = expr_result.nval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: FPUTC missing comma");
		}

		// second parameter
		set_current_tkn();

		// mi aspetto una variabile o costante stringa
		if (expr_result.type == TYPE_STRING) {
			write_char(expr_result.sval, (int) opNum1);
		} else {
			set_error(
					"AMBasic: FPUTC syntax error, expected a string constant or variable.");
			break;
		}
		set_current_tkn();
		break;
	case TKN_FGETC:
		DEBUG_OUT("execute FGETC" <<endl);
		set_current_tkn();

		// first parameter is the ID file
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: FGETC syntax error, id file must be a number.");
			break;
		}

		opNum1 = expr_result.nval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: FGETC missing comma");
		}

		// second parameter
		set_current_tkn();

		// mi aspetto una variabile stringa
		if (current_tkn.tokenNum == TKN_STRING_VARIABLE) {
			string bufStr;
			read_char(bufStr, (int) opNum1);
			store_var(current_tkn.keyword, bufStr);
		} else {
			set_error(
					"AMBasic: FGETC syntax error, expected a string variable.");
			break;
		}

		set_current_tkn();
		break;
	case TKN_FIELD:
		DEBUG_OUT("execute FIELD" <<endl);
		set_current_tkn();

		// the name of field is represented as a name of a number variable
		if (current_tkn.tokenNum == TKN_STRING_CONST) {
			string nameField = current_tkn.keyword;
			set_current_tkn();

			vector<Field_element> field;

			// get the variables that compose the field
			while (current_tkn.tokenNum != TKN_ENDOFLINE) {
				Variable varField;
				Field_element *fe;

				if (current_tkn.tokenNum == TKN_ENDOFLINE)
					break;

				if (current_tkn.tokenNum != TKN_COMMA) {
					set_error("AMBasic: FIELD missing comma");
					break;
				}
				set_current_tkn();

				// take the name of variable
				if (current_tkn.tokenNum == TKN_NUMBER_VARIABLE) {
					read_var(&varField, current_tkn.keyword, TYPE_NUMBER);
					fe = new (Field_element);
					fe->len = sizeof(varField.nval);
					fe->nameVar = current_tkn.keyword;
					fe->type = TYPE_NUMBER;
					set_current_tkn();
				} else if (current_tkn.tokenNum == TKN_STRING_VARIABLE) {
					fe = new (Field_element);
					fe->nameVar = current_tkn.keyword;
					fe->type = TYPE_STRING;
					set_current_tkn();
					if (current_tkn.tokenNum != TKN_AS) {
						set_error("AMBasic: FIELD missing AS");
						break;
					}

					set_current_tkn();
					evaluate_expr();
					// get len field after the token 'AS'
					if (expr_result.type != TYPE_NUMBER) {
						set_error(
								"AMBasic: FIELD length string must be a number");
						break;
					} DEBUG_OUT("comman FIELD, vlue AS " <<expr_result.nval<<endl);
					fe->len = expr_result.nval;
				} else {
					set_error(
							"AMBasic: FIELD syntax error, expected a variable.");
					break;
				}
				field.push_back(*fe);

			}
			fields[nameField] = field;
		} else {
			set_error("AMBasic: FIELD syntax error, expected a name field.");
			break;
		}

		set_current_tkn();
		break;
	case TKN_FWRITE:
		DEBUG_OUT("execute FWRITE" <<endl);
		set_current_tkn();

		// first parameter is the ID file
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error(
					"AMBasic: FWRITE syntax error, id file must be a number.");
			break;
		}

		opNum1 = expr_result.nval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: FWRITE missing comma");
		}

		// second parameter
		set_current_tkn();

		// the name of field is represented as a name of a number variable
		if (current_tkn.tokenNum == TKN_STRING_CONST) {
			string nameField = current_tkn.keyword;

			// check if the field 'nameField' exist in vector of fields
			map<string, vector<Field_element> >::iterator it = fields.find(
					nameField);

			// if doesn't exist, exit with error
			if (it == fields.end()) {
				set_error("AMBasic: FWRITE, field name of undeclared");
				break;
			}

			vector<Field_element> field = fields[nameField];

			// for each variable of field, write in file its block memory
			for (vector<Field_element>::iterator itField = field.begin();
					itField != field.end(); itField++) {
				unsigned char *varMemory = NULL;
				Variable varField;

				// take the type of variable
				if (itField->type == TYPE_NUMBER) {
					read_var(&varField, itField->nameVar, TYPE_NUMBER);
					varMemory = (unsigned char *) malloc(itField->len);
					// copy the rappresentation of variable in the memory block
					memcpy(varMemory, &varField.nval, itField->len);
				} else if (itField->type == TYPE_STRING) {
					read_var(&varField, itField->nameVar, TYPE_STRING);
					// copy the rappresentation of variable in the memory block
					varMemory = (unsigned char *) malloc(itField->len);
					// ATTENTION: there isn't the char '\0' at the end
					strncpy((char *) varMemory, varField.sval.c_str(),
							itField->len);
				}

				// write the block memory on file
				write_block(varMemory, itField->len, opNum1);
				if (varMemory != NULL) {
					free(varMemory);
				}
			}
		} else {
			set_error("AMBasic: FWRITE syntax error, expected a name field.");
			break;
		}

		set_current_tkn();
		break;
	case TKN_FREAD:
		DEBUG_OUT("execute FREAD" <<endl);
		set_current_tkn();

		// first parameter is the ID file
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: FREAD syntax error, id file must be a number.");
			break;
		}

		opNum1 = expr_result.nval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: FREAD missing comma");
		}

		// second parameter
		set_current_tkn();

		// the name of field is represented as a name of a number variable
		if (current_tkn.tokenNum == TKN_STRING_CONST) {
			string nameField = current_tkn.keyword;

			// check if the field 'nameField' exist in vector of fields
			map<string, vector<Field_element> >::iterator it = fields.find(
					nameField);

			// if doesn't exist, exit with error
			if (it == fields.end()) {
				set_error("AMBasic: FREAD, field name undeclared");
				break;
			}

			vector<Field_element> field = fields[nameField];

			// for each variable of field, write in file its block memory
			for (vector<Field_element>::iterator itField = field.begin();
					itField != field.end(); itField++) {
				unsigned char *varMemory = NULL;
				float numVal;
				string strVal;

				// take the type of variable
				if (itField->type == TYPE_NUMBER) {
					varMemory = (unsigned char *) malloc(itField->len);
					// read the block memory from file
					read_block(varMemory, itField->len, opNum1);
					// copy the memory block in the memory of variable
					memcpy(&numVal, varMemory, itField->len);
					// save the variable with new value
					store_var(numVal, itField->nameVar);
				} else if (itField->type == TYPE_STRING) {
					varMemory = (unsigned char *) malloc(itField->len + 1);
					// read the block memory from file
					read_block(varMemory, itField->len, opNum1);
					varMemory[itField->len] = '\0'; // terminate string
					strVal = string((char*) varMemory);
					// save the variable with new value
					store_var(strVal, itField->nameVar);
				}
				// release the varMemory
				if (varMemory != NULL) {
					free(varMemory);
				}
			}
		} else {
			set_error("AMBasic: FREAD syntax error, expected a name field.");
			break;
		}

		set_current_tkn();
		break;
	case TKN_FSEEK:
		DEBUG_OUT("execute FSEEK" <<endl);
		set_current_tkn();

		// first parameter is the ID file
		evaluate_expr();
		if (error)
			break;

		// expect a number variable
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: FSEEK syntax error, id file must be a number.");
			break;
		}

		opNum1 = expr_result.nval;
		// take comma
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: FSEEK missing comma");
		}

		// second parameter is the position
		set_current_tkn();
		evaluate_expr();
		if (error)
			break;

		if (expr_result.type != TYPE_NUMBER) {
			set_error(
					"AMBasic: FSEEK syntax error, position file must be a number.");
			break;
		}

		opNum2 = expr_result.nval;
		DEBUG_OUT("FSEEK file numero " <<opNum1<<" spostamento " <<opNum2 <<endl);
		seek_file((long int) opNum2, opNum1);
		if (error)
			break;

		set_current_tkn();
		break;
	case TKN_LOAD:
		DEBUG_OUT("execute LOAD" <<endl);
		set_current_tkn();
		evaluate_expr();

		if (error)
			break;

		// mi aspetto una variabile o costante stringa
		if (expr_result.type != TYPE_STRING) {
			set_error(
					"AMBasic: LOAD syntax error, expected a string constant or variable.");
			break;
		}
		freeTxtProgram();
		if (AbstractMachine::instance()->load_text_program(programText,
				expr_result.sval) < 0) {
			set_error("AMBasic: LOAD error loading program.");
			break;
		}
		set_current_tkn();
		break;
	case TKN_RUN:
		DEBUG_OUT("execute RUN" <<endl);
		// init the tokenizer with the programText and go !
		if (!programText.empty()) {
			tknz->initTokenizer(programText);
			init_interper();
		}
		set_current_tkn();
		break;
	case TKN_LIST:
		DEBUG_OUT("execute LIST" <<endl);
		for (vector<string>::iterator it = programText.begin();
				it != programText.end(); it++) {
			AbstractMachine::instance()->print_alnum(*it);
			AbstractMachine::instance()->print_ln();
		}
		set_current_tkn();
		break;
	case TKN_BYE:
		endShell = true;
		set_current_tkn();
		break;
	case TKN_DAD:
		AbstractMachine::instance()->print_alnum(
				"This is Antonio e Mattia basic (AMbasic). Enjoy it !");
		AbstractMachine::instance()->print_ln();
		set_current_tkn();
		break;
	case TKN_BEEP:
		AbstractMachine::instance()->beep();
		set_current_tkn();
		break;
	case TKN_REM:
		tknz->goNextLine();
		set_current_tkn();
		break;
	case TKN_NUMBER_VARIABLE:
		DEBUG_OUT("Comando LET number"<<endl);
	case TKN_STRING_VARIABLE:
		DEBUG_OUT("Comando LET string"<<endl);
	case TKN_LET:
		// if found a variable name at the beginning of line this is allocation
		// else error
		DEBUG_OUT("Comando LET"<<endl);

//        if( !beginning_of_line && !current_tkn.tokenNum == TKN_LET )
		if (!beginning_of_line && !ifBlock) {
			set_error("AMBasic:LET syntax error.");
			break;
		}

		if (current_tkn.tokenNum == TKN_LET) {
			set_current_tkn();
		}

		// get variable name
		nameVar = current_tkn.keyword;
		typeVarLet = (
				(current_tkn.tokenNum == TKN_NUMBER_VARIABLE) ?
						TYPE_NUMBER : TYPE_STRING);

		set_current_tkn();

		// check if is an array
		if (current_tkn.tokenNum == TKN_LEFTSQUARE) {
			// get info about the array
			set_current_tkn();
			short dimSize[MAX_ARRAY_CARDINALITY];

			if (info_array(nameVar, typeVarLet, cardinalityArray, dimSize)) {
				// get the index of array as a function parameter
				short idx = 0;
				while (idx < cardinalityArray
						&& current_tkn.tokenNum != TKN_RIGHTSQUARE) {
					evaluate_expr();
					if (error) {
						set_error("AMBasic: array index error.");
						break;
					}
					if (expr_result.type != TYPE_NUMBER) {
						set_error("AMBasic: array index must be a number");
						break;
					}
					if (expr_result.nval < 0
							|| expr_result.nval >= dimSize[idx]) {
						set_error("AMBasic: array index out of size");
						break;
					} else {
						arrayIdx[idx] = expr_result.nval;
						idx++;
					}

					// after a index value, if isn't a right square must be a comma
					if (current_tkn.tokenNum != TKN_RIGHTSQUARE) {
						if (current_tkn.tokenNum != TKN_COMMA) {
							set_error("AMBasic: array index expect a comma");
							break;
						} else if (current_tkn.tokenNum == TKN_COMMA) {
							set_current_tkn();
						}
					}
				}
				letArray = true;
			}
			// at the end expect a right square
			if (current_tkn.tokenNum != TKN_RIGHTSQUARE) {
				set_error("AMBasic: array index expect a right square.");
				break;
			}

			set_current_tkn();
		}

		if (current_tkn.tokenNum != TKN_EQ) {
			set_error("AMBasic:assign syntax error.");
			break;
		}
		set_current_tkn();
		evaluate_expr();
		if (error)
			break;

		if ((Variable_type) expr_result.type == typeVarLet) {
			DEBUG_OUT("Memorizzo la variabile "<<nameVar << endl);
			if (!letArray) {
				store_var(expr_result, nameVar);
			} else {
				if (typeVarLet == TYPE_NUMBER) {
					DEBUG_OUT("mem arr num" << endl);
					store_elem_arr(expr_result.nval, nameVar, arrayIdx);
				} else {
					DEBUG_OUT("mem arr str" << endl);
					store_elem_arr(expr_result.sval, nameVar, arrayIdx);
				}
			}
		} else {
			set_error("AMBasic: mismatch type assign.");
			break;
		}
		ifBlock = false;
		set_current_tkn();
		break;
	default:
		set_error("AMBasic: command unknown.");
		break;
	}
}

void AMBasic::exec_command_conditional() {
	switch (current_tkn.tokenNum) {
	case TKN_IF:
		set_current_tkn();
		// evaluate immediately the expression
		evaluate_expr();
		if (error)
			break;
		DEBUG_OUT( "expr_result dell'IF " << expr_result.nval << endl );
		// if the result is FALSE jump the line
		if (expr_result.nval == 0) {
			// found the ELSE if exist
			bool foundElse = false;
			while (!tknz->inError() && !tknz->eol() && !foundElse) {
				foundElse = (current_tkn.tokenNum == TKN_ELSE);
				set_current_tkn();
			}
			if (foundElse) {
				set_current_tkn();
				ifBlock = true; // now the pointer program is in a IF block
				exec_command();
			} else {
				tknz->goNextLine();
			}
			set_current_tkn();
		} else {
			// excecute THEN command
			if (current_tkn.tokenNum != TKN_THEN) {
				set_error("AMBasic: syntax error, IF without THEN.");
			} else {
				set_current_tkn();
				ifBlock = true; // now the pointer program is in a IF block
				exec_command();

			}
		}
		// the new set current token is executed by the last command afetr
		// the THEN or ELSE
		break;
	default:
		set_error("AMBasic: command unknown.");
		break;
	}
}

void AMBasic::set_current_tkn() {
	beginning_of_line = tknz->isBeginningLine();
	tknz->next();
	if (tknz->inError()) {
		set_error(tknz->getErrorMsg());
		DEBUG_OUT("set_current_tkn EORROR ["<<current_tkn.keyword<<"] ["<<current_tkn.tokenNum<<"] ["<<current_tkn.tokenType<<"]"<<endl);
		return;
	}
	current_tkn = tknz->getToken();
	DEBUG_OUT("set_current_tkn ["<<current_tkn.keyword<<"] ["<<current_tkn.tokenNum<<"] ["<<current_tkn.tokenType<<"]"<<endl);
	//char car;
	//cin >> car;
	return;
}

// *** ATTENTION ***
// set_current_tkn is executed from evaluete_expr() before the return,
// then after its use the token is already upteded and
// not need use set_current_tkn
void AMBasic::evaluate_expr(bool isParamFunc) {
	DEBUG_OUT("entro in evaluate_expr "<<(isParamFunc?"[YES FUNC]":"NO FUNC")<<endl);
	short prev_token = TKN_NOTKN;
	short prev_type_tkn = TYPE_NOTYPE;

	// the number of symbol and variable in the stack for this expression
	// evaluation; at the end of processing the number of symbol must be zero,
	// and the number of symbol one (the result).
	short num_var_in_stack = 0;
	short num_sym_in_stack = 0;

	// numer of parentesis open
	short num_paren_open = 0;

	// in caso di valutazione di parametro di funzione
	// questo flag avvisa che si � arrivati alla chiusura
	// della parentesi della funzione
	bool endOfFunction = false;
	while (!error && !tknz->finish() && !endOfFunction
			&& current_tkn.tokenNum != TKN_ENDOFLINE
			&& !(current_tkn.tokenNum == TKN_COMMA && isParamFunc)
			&& (current_tkn.tokenType == TYPE_OPERATOR
					|| current_tkn.tokenType == TYPE_UNARY_OPERATOR
					|| current_tkn.tokenType == TYPE_RELAT_OPERATOR
					|| current_tkn.tokenType == TYPE_NAME_VAR
					|| current_tkn.tokenType == TYPE_MATH_FUNCTION
					|| current_tkn.tokenType == TYPE_FILE_FUNCTION
					|| current_tkn.tokenType == TYPE_STRING_FUNCTION
					|| current_tkn.tokenNum == TKN_RIGHTPAREN
					|| current_tkn.tokenNum == TKN_LEFTPAREN)) {
		DEBUG_OUT("expr "<<current_tkn.keyword<<endl);
		Variable temp_var;
		// se � una parentesi aperta metto subito nello stack dei simboli
		if (current_tkn.tokenNum == TKN_LEFTPAREN) {
			expr_sym_stack.push_front(TKN_LEFTPAREN);
			num_sym_in_stack++;
			num_paren_open++;
		}
		// get the variable from memory or define it and then put it
		// in the stack
		else if (current_tkn.tokenType == TYPE_NAME_VAR) {
			DEBUG_OUT("expr NAME_VAR"<<endl);
			if (current_tkn.tokenNum == TKN_NUMBER_VARIABLE
					|| current_tkn.tokenNum == TKN_STRING_VARIABLE) {
				// if is an array ...
				if (tknz->isNextCharSquare()) {
					DEBUG_OUT("expr set var arr "<<current_tkn.keyword<<endl); DEBUG_OUT("expr set token num arr "<<current_tkn.tokenNum<<endl);
					string arrName = current_tkn.keyword;
					set_current_tkn();

					// get info about the array
					short card;
					short dimSize[MAX_ARRAY_CARDINALITY];
					short arrayIdx[MAX_ARRAY_CARDINALITY];
					Variable_type typeArr = (Variable_type) expr_result.type;

					if (info_array(arrName, typeArr, card, dimSize)) {
						DEBUG_OUT("expr info array ok "<<arrName<<endl);
						set_current_tkn();
						// get the index of array as a function parameter
						for (short idx = 0; idx < card; idx++) {
							DEBUG_OUT("expr evaluate index "<<endl);

							evaluate_expr(true);
							if (error) {
								set_error(
										"AMBasic: array index error evaluate");
								break;
							}

							if (expr_result.type != TYPE_NUMBER) {
								set_error(
										"AMBasic: array index must be a number");
								break;
							}
							if (expr_result.nval < 0
									|| expr_result.nval >= dimSize[idx]) {
								set_error("AMBasic: array index out of size");
								break;
							} DEBUG_OUT("expr arr "<<arrName<<" index " << expr_result.nval << endl);
							arrayIdx[idx] = expr_result.nval;
							if (current_tkn.tokenNum == TKN_COMMA) {
								set_current_tkn();
							}
						}
						if (error)
							break; DEBUG_OUT("expr read arr "<<arrName<<" at [" << arrayIdx[0] <<","<<arrayIdx[1]<<"]"<< endl);
						read_arr(&temp_var, arrName, typeArr, arrayIdx);
						expr_var_stack.push_front(temp_var);
					} else {
						set_error("AMBasic: array not defined");
						break;
					} DEBUG_OUT("expr set var arr done !"<<endl);
				} else // not an array
				{
					DEBUG_OUT("expr set var "<<current_tkn.keyword<<endl); DEBUG_OUT("expr set token num "<<current_tkn.tokenNum<<endl);
					read_var(&temp_var, current_tkn.keyword,
							(current_tkn.tokenNum == TKN_NUMBER_VARIABLE) ?
									TYPE_NUMBER : TYPE_STRING);
					expr_var_stack.push_front(temp_var);
					DEBUG_OUT("done expr set var "<<endl);
				}
			} else if (current_tkn.tokenNum == TKN_NUMBER_CONST
					|| current_tkn.tokenNum == TKN_STRING_CONST) {
				DEBUG_OUT("expr define const "<<current_tkn.keyword<<endl);
				define_const(&temp_var, current_tkn.keyword,
						(current_tkn.tokenNum == TKN_NUMBER_CONST) ?
								TYPE_NUMBER : TYPE_STRING);
				expr_var_stack.push_front(temp_var);
			} else {
				set_error("AMBasic: type variable not defined.");
			}
			num_var_in_stack++;
		}
		// se � una parentesi quadra chiusa esco dalla funzione
		// perch� � la fine di un indice di un array
		else if (current_tkn.tokenNum == TKN_RIGHTSQUARE) {
			DEBUG_OUT("expr end for right square"<<endl);
			endOfFunction = true;
		}
		// if the symbol is a close parenthesis exec operations in the
		// operands stack until found a open parenthesis
		else if (current_tkn.tokenNum == TKN_RIGHTPAREN) {
			DEBUG_OUT("expr RIGHT_PAR"<<endl);
			// se trovo una parentesi chiusa e
			// se il numero di parentesi aperte � zero
			// e se sto in una chiamata di valutazione di parametro di funzione
			// assumo che questa parentesi sia la chiusura della funzione
			if ((num_paren_open == 0) && isParamFunc) {
				DEBUG_OUT("expr end of param"<<endl);
				endOfFunction = true;
			} else {
				short operation = expr_sym_stack.front();
				expr_sym_stack.pop_front();
				num_sym_in_stack--;
				DEBUG_OUT("op -> "<<operation<<endl);

				do {
					if (is_unary(operation)) {
						first_op = expr_var_stack.front();
						expr_var_stack.pop_front();
						num_var_in_stack--;
						DEBUG_OUT("eval expr unary 1"<<endl);
						exec_unary_operation(operation);
					} else {
						second_op = expr_var_stack.front();
						expr_var_stack.pop_front();
						num_var_in_stack--;

						first_op = expr_var_stack.front();
						expr_var_stack.pop_front();
						num_var_in_stack--;
						DEBUG_OUT("eval expr binary 1"<<endl);
						exec_binary_operation(operation);
					}

					if (!error) {
						expr_var_stack.push_front(expr_result);
						num_var_in_stack++;
					} else
						break;

					operation = expr_sym_stack.front();
					expr_sym_stack.pop_front();
					num_sym_in_stack--;
				} while (operation != TKN_LEFTPAREN);
				num_paren_open--;
			}
		}
		// appena incontro un token di una funzione
		// la valuto e metto il risultato nello stack
		// delle variabili
		else if (current_tkn.tokenType == TYPE_MATH_FUNCTION
				|| current_tkn.tokenType == TYPE_FILE_FUNCTION
				|| current_tkn.tokenType == TYPE_STRING_FUNCTION) {
			DEBUG_OUT("expr FUNCTION"<<endl);
			// get the LEFT parenthesis
			short func = current_tkn.tokenNum;
			set_current_tkn();
			if (current_tkn.tokenNum != TKN_LEFTPAREN) {
				set_error("AMBasic: syntax error, left parenthesis missing.");
				break;
			}
			// salto la parentesi aperta della funzione
			set_current_tkn();
			eval_function(func);

			if (!error) {
				expr_var_stack.push_front(expr_result);
				num_var_in_stack++;
			}
		} else if (current_tkn.tokenType == TYPE_OPERATOR
				|| current_tkn.tokenType == TYPE_UNARY_OPERATOR
				|| current_tkn.tokenType == TYPE_RELAT_OPERATOR) {
			// if find a "+" or a "-" and the previous token is null, or
			// a operator, o a left parenthesis, change it in "+1" or "-1"
			if ((current_tkn.tokenNum == TKN_PLUS
					|| current_tkn.tokenNum == TKN_MINUS)
					&& (prev_token == TKN_LEFTPAREN || prev_token == TKN_NOTKN
							|| prev_type_tkn == TYPE_OPERATOR
							|| prev_type_tkn == TYPE_UNARY_OPERATOR
							|| prev_type_tkn == TYPE_RELAT_OPERATOR)) {
				define_const(&temp_var,
						(current_tkn.tokenNum == TKN_PLUS) ? "+1" : "-1",
						TYPE_NUMBER);
				expr_sym_stack.push_front(TKN_ASTR);
				num_sym_in_stack++;
				expr_var_stack.push_front(temp_var);
				num_var_in_stack++;
			} else {
				// if the simbol in the stack has higher priority
				// of the current one, exec operation in the stack and then
				// save the current operator
				//if( !expr_sym_stack.empty() && expr_sym_stack.front() > current_tkn.tokenNum )
				if (num_sym_in_stack > 0
						&& expr_sym_stack.front() > current_tkn.tokenNum) {
					short operation = expr_sym_stack.front();
					expr_sym_stack.pop_front();
					num_sym_in_stack--;
					DEBUG_OUT("op -> "<<operation<<endl);

					if (is_unary(operation)) {
						first_op = expr_var_stack.front();
						expr_var_stack.pop_front();
						num_var_in_stack--;
						DEBUG_OUT("eval expr unary 2"<<endl);
						exec_unary_operation(operation);
					} else {
						second_op = expr_var_stack.front();
						expr_var_stack.pop_front();
						num_var_in_stack--;

						first_op = expr_var_stack.front();
						expr_var_stack.pop_front();
						num_var_in_stack--;
						DEBUG_OUT("eval expr binary 2"<<endl);
						exec_binary_operation(operation);
					}

					if (!error) {
						expr_sym_stack.push_front(current_tkn.tokenNum);
						num_sym_in_stack++;
						expr_var_stack.push_front(expr_result);
						num_var_in_stack++;
					} else
						break;
				}
				// else save operators in the stack
				else {
					expr_sym_stack.push_front(current_tkn.tokenNum);
					num_sym_in_stack++;
				}
			}
		}
		prev_token = current_tkn.tokenNum;
		prev_type_tkn = current_tkn.tokenType;
		// se sono in fase di valutazione parametro non prendo il nuovo token
		if (!endOfFunction)
			set_current_tkn();
	} // end while

	// svuoto lo stack dei simboli
	// eseguento tutte le operazioni
	// fin quando non rester� una sola variabile nello
	// stack varibili, la quale sar� il risultato
	//while( (expr_sym_stack.size() != 0) && !error )
	while ((num_sym_in_stack > 0) && !error) {
		short operation = expr_sym_stack.front();
		expr_sym_stack.pop_front();
		num_sym_in_stack--;

		if (is_unary(operation)) {
			//if(expr_var_stack.size() != 0)
			if (num_var_in_stack > 0) {
				first_op = expr_var_stack.front();
				expr_var_stack.pop_front();
				num_var_in_stack--;
			} else {
				set_error("AMBasic: first op, stack empty.");
				break;
			} DEBUG_OUT("eval expr unary 3"<<endl);
			exec_unary_operation(operation);
		} else {
			if (num_var_in_stack != 0) {
				second_op = expr_var_stack.front();
				expr_var_stack.pop_front();
				num_var_in_stack--;
			} else {

				set_error("AMBasic: second op, stack empty.");
				break;
			}

			if (num_var_in_stack != 0) {
				first_op = expr_var_stack.front();
				expr_var_stack.pop_front();
				num_var_in_stack--;
			} else {
				set_error("AMBasic: first op, stack empty.");
				break;
			} DEBUG_OUT("eval expr binary 3"<<endl);
			exec_binary_operation(operation);
		}

		if (!error) {
			expr_var_stack.push_front(expr_result);
			num_var_in_stack++;
		}
	}

	if (error)
		return;

	if (num_var_in_stack == 1 && num_sym_in_stack == 0) {
		// Then last variable in the stack is the result
		expr_result = expr_var_stack.front();
		expr_var_stack.pop_front();
		DEBUG_OUT("expr esco con risultato "<<expr_result.nval<< " - "<<expr_result.sval << " di tipo " <<expr_result.type<<endl);
		return;
	} DEBUG_OUT("esco da evaluate_expr con errore" << endl);
	set_error("AMBasic: error in expression.");
	return;
}

void AMBasic::exec_binary_operation(short op) {
	DEBUG_OUT("operation: "<<op<<endl);
	// controllo che i due operandi siano dello stesso tipo
	if (first_op.type != second_op.type) {
		set_error("AMBasic: operation type mismatch.");
		return;
	}

	switch (op) {
	case TKN_MINUS:
		if (first_op.type == TYPE_STRING) {
			set_error("AMBasic: invalid operation with string.");
			break;
		}
		expr_result.nval = (first_op.nval - second_op.nval);
		expr_result.type = TYPE_NUMBER;
		break;
	case TKN_PLUS:
		if (first_op.type == TYPE_STRING) {
			expr_result.sval = (first_op.sval + second_op.sval);
			expr_result.type = TYPE_STRING;
		} else {
			expr_result.nval = (first_op.nval + second_op.nval);
			expr_result.type = TYPE_NUMBER;
		}
		break;
	case TKN_SLASH:
		if (first_op.type == TYPE_STRING) {
			set_error("AMBasic: invalid operation with string.");
			break;
		}
		if (second_op.nval == 0) {
			set_error("AMBasic: division by zero.");
			break;
		}
		expr_result.nval = (first_op.nval / second_op.nval);
		expr_result.type = TYPE_NUMBER;
		break;
	case TKN_ASTR:
		if (first_op.type == TYPE_STRING) {
			set_error("AMBasic: invalid operation with string.");
			break;
		}
		expr_result.nval = (first_op.nval * second_op.nval);
		expr_result.type = TYPE_NUMBER;
		break;
	case TKN_POWER:
		if (first_op.type == TYPE_STRING) {
			set_error("AMBasic: invalid operation with string.");
			break;
		}
		expr_result.nval = powf(first_op.nval, second_op.nval);
		expr_result.type = TYPE_NUMBER;
		break;
	case TKN_MOD:
		if (first_op.type == TYPE_STRING) {
			set_error("AMBasic: invalid operation with string.");
			break;
		}
		expr_result.nval = ((int) first_op.nval % (int) second_op.nval);
		expr_result.type = TYPE_NUMBER;
		break;
	case TKN_OR:
		if (first_op.type == TYPE_STRING) {
			set_error("AMBasic: invalid operation with string.");
			break;
		}
		expr_result.nval = (first_op.nval || second_op.nval);
		expr_result.type = TYPE_NUMBER;
		break;
	case TKN_AND:
		if (first_op.type == TYPE_STRING) {
			set_error("AMBasic: invalid operation with string.");
			break;
		}
		expr_result.nval = (first_op.nval && second_op.nval);
		expr_result.type = TYPE_NUMBER;
		break;
	case TKN_EQ:
		DEBUG_OUT("exec bin expr EQ"<<endl);
		expr_result.type = TYPE_NUMBER;
		if (first_op.type == TYPE_STRING) {
			expr_result.nval = (first_op.sval == second_op.sval);
		} else {
			expr_result.nval = (first_op.nval == second_op.nval);
		}
		break;
	case TKN_LT:
		expr_result.type = TYPE_NUMBER;
		if (first_op.type == TYPE_STRING) {
			expr_result.nval = (first_op.sval < second_op.sval);
		} else {
			expr_result.nval = (first_op.nval < second_op.nval);
		}
		break;
	case TKN_GT:
		expr_result.type = TYPE_NUMBER;
		if (first_op.type == TYPE_STRING) {
			expr_result.nval = (first_op.sval > second_op.sval);
		} else {
			expr_result.nval = (first_op.nval > second_op.nval);
		}
		break;
	case TKN_LTE:
		expr_result.type = TYPE_NUMBER;
		if (first_op.type == TYPE_STRING) {
			expr_result.nval = (first_op.sval <= second_op.sval);
		} else {
			expr_result.nval = (first_op.nval <= second_op.nval);
		}
		break;
	case TKN_GTE:
		expr_result.type = TYPE_NUMBER;
		if (first_op.type == TYPE_STRING) {
			expr_result.nval = (first_op.sval >= second_op.sval);
		} else {
			expr_result.nval = (first_op.nval >= second_op.nval);
		}
		break;
	case TKN_NOTEQ:
		DEBUG_OUT("TKN_NOTEQ"<<endl);
		expr_result.type = TYPE_NUMBER;
		if (first_op.type == TYPE_STRING) {
			expr_result.nval = (first_op.sval != second_op.sval);
		} else {
			expr_result.nval = (first_op.nval != second_op.nval);
		}
		break;
	default:
		set_error("AMBasic:unknown operation.");
		break;
	}
}

void AMBasic::exec_unary_operation(short op) {
	DEBUG_OUT("operation: "<<op<<endl);
	// operands must be of the same type
	if (first_op.type != second_op.type) {
		set_error("AMBasic: operation type mismatch.");
		return;
	}

	switch (op) {
	case TKN_NOT:
		if (first_op.type == TYPE_STRING) {
			set_error("AMBasic: invalid operation with string.");
			break;
		}
		expr_result.nval = !first_op.nval;
		expr_result.type = TYPE_NUMBER;
		break;
	default:
		set_error("AMBasic:unknown operation.");
		break;
	}
}

void AMBasic::eval_function(short func) {
	float opNum1, opNum2;
	string opStr1, opStr2;

	// in this function take the parameters of the function
	// the number of these parameters dependes on the function
	// each parameters must be separated by a comma
	switch (func) {
	case TKN_SQR:
		DEBUG_OUT("SQR" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: SQR invald argument, must be a number");
			break;
		}
		if (expr_result.nval < 0) {
			set_error(
					"AMBasic: SQR invald argument, must be greater or equal to zero");
			break;
		}
		expr_result.nval = sqrt(expr_result.nval);
		break;
	case TKN_SIN:
		DEBUG_OUT("SIN" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: SIN invald argument, must be a number");
			break;
		}
		expr_result.nval = sin(expr_result.nval);
		break;
	case TKN_COS:
		DEBUG_OUT("COS" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: COS invald argument, must be a number");
			break;
		}
		expr_result.nval = cos(expr_result.nval);
		break;
	case TKN_TAN:
		DEBUG_OUT("TAN" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: TAN invald argument, must be a number");
			break;
		}
		expr_result.nval = tan(expr_result.nval);
		break;
	case TKN_ATN:
		DEBUG_OUT("ATN" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: ATN invald argument, must be a number");
			break;
		}
		expr_result.nval = atan(expr_result.nval);
		break;
	case TKN_EXP:
		DEBUG_OUT("EXP" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: EXP first invald argument, must be a number");
			break;
		}
		opNum1 = expr_result.nval;
		// prendo la virgola
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: EXP missing comma");
		}
		// salto la virgola
		set_current_tkn();
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: EXP second invald argument, must be a number");
			break;
		}
		opNum2 = expr_result.nval;
		expr_result.nval = pow((double) opNum1, (double) opNum2);
		break;
	case TKN_LOG:
		DEBUG_OUT("LOG" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: LOG invald argument, must be a number");
			break;
		}
		if (expr_result.nval <= 0) {
			set_error("AMBasic: LOG invald argument, must be greater to zero");
			break;
		}
		expr_result.nval = log(expr_result.nval);
		break;
	case TKN_ABS:
		DEBUG_OUT("ABS" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: ABS invald argument, must be a number");
			break;
		}
		expr_result.nval = abs((long) expr_result.nval);
		break;
	case TKN_SGN:
		DEBUG_OUT("SGN" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: SGN invald argument, must be a number");
			break;
		}
		if (expr_result.nval > 0)
			expr_result.nval = 1;
		else if (expr_result.nval < 0)
			expr_result.nval = -1;
		else
			expr_result.nval = 0;
		break;
	case TKN_INT:
		DEBUG_OUT("INT" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: INT invald argument, must be a number");
			break;
		}
		expr_result.nval = round(expr_result.nval);
		break;
	case TKN_RND:
		DEBUG_OUT("RND" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: RND invald argument, must be a number");
			break;
		}
		if (expr_result.nval < 0) {
			set_error(
					"AMBasic: RND invald argument, must be greater or equal to zero");
			break;
		}
		/*
		 if( expr_result.nval > 0)
		 srand( (unsigned int)expr_result.nval );
		 else
		 srand(time(NULL));
		 */
		expr_result.nval = (float) (rand() % 101) / 100;
		DEBUG_OUT("random" << expr_result.nval<< endl);
		break;
	case TKN_LEN:
		DEBUG_OUT("LEN" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_STRING) {
			set_error("AMBasic: LEN invald argument, must be a string");
			break;
		}
		expr_result.type = TYPE_NUMBER;
		expr_result.nval = expr_result.sval.length();
		break;
	case TKN_VAL:
		DEBUG_OUT("VAL" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_STRING) {
			set_error("AMBasic: VAL invald argument, must be a string");
			break;
		} else {
			expr_result.type = TYPE_NUMBER;
			expr_result.nval = strtof(expr_result.sval.c_str(), NULL);
		}
		break;
	case TKN_ASC:
		DEBUG_OUT("ASC" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if ((expr_result.type != TYPE_STRING)
				&& (expr_result.sval.length() != 1)) {
			set_error("AMBasic: ASC invald argument, must be a char");
			break;
		} else {
			expr_result.type = TYPE_NUMBER;
			expr_result.nval = char_traits<char>::to_int_type(
					expr_result.sval[0]);
		}
		break;
	case TKN_LEFT:
		DEBUG_OUT("LEFT" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_STRING) {
			set_error("AMBasic: LEFT invald argument, must be a string");
			break;
		}
		opStr1 = expr_result.sval;
		// prendo la virgola
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: LEFT missing comma");
		}
		// salto la virgola
		set_current_tkn();
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: LEFT second invald argument, must be a number");
			break;
		}
		opNum1 = expr_result.nval;
		// il secondo argomento non deve essere negativo
		// ne maggiore della lunghezza della stringa
		if ((opNum1 > opStr1.length()) || (opNum1 < 0)) {
			set_error("AMBasic: LEFT second invald argument, wrong number");
			break;
		}
		expr_result.type = TYPE_STRING;
		expr_result.sval = opStr1.substr(0, opNum1);
		break;
	case TKN_RIGHT:
		DEBUG_OUT("RIGHT" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_STRING) {
			set_error("AMBasic: RIGHT invald argument, must be a string");
			break;
		}
		opStr1 = expr_result.sval;
		// prendo la virgola
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: RIGHT missing comma");
		}
		// salto la virgola
		set_current_tkn();
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error(
					"AMBasic: RIGHT second invald argument, must be a number");
			break;
		}
		opNum1 = expr_result.nval;
		// il secondo argomento non deve essere negativo
		// ne maggiore della lunghezza della stringa
		if ((opNum1 > opStr1.length()) || (opNum1 < 0)) {
			set_error("AMBasic: RIGHT second invald argument, wrong number");
			break;
		}
		expr_result.type = TYPE_STRING;
		expr_result.sval = opStr1.substr(opStr1.length() - opNum1, opNum1);
		break;
	case TKN_MID:
		DEBUG_OUT("MID" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_STRING) {
			set_error("AMBasic: MID invald argument, must be a string");
			break;
		}
		opStr1 = expr_result.sval;
		// prendo la virgola
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: MID missing 1s comma");
		}
		// salto la virgola
		set_current_tkn();
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: MID second invald argument, must be a number");
			break;
		}
		opNum1 = expr_result.nval;

		// prendo la seconda virgola
		if (current_tkn.tokenNum != TKN_COMMA) {
			set_error("AMBasic: MID missing 2sd comma");
		}
		// salto la virgola
		set_current_tkn();
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: MID second invald argument, must be a number");
			break;
		}
		opNum2 = expr_result.nval;

		// il secondo argomento non deve essere negativo
		// ne maggiore della lunghezza della stringa
		if ((opNum1 < 0) || (opNum2 < 0) || (opNum1 > opStr1.length() - 1)
				|| (opNum2 > opStr1.length())
				|| ((opNum1 + opNum2) > opStr1.length())) {
			set_error("AMBasic: RIGHT second invald argument, wrong number");
			break;
		}

		expr_result.type = TYPE_STRING;
		expr_result.sval = opStr1.substr(opNum1, opNum2);
		break;
	case TKN_STR:
		DEBUG_OUT("STR" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: STR invald argument, must be a number");
			break;
		} else {
			char buffer[50];
			if (sprintf(buffer, "%f", expr_result.nval) > 0) {
				expr_result.type = TYPE_STRING;
				expr_result.sval = string(buffer);
			} else
				set_error("AMBasic: STR invalid conversion");
		}
		break;
	case TKN_CHR:
		DEBUG_OUT("CHR" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if ((expr_result.type != TYPE_NUMBER)) {
			set_error("AMBasic: CHR invald argument, must be a number");
			break;
		} else {
			expr_result.type = TYPE_STRING;
			expr_result.sval = char_traits<char>::to_char_type(
					expr_result.nval);
		}
		break;
	case TKN_TAB:
		DEBUG_OUT("TAB" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if ((expr_result.type != TYPE_NUMBER)) {
			set_error("AMBasic: TAB invald argument, must be a number");
			break;
		} else {
			for (int i = 1; i <= (int) expr_result.nval; i++) {
				AbstractMachine::instance()->print_tab();
			}
			expr_result.type = TYPE_NULL;
		}
		break;
	case TKN_SPC:
		DEBUG_OUT("SPC" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if ((expr_result.type != TYPE_NUMBER)) {
			set_error("AMBasic: SPC invald argument, must be a number");
			break;
		} else {
			string spc;
			spc.append((int) expr_result.nval, ' ');
			AbstractMachine::instance()->print_alnum(spc);
			expr_result.type = TYPE_NULL;
		}
		break;
	case TKN_EOF:
		DEBUG_OUT("EOF" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_NUMBER) {
			set_error("AMBasic: EOF invald argument, must be a number");
			break;
		}
		file_id_used((int) expr_result.nval);
		// If the end of file is encountered, return 1. Otherwise, return 0.
		if (!inError())
			expr_result.nval = (
					AbstractMachine::instance()->eof(
							mem_file_id[(int) expr_result.nval]->id_physical)
							== 0 ? 1 : 0);
		break;
	case TKN_FLDLEN:
		DEBUG_OUT("FLDLEN" << endl);
		evaluate_expr(true);
		if (error)
			break;
		if (expr_result.type != TYPE_STRING) {
			set_error(
					"AMBasic: FLDLEN invald argument, must be a constant string");
			break;
		} else {
			string nameField = expr_result.sval;

			// check if the field 'nameField' exist in vector of fields
			map<string, vector<Field_element> >::iterator it = fields.find(
					nameField);

			// if doesn't exist, exit with error
			if (it == fields.end()) {
				set_error("AMBasic: FLDLEN, field name undeclared");
				break;
			}

			vector<Field_element> field = fields[nameField];

			float fieldlen = 0;
			// for each variable of field, write in file its block memory
			for (vector<Field_element>::iterator itField = field.begin();
					itField != field.end(); itField++) {
				fieldlen += itField->len;
			}
			expr_result.nval = fieldlen;
			expr_result.type = TYPE_NUMBER;
		}

		break;
	}
	return;
}
// utility private methods ****************************************************

// SIMPLE VARIABLE METHODS ****************************************************

bool AMBasic::define_const(Variable *var, string val, Variable_type type) {
	var->type = type;

	if (type == TYPE_STRING) {
		var->sval = val;
	} else if (type == TYPE_NUMBER) {
		var->nval = (float) atof(val.c_str());
	}
	return true;
}

bool AMBasic::read_var(Variable *dest, string name, Variable_type type_var) {
	name = scope_var + name;
	DEBUG_OUT("read_var name:"<<name<<" "<<type_var<<endl);
	dest->type = type_var;
	if (type_var == TYPE_NUMBER) {
		// control if exist in memory of variables the key 'name'
		map<string, float>::iterator it = mem_number.find(name);
		if (it == mem_number.end()) {
			store_var(0, name);
			dest->nval = 0;
		} else {
			dest->nval = mem_number[name];
		}
	}
	if (type_var == TYPE_STRING) {
		map<string, string>::iterator it = mem_string.find(name);
		if (it == mem_string.end()) {
			store_var("", name);
			dest->sval = string("");
		} else {
			dest->sval = mem_string[name];
		}
	}
	return true;
}

bool AMBasic::store_var(Variable var, string name) {
	name = scope_var + name;
	DEBUG_OUT("store_var name:"<<name<<endl);
	if (var.type == TYPE_STRING) {
		DEBUG_OUT("store_var val str:"<<var.sval<<endl);
		mem_string[name] = var.sval;
		return true;
	} else if (var.type == TYPE_NUMBER) {
		DEBUG_OUT("store_var val num:"<<var.nval<<endl);
		mem_number[name] = var.nval;
		return true;
	}
	return false;
}

bool AMBasic::store_var(float val, string name) {
	name = scope_var + name;
	DEBUG_OUT("store var number"<<endl);
	mem_number[name] = val;
	return true;
}

bool AMBasic::store_var(string val, string name) {
	name = scope_var + name;
	DEBUG_OUT("store var string"<<endl);
	mem_string[name] = val;
	return true;
}

bool AMBasic::is_stored(string name, Variable_type type) {
	name = scope_var + name;
	if (type == TYPE_NUMBER) {
		map<string, float>::iterator it = mem_number.find(name);
		return (it != mem_number.end());
	}

	if (type == TYPE_STRING) {
		map<string, string>::iterator it = mem_string.find(name);
		return (it != mem_string.end());
	}

	return true;
}

// ARRAY METHOD ********************************************

bool AMBasic::define_array(string name, Variable_type type, short cardinality,
		short dim_size[]) {
	int dimension =
			(cardinality == 1) ? dim_size[0] : (dim_size[0] * dim_size[1]);
	string nameArr = (type == TYPE_STRING) ? name + "_$" : name;

	DEBUG_OUT("define array for "<<dimension<<endl);

	Array defArr;
	defArr.cardinality = cardinality;
	defArr.dim_first = dim_size[0];
	defArr.dim_second = dim_size[1];
	info_arr[nameArr] = defArr;

	if (type == TYPE_NUMBER) {
		vector<float> arr(dimension);
		mem_arr_number[nameArr] = arr;
	} else if (type == TYPE_STRING) {
		vector<string> arr(dimension);
		mem_arr_string[nameArr] = arr;
	} else {
		return false;
	}

	return true;
}

bool AMBasic::info_array(string name, Variable_type type, short &cardinality,
		short dim_size[]) {
	string nameArr = (type == TYPE_STRING) ? name + "_$" : name;

	// found the array
	map<string, Array>::iterator it = info_arr.find(nameArr);
	if (it != info_arr.end()) {
		cardinality = info_arr[nameArr].cardinality;
		dim_size[0] = info_arr[nameArr].dim_first;
		dim_size[1] = info_arr[nameArr].dim_second;
		DEBUG_OUT("info arr of dimension ["<< dim_size[0] <<","<< dim_size[1] << "] cardinality " <<cardinality<<endl);
	} else
		return false;

	return true;
}

bool AMBasic::read_arr(Variable *dest, string name, Variable_type type_var,
		short indices[]) {
	string nameArr = (type_var == TYPE_STRING) ? name + "_$" : name;
	short cardinality;
	short dim_size[MAX_ARRAY_CARDINALITY];

	if (info_array(name, type_var, cardinality, dim_size)) {
		int idxMemArray =
				(cardinality == 1) ?
						indices[0] : ((dim_size[0] * indices[0]) + indices[1]);
		DEBUG_OUT("read arr at "<< indices[0] <<","<< indices[1] << " in memory " <<idxMemArray<<endl);
		dest->type = type_var;
		if (type_var == TYPE_STRING) {
			dest->sval = mem_arr_string[nameArr][idxMemArray];
		} else {
			dest->nval = mem_arr_number[nameArr][idxMemArray];
		}
	} else {
		return false;
	}
	return true;
}

bool AMBasic::store_elem_arr(float val, string name, short indices[]) {
	string nameArr = name;
	short cardinality;
	short dim_size[MAX_ARRAY_CARDINALITY];

	if (info_array(name, TYPE_NUMBER, cardinality, dim_size)) {
		int idxMemArray =
				(cardinality == 1) ?
						indices[0] :
						((dim_size[0] * (indices[0])) + indices[1]);
		DEBUG_OUT("store arr num at "<< indices[0] <<","<< indices[1] << " in memory " <<idxMemArray<<endl);
		mem_arr_number[nameArr][idxMemArray] = val;
	} else {
		return false;
	}
	return true;
}

bool AMBasic::store_elem_arr(string val, string name, short indices[]) {
	string nameArr = name + "_$";
	;
	short cardinality;
	short dim_size[MAX_ARRAY_CARDINALITY];

	if (info_array(name, TYPE_STRING, cardinality, dim_size)) {
		int idxMemArray =
				(cardinality == 1) ?
						indices[0] :
						((dim_size[0] * (indices[0])) + indices[1]);
		DEBUG_OUT("store arr str "<< indices[0] <<","<< indices[1] << " in memory " <<idxMemArray<<endl);
		mem_arr_string[nameArr][idxMemArray] = val;
	} else {
		return false;
	}
	return true;
}

// END ARRAY METHOD ********************************************

// START FILES METHOD ******************************************

void AMBasic::file_id_used(int id) {
	// control if the id is used
	if (mem_file_id[id] == NULL) {
		set_error("AMBasic: id is not used");
		return;
	}
	return;
}

void AMBasic::new_id_file(int id, string nameFile, string mode,
		File_type fileType) {
	int id_physical;
	bool read = false, write = false, append = false;

	// control the id range
	if (id > MAX_FILES || id < 0) {
		set_error("AMBasic: id file out of range");
		return;
	}

	// control if the id is already used
	if (mem_file_id[id] != NULL) {
		set_error("AMBasic: id is already used");
		return;
	}

	// check the mode
	read = ((mode.find("r") != string::npos));
	write = ((mode.find("w") != string::npos));
	append = ((mode.find("a") != string::npos));

	// open the phisical file on the AMachine
	id_physical = AbstractMachine::instance()->open_file(nameFile, read, write,
			append);

	if (id_physical < 0) {
		set_error("AMBasic: error opening file");
		return;
	}

	mem_file_id[id] = new (File_id);

	mem_file_id[id]->type = fileType;
	mem_file_id[id]->id_physical = id_physical;

	return;
}

void AMBasic::free_id_file(int id) {
	file_id_used(id);
	if (inError())
		return;

	if (AbstractMachine::instance()->close_file(mem_file_id[id]->id_physical)
			< 0) {
		set_error("AMBasic: error closing file");
		return;
	}

	delete mem_file_id[id];
	mem_file_id[id] = NULL;

	return;
}

void AMBasic::write_line_txt(string bufStr, int id) {
	char buff[BUFFER_IO];

	file_id_used(id);
	if (inError())
		return;

	memset(buff, '\0', BUFFER_IO);
	if (bufStr.size() > BUFFER_IO - 2) {
		set_error("AMBasic: line to write in file too long");
		return;
	}

	strncpy(buff, bufStr.c_str(), sizeof(buff));
	buff[bufStr.size()] = '\n';
	buff[bufStr.size() + 1] = '\0';

	if (AbstractMachine::instance()->write_buff(buff,
			mem_file_id[id]->id_physical) < 0) {
		set_error("AMBasic: error while write line in file");
		return;
	}
	return;
}

void AMBasic::read_line_txt(string &bufStr, int id) {
	char buff[BUFFER_IO], *pos;
	DEBUG_OUT("read_line_txt start" << endl);

	file_id_used(id);
	if (inError())
		return;

	memset(buff, '\0', BUFFER_IO);
	if (AbstractMachine::instance()->read_buff(buff, BUFFER_IO - 1,
			mem_file_id[id]->id_physical) < 0) {
		set_error("AMBasic: error while read line in file");
		return;
	}
	DEBUG_OUT("read_line_txt return from read_buff" << endl);
	//if (buff != NULL) {
	if (strlen(buff) != 0) {
		DEBUG_OUT("read_line_txt buff 0" << buff << endl);
		pos = strrchr(buff, '\n');
		DEBUG_OUT("read_line_txt buff 0.5" << buff << endl);
		if (pos != NULL) {
			buff[pos - buff] = '\0';
			DEBUG_OUT("read_line_txt buff 1" << buff << endl);
		}
		bufStr.assign(buff);
		DEBUG_OUT("read_line_txt buffStr 2" << bufStr << endl);
	}

	return;
}

void AMBasic::write_char(string bufStr, int id) {
	char buff[2];

	file_id_used(id);
	if (inError())
		return;

	strncpy(buff, bufStr.c_str(), sizeof(buff));
	buff[1] = '\0';

	if (AbstractMachine::instance()->write_buff(buff,
			mem_file_id[id]->id_physical) < 0) {
		set_error("AMBasic: error while write char in file");
		return;
	}
	return;
}

void AMBasic::read_char(string &bufStr, int id) {
	char buff[2];

	file_id_used(id);
	if (inError())
		return;

	if (AbstractMachine::instance()->read_buff(buff, 1,
			mem_file_id[id]->id_physical) < 0) {
		set_error("AMBasic: error while read char in file");
		return;
	}
	buff[1] = '\0';

	bufStr.assign(buff);

	return;
}

void AMBasic::write_block(const unsigned char *buffer, int len, int id) {
	file_id_used(id);
	if (inError())
		return;

	if (AbstractMachine::instance()->write_block(buffer, len,
			mem_file_id[id]->id_physical) < 0) {
		set_error("AMBasic: error while write block in file");
		return;
	}
	return;

}

void AMBasic::read_block(unsigned char *buffer, int len, int id) {
	file_id_used(id);
	if (inError())
		return;

	if (AbstractMachine::instance()->read_block(buffer, len,
			mem_file_id[id]->id_physical) < 0) {
		set_error("AMBasic: error while read block in file");
		return;
	}

	return;
}

void AMBasic::seek_file(long int pos, int id) {
	file_id_used(id);
	if (inError())
		return;

	if (AbstractMachine::instance()->seek(pos, mem_file_id[id]->id_physical)
			< 0) {
		set_error("AMBasic: error while seek in file");
		return;
	}

	return;
}

// END FILES METHOD ******************************************

string AMBasic::convert_to_str(float num) {
	ostringstream out;

	out << num;

	return out.str();
}

void AMBasic::step_var(Variable *var, int step) {
	var->nval += step;
	return;
}

bool AMBasic::is_unary(short op) {
	if (op == TKN_NOT)
		return true;
	return false;
}

void AMBasic::initPrompt() {
	AbstractMachine::instance()->print_alnum(
			"\e[22;36;44m\e[2J\e[H\e[=3h\n       \e[1;31m\\\e[1;33m\\\e[1;32m\\\e[1;36m\\\e[22;36m  AMBasic V1.0a\n");
}
