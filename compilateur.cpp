#include <string>
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <vector>
#include <set>
#include <map>
#include <FlexLexer.h>
#include "tokeniser.h"
#include <cctype>
#include <cstring>
#include <regex>
#include <cstdint>


using namespace std;

map<string, string> StringLiterals;
vector<string> DataStrings;
unsigned long long TagNumber = 0;
TOKEN current;
FlexLexer* lexer = new yyFlexLexer;

enum OPREL {EQU, DIFF, INF, SUP, INFE, SUPE, WTFR};
enum OPADD {ADD, SUB, OR, WTFA};
enum OPMUL {MUL, DIV, MOD, AND ,WTFM};
enum TYPES {INTEGER, BOOLEAN, CHAR, DOUBLE, STRING};

TOKEN lexer_advance() {
    return (TOKEN)lexer->yylex();
}

map<string, enum TYPES> DeclaredVariables;

bool IsDeclared(const char *id){
	return DeclaredVariables.find(id)!=DeclaredVariables.end();
}

void Error(string s){
	cerr << "Ligne n°"<<lexer->lineno()<<", lu : '"<<lexer->YYText()<<"'("<<current<<"), mais ";
	cerr<< s << endl;
	exit(-1);
}

enum TYPES Expression(void);
void Statement(void);
void StatementPart(void);

enum TYPES Identifier(void) {
    string variable = lexer->YYText();

    if (!IsDeclared(variable.c_str())) {
        cerr << "Erreur : Variable '" << variable << "' non déclarée" << endl;
        exit(-1);
    }

    cout << "#-- IDENTIFIER CALLED for " << variable << "\n";
    cout << "\tmovq " << variable << "(%rip), %rax\t# Charger "
         << variable << " dans %rax" << endl;
    cout << "\tpush %rax" << endl;

    current = (TOKEN)lexer->yylex();
    return DeclaredVariables[variable];
}

enum TYPES Number(void) {
    string raw = lexer->YYText();
    cerr << "[DEBUG] Number brut    : '" << raw << "'\n";

    string num;
    for (unsigned char c : raw) {
        if (std::isdigit(c) || c == '.') {
            num.push_back(c);
        }
    }
    cerr << "[DEBUG] Number filtré : '" << num << "'\n";

    int dotCount = std::count(num.begin(), num.end(), '.');
    bool isDouble = (dotCount == 1);

    if (isDouble) {
        double d = atof(num.c_str());

        cout << "\tsubq $8, %rsp\t# allocate 8 bytes for DOUBLE\n";
        uint64_t bits;
        static_assert(sizeof(bits) == sizeof(d), "taille mismatch");
        std::memcpy(&bits, &d, sizeof(d));
        cout << "\tmovq $" << bits << ", (%rsp)\t# push double " << d << "\n";

        current = lexer_advance();
        return DOUBLE;
    }
	else {
        int value = atoi(num.c_str());
        cout << "\tpush $" << value << "\t# push INTEGER\n";
        current = lexer_advance();
        return INTEGER;
    }
}

enum TYPES CharConst(void){
	cout<<"\tmovq $0, %rax"<<endl;
	cout<<"\tmovb $"<<lexer->YYText()<<",%al"<<endl;
	cout<<"\tpush %rax\t# push a 64-bit version of "<<lexer->YYText()<<endl;
	current=(TOKEN) lexer->yylex();
	return CHAR;
}

enum TYPES Factor(void) {
    enum TYPES type;
    switch (current) {
        case RPARENT: {
            current = lexer_advance();
            type = Expression();

            if (current != LPARENT) {
                Error("')' était attendu");
            }

            current = lexer_advance();
            return type;
        }

        case NUMBER:

            return Number();

        case ID:

            return Identifier();

        case CHARCONST:

            return CharConst();

        case STRINGCONST: {
            string raw = lexer->YYText();
            string clean = raw.substr(1, raw.size() - 2);
            string label;

            if (StringLiterals.count(clean)) {
                label = StringLiterals[clean];
            }
			else {
                label = "StringConst" + to_string(TagNumber++);
                StringLiterals[clean] = label;
                DataStrings.push_back(label + ": .string \"" + clean + "\"");
            }

            cout << "\tmovq $" << label << ", %rax\t# Adresse de la chaîne\n";
            cout << "\tpush %rax\n";

            current = lexer_advance();
            return STRING;
        }

        case NOT: {
            current = lexer_advance();
            type = Factor();

            if (type != BOOLEAN) {
                Error("opérateur '!' appliqué à un non-boolean");
            }

            cout << "\tpop %rax\t\t# pop valeur booléenne\n";
            cout << "\tcmpq $0, %rax\t# compare à FALSE (0)\n";
            cout << "\tsete %al\t# al = 1 si égal (i.e. !FALSE -> TRUE)\n";
            cout << "\tmovzbq %al, %rax\t# zero-extend al into rax\n";
            cout << "\tpush %rax\t\t# push résultat de !\n";
            return BOOLEAN;
        }

        default:
            Error("'(', nombre, identifiant, caractère, chaîne ou '!' attendu.");
    }
    return INTEGER;
}

OPMUL MultiplicativeOperator(void){
	OPMUL opmul;
	if(strcmp(lexer->YYText(),"*")==0)
		opmul=MUL;
	else if(strcmp(lexer->YYText(),"/")==0)
		opmul=DIV;
	else if(strcmp(lexer->YYText(),"%")==0)
		opmul=MOD;
	else if(strcmp(lexer->YYText(),"&&")==0)
		opmul=AND;
	else opmul=WTFM;
	current=(TOKEN) lexer->yylex();
	return opmul;
}

enum TYPES Term(void){
	TYPES type1, type2;
	OPMUL mulop;
	type1=Factor();
	while(current==MULOP){
		mulop=MultiplicativeOperator();
		type2=Factor();
		if(type2!=type1)
			Error("types incompatibles dans l'expression");
		switch(mulop){
			case AND:
				if(type2!=BOOLEAN)
					Error("type non booléen pour l'opérateur AND");
				cout << "\tpop %rbx"<<endl;
				cout << "\tpop %rax"<<endl;
				cout << "\tmulq	%rbx"<<endl;
				cout << "\tpush %rax\t# AND"<<endl;
				break;
			case MUL:
				if(type2!=INTEGER&&type2!=DOUBLE)
					Error("type non numérique pour la multiplication");
				if(type2==INTEGER){
					cout << "\tpop %rbx"<<endl;
					cout << "\tpop %rax"<<endl;
					cout << "\tmulq	%rbx"<<endl;
					cout << "\tpush %rax\t# MUL"<<endl;
				}
				else{
					cout<<"\tfldl	8(%rsp)\t"<<endl;
					cout<<"\tfldl	(%rsp)\t# first operand -> %st(0) ; second operand -> %st(1)"<<endl;
					cout<<"\tfmulp	%st(0),%st(1)\t# %st(0) <- op1 + op2 ; %st(1)=null"<<endl;
					cout<<"\tfstpl 8(%rsp)"<<endl;
					cout<<"\taddq	$8, %rsp\t# result on stack's top"<<endl;
				}
				break;
			case DIV:
				if(type2!=INTEGER&&type2!=DOUBLE)
					Error("type non numérique pour la division");
				if(type2==INTEGER){
					cout << "\tpop %rbx"<<endl;
					cout << "\tpop %rax"<<endl;
					cout << "\tmovq $0, %rdx"<<endl;
					cout << "\tdiv %rbx"<<endl;
					cout << "\tpush %rax\t# DIV"<<endl;
				}
				else{
					cout<<"\tfldl	(%rsp)\t"<<endl;
					cout<<"\tfldl	8(%rsp)\t# first operand -> %st(0) ; second operand -> %st(1)"<<endl;
					cout<<"\tfdivp	%st(0),%st(1)\t# %st(0) <- op1 + op2 ; %st(1)=null"<<endl;
					cout<<"\tfstpl 8(%rsp)"<<endl;
					cout<<"\taddq	$8, %rsp\t# result on stack's top"<<endl;
				}
				break;
			case MOD:
				if(type2!=INTEGER)
					Error("type non entier pour le modulo");
				cout << "\tmovq $0, %rdx"<<endl;
				cout << "\tdiv %rbx"<<endl;
				cout << "\tpush %rdx\t# MOD"<<endl;
				break;
			default:
				Error("opérateur multiplicatif attendu");
		}
	}
	return type1;
}

OPADD AdditiveOperator(void){
	OPADD opadd;
	if(strcmp(lexer->YYText(),"+")==0)
		opadd=ADD;
	else if(strcmp(lexer->YYText(),"-")==0)
		opadd=SUB;
	else if(strcmp(lexer->YYText(),"||")==0)
		opadd=OR;
	else opadd=WTFA;
	current=(TOKEN) lexer->yylex();
	return opadd;
}

enum TYPES SimpleExpression(void) {
    enum TYPES type1, type2;
    OPADD adop;
    type1 = Term();

    while (current == ADDOP) {
        adop = AdditiveOperator();
        type2 = Term();
        if (type2 != type1)
            Error("types incompatibles dans l'expression");

        switch (adop) {
            case OR:
                if (type2 != BOOLEAN)
                    Error("opérande non booléenne pour l'opérateur OR");
                cout << "\tpop %rcx\n";
                cout << "\tpop %rax\n";
                cout << "\torq\t%rcx, %rax\t# OR\n";
                cout << "\tpush %rax\n";
                break;

            case ADD:
                if (type2 != INTEGER && type2 != DOUBLE)
                    Error("opérande non numérique pour l'addition");
                if (type2 == INTEGER) {
                    cout << "\tpop %rcx\n";
                    cout << "\tpop %rax\n";
                    cout << "\taddq\t%rcx, %rax\t# ADD\n";
                    cout << "\tpush %rax\n";
                } else {
                    cout << "\tfldl\t8(%rsp)\n";
                    cout << "\tfldl\t(%rsp)\t# first operand -> st(0); second -> st(1)\n";
                    cout << "\tfaddp\t%st(0), %st(1)\t# st(0) += st(1)\n";
                    cout << "\tfstpl\t8(%rsp)\n";
                    cout << "\taddq\t$8, %rsp\t# clean stack\n";
                }
                break;

            case SUB:
                if (type2 != INTEGER && type2 != DOUBLE)
                    Error("opérande non numérique pour la soustraction");
                if (type2 == INTEGER) {
                    cout << "\tpop %rcx\n";
                    cout << "\tpop %rax\n";
                    cout << "\tsubq\t%rcx, %rax\t# SUB\n";
                    cout << "\tpush %rax\n";
                } else {
                    cout << "\tfldl\t(%rsp)\n";
                    cout << "\tfldl\t8(%rsp)\t# first operand -> st(0); second -> st(1)\n";
                    cout << "\tfsubp\t%st(0), %st(1)\t# st(0) = st(1) - st(0)\n";
                    cout << "\tfstpl\t8(%rsp)\n";
                    cout << "\taddq\t$8, %rsp\t# clean stack\n";
                }
                break;

            default:
                Error("opérateur additif inconnu");
        }
    }
    return type1;
}

enum TYPES Type(void){
	if(current!=KEYWORD)
		Error("type attendu");
	if(strcmp(lexer->YYText(),"BOOLEAN")==0){
		current=(TOKEN) lexer->yylex();
		return BOOLEAN;
	}
	else if(strcmp(lexer->YYText(),"INTEGER")==0){
		current=(TOKEN) lexer->yylex();
		return INTEGER;
	}
	else if(strcmp(lexer->YYText(),"DOUBLE")==0){
		current=(TOKEN) lexer->yylex();
		return DOUBLE;
	}
	else if(strcmp(lexer->YYText(),"CHAR")==0){
		current=(TOKEN) lexer->yylex();
		return CHAR;
	}
	else {
		Error("type inconnu");
		return INTEGER;
	}	
}

void VarDeclaration(void){
	set<string> idents;
	enum TYPES type;
	if(current!=ID)
		Error("Un identificater était attendu");
	idents.insert(lexer->YYText());
	current=(TOKEN) lexer->yylex();
	while(current==COMMA){
		current=(TOKEN) lexer->yylex();
		if(current!=ID)
			Error("Un identificateur était attendu");
		idents.insert(lexer->YYText());
		current=(TOKEN) lexer->yylex();
	}
	if(current!=COLON)
		Error("caractère ':' attendu");
	current=(TOKEN) lexer->yylex();
	type=Type();
	for (set<string>::iterator it=idents.begin(); it!=idents.end(); ++it){
	    switch(type){
			case BOOLEAN:
			case INTEGER:
				cout << *it << ":\t.quad 0"<<endl;
				break;
			case DOUBLE:
				cout << *it << ":\t.double 0.0"<<endl;
				break;
			case CHAR:
				cout << *it << ":\t.byte 0"<<endl;
				break;
			default:
				Error("type inconnu.");
		};
		DeclaredVariables[*it]=type;
	}
}

void VarDeclarationPart(void){
	current=(TOKEN) lexer->yylex();
	VarDeclaration();
	while(current==SEMICOLON){
		current=(TOKEN) lexer->yylex();
		VarDeclaration();
	}
	if(current!=DOT)
		Error("'.' attendu");
	current=(TOKEN) lexer->yylex();
}

OPREL RelationalOperator(void){
	OPREL oprel;
	if(strcmp(lexer->YYText(),"==")==0)
		oprel=EQU;
	else if(strcmp(lexer->YYText(),"!=")==0)
		oprel=DIFF;
	else if(strcmp(lexer->YYText(),"<")==0)
		oprel=INF;
	else if(strcmp(lexer->YYText(),">")==0)
		oprel=SUP;
	else if(strcmp(lexer->YYText(),"<=")==0)
		oprel=INFE;
	else if(strcmp(lexer->YYText(),">=")==0)
		oprel=SUPE;
	else oprel=WTFR;
	current=(TOKEN) lexer->yylex();
	return oprel;
}

enum TYPES Expression(void){
	enum TYPES type1, type2;
	unsigned long long tag;
	OPREL oprel;
	type1=SimpleExpression();
	if(current==RELOP){
		tag=++TagNumber;
		oprel=RelationalOperator();
		type2=SimpleExpression();
		if(type2!=type1)
			Error("types incompatibles pour la comparaison");
		if(type1!=DOUBLE){
			cout << "\tpop %rax"<<endl;
			cout << "\tpop %rbx"<<endl;
			cout << "\tcmpq %rax, %rbx"<<endl;
		}
		else{
			cout<<"\tfldl	(%rsp)\t"<<endl;
			cout<<"\tfldl	8(%rsp)\t# first operand -> %st(0) ; second operand -> %st(1)"<<endl;
			cout<<"\t addq $16, %rsp\t# 2x pop nothing"<<endl;
			cout<<"\tfcomip %st(1)\t\t# compare op1 and op2 -> %RFLAGS and pop"<<endl;
			cout<<"\tfaddp %st(1)\t# pop nothing"<<endl;
		}
		switch(oprel){
			case EQU:
				cout << "\tje Vrai"<<tag<<"\t# If equal"<<endl;
				break;
			case DIFF:
				cout << "\tjne Vrai"<<tag<<"\t# If different"<<endl;
				break;
			case SUPE:
				cout << "\tjae Vrai"<<tag<<"\t# If above or equal"<<endl;
				break;
			case INFE:
				cout << "\tjbe Vrai"<<tag<<"\t# If below or equal"<<endl;
				break;
			case INF:
				cout << "\tjb Vrai"<<tag<<"\t# If below"<<endl;
				break;
			case SUP:
				cout << "\tja Vrai"<<tag<<"\t# If above"<<endl;
				break;
			default:
				Error("Opérateur de comparaison inconnu");
		}
		cout << "\tpush $0\t\t# False"<<endl;
		cout << "\tjmp Suite"<<tag<<endl;
		cout << "Vrai"<<tag<<":\tpush $0xFFFFFFFFFFFFFFFF\t\t# True"<<endl;
		cout << "Suite"<<tag<<":"<<endl;
		return BOOLEAN;
	}
	return type1;
}

enum TYPES AssignementStatement(void) {
    enum TYPES type1, type2;
    string variable;

    if (current != ID)
        Error("Identificateur attendu");

    variable = lexer->YYText();

    if (!IsDeclared(variable.c_str()))
        Error("Variable '" + variable + "' non déclarée");

    type1 = DeclaredVariables[variable];

    current = lexer_advance();

    if (current != ASSIGN) {
        Error("caractères ':=' attendus");
    }

    current = lexer_advance();

    type2 = Expression();

    if (type2 != type1) {
        cerr << "Type variable " << type1 << endl;
        cerr << "Type Expression " << type2 << endl;
        Error("types incompatibles dans l'affectation");
    }

	if (type1 == CHAR) {
		cout << "\tpop %rax                   # récupérer le résultat\n";
		cout << "\tmovb %al, " << variable << "(%rip)   # store CHAR\n";
	} else {
		cout << "\tpop %rax                   # récupérer le résultat\n";
		cout << "\tmovq %rax, " << variable << "(%rip)   # store INTEGER/DOUBLE\n";
	}

    return type1;
}

void DisplayStatement(void) {
    enum TYPES type;
    unsigned long long tag = ++TagNumber;

	current = lexer_advance();
    if (current == STRINGCONST) {
        string raw = lexer->YYText();
        string clean = raw.substr(1, raw.length() - 2);
        string label;

        if (StringLiterals.count(clean)) {
            label = StringLiterals[clean];
        } else {
            label = "StringConst" + to_string(TagNumber++);
            StringLiterals[clean] = label;
            DataStrings.push_back(label + ": .string \"" + clean + "\"");
        }

        cout << "\tmovq $" << label << ", %rdi\n";
        cout << "\tcall puts@PLT\n";

        current = lexer_advance();
        return;
    }

    type = Expression();

    switch (type) {
    case INTEGER:
        cout << "\tpop %rax\t# Get value for display\n";
        cout << "\tmov %rax, %rsi\t# Move value into %rsi\n";
        cout << "\tlea FormatString1(%rip), %rdi\t# \"%llu\\n\"\n";
        cout << "\tmovl $0, %eax\n";
        cout << "\tcall printf@PLT\n";
        break;

    case BOOLEAN:
        cout << "\tpop %rdx\t# Zero : False, non-zero : true\n";
        cout << "\tcmpq $0, %rdx\n";
        cout << "\tje False" << tag << "\n";
        cout << "\tmovq $TrueString, %rdi\n";
        cout << "\tjmp Next" << tag << "\n";
        cout << "False" << tag << ":\n";
        cout << "\tmovq $FalseString, %rdi\n";
        cout << "Next" << tag << ":\n";
        cout << "\tcall puts@PLT\n";
        break;

    case DOUBLE:
        cout << "\tmovsd (%rsp), %xmm0\t# stack -> %xmm0\n";
        cout << "\taddq $8, %rsp\t# clean stack\n";
        cout << "\tleaq FormatString2(%rip), %rdi\n";
        cout << "\tmovl $1, %eax\n";
        cout << "\tcall printf@PLT\n";
        break;

    case CHAR:
        cout << "\tpop %rsi\t# char in %rsi\n";
        cout << "\tleaq FormatString3(%rip), %rdi\n";
        cout << "\tmovl $0, %eax\n";
        cout << "\tcall printf@PLT\n";
        break;

	case STRING:
		cout << "\tpop %rdi\t# Adresse de la chaîne\n";
		cout << "\tcall puts@PLT\n";
		break;

    default:
        Error("DISPLAY ne fonctionne pas pour ce type.");
    }
}

void WhileStatement(void){
	unsigned long long tag=TagNumber++;
	cout<<"While"<<tag<<":"<<endl;
	current=(TOKEN) lexer->yylex();
	if(Expression()!=BOOLEAN)
		Error("expression booléene attendue");
	cout<<"\tpop %rax\t# Get the result of expression"<<endl;
	cout<<"\tcmpq $0, %rax"<<endl;
	cout<<"\tje EndWhile"<<tag<<"\t# if FALSE, jump out of the loop"<<tag<<endl;
	if(current!=KEYWORD||strcmp(lexer->YYText(), "DO")!=0)
		Error("mot-clé DO attendu");
	current=(TOKEN) lexer->yylex();
	Statement();
	cout<<"\tjmp While"<<tag<<endl;
	cout<<"EndWhile"<<tag<<":"<<endl;
}

void BlockStatement(void){
	current=(TOKEN) lexer->yylex();
	Statement();
	while(current==SEMICOLON){
		current=(TOKEN) lexer->yylex();
		Statement();
	};
	if(current!=KEYWORD||strcmp(lexer->YYText(), "END")!=0)
		Error("mot-clé END attendu");
	current=(TOKEN) lexer->yylex();
}

void IfStatement(void){
	unsigned long long tag=TagNumber++;
	current=(TOKEN) lexer->yylex();
	if(Expression()!=BOOLEAN)
		Error("le type de l'expression doit être BOOLEAN");
	cout<<"\tpop %rax\t# Get the result of expression"<<endl;
	cout<<"\tcmpq $0, %rax"<<endl;
	cout<<"\tje Else"<<tag<<"\t# if FALSE, jump to Else"<<tag<<endl;
	if(current!=KEYWORD||strcmp(lexer->YYText(),"THEN")!=0)
		Error("mot-clé 'THEN' attendu");
	current=(TOKEN) lexer->yylex();
	Statement();
	cout<<"\tjmp Next"<<tag<<"\t# Do not execute the else statement"<<endl;
	cout<<"Else"<<tag<<":"<<endl;
	if(current==KEYWORD&&strcmp(lexer->YYText(),"ELSE")==0){
		current=(TOKEN) lexer->yylex();
		Statement();
	}
	cout<<"Next"<<tag<<":"<<endl;
}

bool IsKeyword(const char * mot )
{
   if(current !=KEYWORD)
     return false;
	else
	return strcmp(mot, lexer->YYText())==0;
}

void ForStatement() {
    current = lexer_advance();

    if (current != ID) Error("Identificateur attendu pour la variable de boucle");

    string loopVar = lexer->YYText();

    if (!IsDeclared(loopVar.c_str())) Error("Variable de boucle non déclarée");

    auto varType = DeclaredVariables[loopVar];
    current = lexer_advance();

    if (current != ASSIGN) Error("':=' attendu après la variable de boucle");

    current = lexer_advance();
    auto initType = Expression();

    if (initType != varType) Error("Type incompatible dans l'initialisation du FOR");

    cout << "\tpop %rax\n";
    cout << "\tmovq %rax, " << loopVar << "(%rip)\n";

    bool toDirection;
    if (current == KEYWORD && strcmp(lexer->YYText(), "TO") == 0)
        toDirection = true;
    else if (current == KEYWORD && strcmp(lexer->YYText(), "DOWNTO") == 0)
        toDirection = false;
    else
        Error("TO ou DOWNTO attendu");

    current = lexer_advance();
    auto limitType = Expression();

    if (limitType != varType) Error("Type incompatible dans la borne du FOR");

    cout << "\tpop %rax\n";
    cout << "\tmovq %rax, %rbx\n";

    unsigned long long tag = TagNumber++;

    cout << "ForTest" << tag << ":\n";
    cout << "\tmovq " << loopVar << "(%rip), %rax\n";
    cout << "\tcmpq %rbx, %rax\n";
    cout << "\tjg ForEnd" << tag << "\n";

    if (!(current == KEYWORD && strcmp(lexer->YYText(), "DO") == 0))
        Error("mot-clé DO attendu");

    current = lexer_advance();

    if (current == KEYWORD && strcmp(lexer->YYText(), "BEGIN") == 0) {
        current = lexer_advance();
        Statement();

        while (current == SEMICOLON) {
            current = lexer_advance();
            Statement();
        }

        if (!(current == KEYWORD && strcmp(lexer->YYText(), "END") == 0))
            Error("END attendu");
        current = lexer_advance();
    }
	else {
        Statement();
    }

    cout << "\t" << (toDirection ? "addq" : "subq") << " $1, " << loopVar << "(%rip)\n";
    cout << "\tjmp ForTest" << tag << "\n";
    cout << "ForEnd" << tag << ":\n";
}

bool Empty() {
    return current == SEMICOLON;
}

string GenerateTag(string label) {
    return label + to_string(TagNumber++);
}

void CaseLabelList(unsigned long long tag) {
    while (current == NUMBER || current == ID) {
        cout << "\tcmpq $" << lexer->YYText() << ", %rax\n";
        string caseTag = GenerateTag("Case");
        cout << "\tje " << caseTag << "\t# If there is a match, jump\n";
        current = lexer_advance();
        if (current == COMMA) {
            current = lexer_advance();
        } else if (current == COLON) {
            cout << caseTag << ":\n";
            current = lexer_advance();
            if (!Empty()) {
                Statement();
            }
            cout << "\tjmp EndCase" << tag << "\n";
            break;
        } else {
            Error("Attention, ',' ou ':' est attendu in case list");
        }
    }
}

void CaseListElement(unsigned long long tag) {
    if (Empty()) {
        current = lexer_advance();
        return;
    }
    CaseLabelList(tag);
}

void CaseStatement() {
    current = lexer_advance(); 

    Expression();
    cout << "\tpop %rax\n";
    cout << "\tmov %rax, %rbx\t# valeur du CASE dans rbx\n";

    if (!(current == KEYWORD && strcmp(lexer->YYText(), "OF") == 0))
        Error("'OF' attendu après CASE");
    current = lexer_advance();

    unsigned long long endTag = TagNumber++;

    while (current == NUMBER || current == CHARCONST) {
        vector<string> labels;
        do {
            labels.push_back(lexer->YYText());
            current = lexer_advance();
        } while (current == COMMA && (current = lexer_advance(), true));

        if (current != COLON)
            Error("':' attendu après liste de labels");
        current = lexer_advance();

        unsigned long long caseTag = TagNumber++;

        for (auto &lab : labels) {
            cout << "\tcmpq $" << lab << ", %rbx\n";
            cout << "\tje Case" << caseTag << "\n";
        }

        cout << "\tjmp NextCase" << caseTag << "\n";
        cout << "Case" << caseTag << ":\n";

        Statement();

        cout << "\tjmp EndCase" << endTag << "\n";
        cout << "NextCase" << caseTag << ":\n";

        if (current == SEMICOLON)
            current = lexer_advance();
    }

    if (current == KEYWORD && strcmp(lexer->YYText(), "ELSE") == 0) {
        current = lexer_advance();
        if (current != COLON)
            Error("':' attendu après ELSE");
        current = lexer_advance();

        cout << "CaseElse" << endTag << ":\n";

        Statement();
        if (current == SEMICOLON) {
            current = lexer_advance();
        }

        cout << "\tjmp EndCase" << endTag << "\n";
    }

    cout << "EndCase" << endTag << ":\n";
    if (!(current == KEYWORD && strcmp(lexer->YYText(), "END") == 0))
        Error("'END' attendu pour fermer le CASE");
    current = lexer_advance();
}


void Statement(void){
	if(current==KEYWORD){
		if(strcmp(lexer->YYText(),"DISPLAY")==0)
			DisplayStatement();
		else if(strcmp(lexer->YYText(),"IF")==0)
			IfStatement();
		else if(strcmp(lexer->YYText(),"FOR")==0)
			ForStatement();
		else if(strcmp(lexer->YYText(),"WHILE")==0)
			WhileStatement();
		else if(strcmp(lexer->YYText(),"BEGIN")==0)
			BlockStatement();
		else if(strcmp(lexer->YYText(),"CASE")==0)
				CaseStatement();
		else
			Error("mot clé inconnu");
	}
	else
		if(current==ID)
			AssignementStatement();
		else
			Error("instruction attendue");

}

void StatementPart(void){
    cout << "\t.align 8" << endl;
    cout << "\t.text\t\t# The following lines contain the program" << endl;
    cout << "\t.globl main\t# The main function must be visible from outside" << endl;
    cout << "main:\t\t\t# The main function body :" << endl;
    cout << "\tpush %rbp\t\t# Save caller's base pointer" << endl;
    cout << "\tmovq %rsp, %rbp\t# Create a new stack frame" << endl;

    Statement();
    while(current==SEMICOLON){
        current=(TOKEN) lexer->yylex();
        Statement();
    }
    if(current!=DOT)
        Error("caractère '.' attendu");
    current=(TOKEN) lexer->yylex();

    cout << "\tpop %rbp\t\t# Restore base pointer" << endl;
    cout << "\tret\t\t\t# Return from main function" << endl;
}

void Program(void){
	if(current==KEYWORD && strcmp(lexer->YYText(),"VAR")==0)
		VarDeclarationPart();
	StatementPart();
}

int main() {
    cout << "\t\t\t# This code was produced by the CERI Compiler\n";
    cout << ".data\n";
    cout << "FormatString1:\t.string \"%llu\\n\"\n";
    cout << "FormatString2:\t.string \"%lf\"\n";
    cout << "FormatString3:\t.string \"%c\"\n";
    cout << "TrueString:\t.string \"TRUE\"\n";
    cout << "FalseString:\t.string \"FALSE\"\n";

    current = (TOKEN)lexer->yylex();
    Program();

    if (current != FEOF) {
        cerr << "Caractères en trop à la fin du programme : [" << current << "]\n";
        Error(".");
    }

    cout << ".data\n";

    for (auto const& str : DataStrings) {
        cout << str << "\n";
    }

    cout << ".section .note.GNU-stack,\"\",@progbits\n";

    return 0;
}