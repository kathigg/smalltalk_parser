#include<iostream>
using namespace std;
#include<string.h>
#include<stdlib.h>
#include<stdio.h>

/*****************************************************************
 *                     DECLARATIONS                              *
 *****************************************************************/
typedef int NUMBER;
typedef int NAME;
const int  NAMELENG = 55;      /* Maximum length of a name */
const int  MAXNAMES = 1000;     /* Maximum number of different names */
const int  MAXINPUT = 10000;     /* Maximum length of an input */
const char*   PROMPT = "-> ";
const char*   PROMPT2 = "> ";
const char  COMMENTCHAR = ';';

struct EXPLISTREC;
typedef EXPLISTREC* EXPLIST;

enum EXPTYPE {VALEXP,VAREXP,APEXP};

struct STVALUEREC;
typedef STVALUEREC* STVALUE;

struct CLASSREC;
typedef CLASSREC* CLASS;

struct EXPREC
{
	  EXPTYPE etype; //what type of expression
	  STVALUE valu;
	  NAME varble;
	  NAME optr;
	  EXPLIST args;
};
typedef EXPREC* EXP;

struct EXPLISTREC
{
	  EXP head;
	  EXPLIST tail;
};


struct VALUELISTREC
{
	  STVALUE  head;
	  VALUELISTREC*  tail;
};

typedef VALUELISTREC* VALUELIST;

struct NAMELISTREC
{
	  NAME   head;
	  NAMELISTREC* tail;
};
typedef NAMELISTREC* NAMELIST;


struct  ENVREC
{
	   NAMELIST vars;
	   VALUELIST values;
};

typedef ENVREC* ENV;

enum STVALUETYPE  {INT,SYM,USER};

struct  STVALUEREC
{
      CLASS owner;
      STVALUETYPE vtype;
      int intval;  //if its INT
      NAME symval; //if its SYM
      ENV userval; //if its USER
};


struct  FUNDEFREC
{
	       NAME  funname;
	       NAMELIST  formals;
	       EXP  body;
	       FUNDEFREC*  nextfundef;
};
typedef FUNDEFREC* FUNDEF;

struct   CLASSREC
{
          NAME clname;
          CLASS clsuper;
          NAMELIST clrep;
          FUNDEF exported;
          CLASS nextclass;
};

FUNDEF  fundefs;         //pointer to global functions
ENV     globalEnv;       //pointer to global enviornment
EXP     currentExp;      //pointer to the expression to be eval
char userinput[MAXINPUT];//array to store the user input
int  inputleng, pos;
char*  printNames[MAXNAMES]; //symbol table
int   numNames, numBuiltins,numCtrlOps;
NAME  SELF;   //location of self in the symbol table
CLASS OBJECTCLASS; //pointer to the abstract object class
CLASS classes;     //pointer to all the classes
STVALUE objectInst;//pointer to the instance of object class
STVALUE trueValue, falseValue;
int   quittingtime;

/*****************************************************************
 *                     DATA STRUCTURE OP'S                       *
 *****************************************************************/

/* mkVALEXP - return an EXP of type VALEXP with num n            */

EXP mkVALEXP ( STVALUE v)
{
   EXP e = new EXPREC;
   e->etype=VALEXP; 
   e->valu=v;
   return e;
}/* mkVALEXP */


/* mkVAREXP - return an EXP of type VAREXP with varble nm  */

EXP mkVAREXP ( NAME nm)
{
   EXP e = new EXPREC; 
   e->etype=VAREXP;
   e->varble=nm;
   return e;
}/* mkVAREXP */


/* mkAPEXP - return EXP of type APEXP w/ optr op and args el     */

EXP mkAPEXP (NAME op, EXPLIST el)
{
   EXP  e = new EXPREC;
   e->etype = APEXP; 
   e->optr = op;
   e->args = el;
   return e;
}/* mkAPEXP */



/* mkINT - return an STVALUE with integer value n    */

STVALUE mkINT (int n )
{
   STVALUE newval;
   newval = new STVALUEREC;
   newval->owner = OBJECTCLASS;
   newval->vtype = INT;
   newval->intval = n;
   return (newval);
} /* mkINT */

/* mkSYM - return an STVALUE with symbol value s   */

STVALUE mkSYM ( NAME s)
{
   STVALUE newval = new STVALUEREC; 
   newval->owner = OBJECTCLASS;
   newval->vtype = SYM; 
   newval->symval = s; 
   return(newval);
} /* mkSYM */

/* mkUSER - return a USER-type STVALUE    */

STVALUE mkUSER (ENV rho, CLASS ownr)
{
   STVALUE newval = new STVALUEREC; 
   newval->owner=ownr; 
   newval->vtype = USER; 
   newval->userval = rho; 
   return(newval);
} /* mkUSER */


/* mkExplist - return an EXPLIST with head e and tail el         */

EXPLIST mkExplist (EXP e, EXPLIST el)
{
    EXPLIST newel = new EXPLISTREC; 
    newel->head=e;
    newel->tail=el;
    return newel; 
    
}/* mkExplist */

/* mkNamelist - return a NAMELIST with head n and tail nl        */

NAMELIST mkNamelist ( NAME nm, NAMELIST nl)
{
   NAMELIST newnl = new NAMELISTREC;
   newnl->head = nm;
   newnl->tail = nl;
   return newnl;
}/* mkNamelist */

/* mkValuelist - return an VALUELIST with head n and tail vl     */

VALUELIST mkValuelist (STVALUE n,  VALUELIST vl)
{
   VALUELIST newvl = new VALUELISTREC;
   newvl->head = n;
   newvl->tail = vl; 
   return newvl;
}/* mkValuelist */

/* mkEnv - return an ENV with vars nl and values vl              */

ENV mkEnv ( NAMELIST nl, VALUELIST vl)
{
    ENV rho = new ENVREC;
    rho->vars=nl;
    rho->values=vl;
    return rho;
}/* mkEnv */

/* lengthVL - return length of VALUELIST vl      */

int lengthVL ( VALUELIST vl)
{
   int i = 0;
   while (vl != 0) {
      i++;
      vl = vl->tail;
   }
   return i;
}/* lengthVL */

/* lengthNL - return length of NAMELIST nl    */

int lengthNL ( NAMELIST nl)
{
   int i = 0;
   while (nl != 0) {
      i++;
      nl = nl->tail;
   }
   return i;
}/* lengthNL */


/*****************************************************************
 *                     NAME MANAGEMENT                           *
 *****************************************************************/

// fetchFun - get function definition of NAME fname from fenv


FUNDEF fetchFun (NAME fname, FUNDEF fenv)
{
   while (fenv != 0)
   {
      if ( fenv->funname == fname )
         return fenv;
      fenv = fenv->nextfundef;
   }
   return 0;
} // fetchFun



// fetchClass - get class definition of NAME cname   

CLASS fetchClass (NAME cname)
{
    CLASS cl;
    cl = classes;
    while (cl != 0) { 
      if (cl->clname == cname) return cl; 
      cl = cl->nextclass; 
    }
    return 0;
}// fetchClass 



/* newClass - add new class cname to classes      */
CLASS newClass (NAME cname, CLASS super)
{
   // a comment: classes points to the first class in the list. 
   // classes starts as 0. 
   CLASS cl = new CLASSREC;
   cl->clname = cname; 
   cl->clsuper = super; 
   cl->clrep = 0;
   cl->exported = 0; 
   cl->nextclass = classes; 
   classes=cl;
   return(classes);
}// newClass

//  newFunDef - add new function fname to fenv
FUNDEF newFunDef (NAME fname, FUNDEF& fenv)
{
   FUNDEF f = new FUNDEFREC; 
   f->funname = fname; 
   f->formals = 0;
   f->body = 0;
   f->nextfundef = fenv;
   fenv = f;
   return f;
} // newFunDef


// initNames - place all pre-defined names into printNames 

void initNames()
{
   int i =0;
   fundefs = 0;
   printNames[i] = (char* ) "if";    i++;    //0
   printNames[i] = (char* ) "while"; i++;    //1
   printNames[i] = (char* ) "set";   i++;    //2
   printNames[i] = (char* ) "begin"; i++;    //3
   printNames[i] = (char* ) "new";   i++;    //4
   numCtrlOps    = i - 1; 
   printNames[i] = (char* ) "+";     i++;    //5
   printNames[i] = (char* ) "-";     i++;    //6
   printNames[i] = (char* ) "*";     i++;    //7
   printNames[i] = (char* ) "/";     i++;    //8
   printNames[i] = (char* ) "=";     i++;    //9
   printNames[i] = (char* ) "<";     i++;   //10
   printNames[i] = (char* ) ">";     i++;   //11
   printNames[i] = (char* ) "print"; i++;   //12
   printNames[i] = (char* ) "self";SELF = i;//13
   i++;
   printNames[i] = (char* ) "#nil";  i++;   //14
   numNames = i - 1;
   numBuiltins = 12;
}//initNames

// install - insert new name into printNames  

NAME install ( char* nm)
{
   int i = 0;
   while (i <= numNames)
   { 
      if (strcmp( nm,printNames[i] ) == 0)
	     return i;
      i++;
   }
   numNames = i;
   if (i >= MAXNAMES) {
      cout << "Error: too many different names" << endl;
      exit(1);
   }
   printNames[i] = new char[strlen(nm) + 1];
  strcpy(printNames[i], nm);
  return i;
}// install

// prName - print name nm              

void prName ( NAME nm)
{
	 cout<< printNames[nm];
	 cout.flush();
} //prName

//****************************************************************
//                        INPUT                                  *
 //*****************************************************************

// isDelim - check if c is a delimiter   

int isDelim (char c)
{
   return ( ( c == '(') || ( c == ')') ||( c == ' ')||( c== COMMENTCHAR) );
}

// skipblanks - return next non-blank position in userinput 

int skipblanks (int p)
{
   while (userinput[p] == ' ')
   	++p;
   return p;
}


// matches - check if string nm matches userinput[s .. s+leng]   

int matches (int s, int leng,  char* nm)
{
   int i=0;
   while (i < leng )
   {
	 if( userinput[s] != nm[i] )
	    return 0;
	 ++i;
	 ++s;
    }
   if (!isDelim(userinput[s]) )
	  return 0;
   return 1;
}// matches 

// nextchar - read next char - filter tabs and comments 

bool nextchar (char& c)
{
    int next = getchar();
    if (next == COMMENTCHAR) {
       do {
          next = getchar();
       } while (next != '\n' && next != EOF);
    }
    if (next == EOF) return false;
    if (next == '\r' || next == '\t') next = ' ';
    c = static_cast<char>(next);
    return true;
}

// readParens - read char's, ignoring newlines, to matching ')'
void readParens()
{
   int parencnt; // current depth of parentheses 
   char c = '\0';
   parencnt = 1; // '(' just read
   do
   {
	  if (c == '\n')
	    cout <<PROMPT2;
	  cout.flush();
	  if (!nextchar(c)) {
             cout << "Unexpected end of input inside expression" << endl;
             exit(1);
          }
	  pos++;
	  if (pos >= MAXINPUT - 1)
	  {
		cout <<"User input too long\n";
		exit(1);
	  }
	  if (c == '\n' )
		userinput[pos] = ' ';
	  else
		userinput[pos] = c;
	  if (c == '(')
		++parencnt;
	  if (c == ')')
	    parencnt--;
	}
    while (parencnt != 0 );
} //readParens

// readInput - read char's into userinput 

bool readInput()
{
    char  c;
    cout << PROMPT;
    cout.flush();
    pos = -1;
    do
	 {
	    ++pos ;
	    if (pos >= MAXINPUT - 1)
	    {
		    cout << "User input too long\n";
		    exit(1);
	    }
	    if (!nextchar(c)) {
               if (pos == 0) return false;
               --pos;
               break;
            }
	    if (c == '\n' )
		   userinput[pos] = ' ';
	    else
		   userinput[pos] = c;
	    if (userinput[pos] == '(' )
		  readParens();
	 }
	while (c != '\n');
	inputleng = pos;
	userinput[pos+1] = COMMENTCHAR; // sentinel
        return true;
}


// reader - read char's into userinput; be sure input not blank  

bool reader ()
{
    do
    {
	  if (!readInput()) return false;
	  pos = skipblanks(0);
    }
    while( pos > inputleng); // ignore blank lines
    return true;
}

// parseName - return (installed) NAME starting at userinput[pos]


NAME parseName()
{
   char nm[NAMELENG + 1]; // room for name and ending \0
   int leng; // length of name
   leng = 0;
   while ( (pos <= inputleng) && !isDelim(userinput[pos]) )
   {
	    
	   if (leng == NAMELENG)
	   {
	      cout << "Error: name is too long" << endl;
	      exit(1);
	   }
	    nm[leng] = userinput[pos];
	   pos++;
	   leng++;
   }
   if (leng == 0)
   {
	   cout<<"Error: expected name, instead read: "<< userinput[pos]<<endl;
	   exit(1);
   }
   nm[leng] = '\0';
   pos = skipblanks(pos); // skip blanks after name
   return ( install(nm) );
}// parseName

/* isDigits - check if sequence of digits begins at pos   */

int isDigits (int pos)
{
   if ( ( userinput[pos] < '0' ) ||  ( userinput[pos] > '9' ) )
	  return 0;
   while ( ( userinput[pos] >='0') && ( userinput[pos] <= '9') )
	 ++pos;   
   if (!isDelim(userinput[pos] ))
	 return 0;
   return 1;
}// isDigits


/* isNumber - check if a number begins at pos  */

int isNumber (int pos)
{
  return ( isDigits(pos) || ((userinput[pos] == '-') &&
                                               isDigits(pos+1)));
}// isNumber


/* parseInt - return number starting at userinput[pos]   */

int parseInt()
{
    int n, sign;
    n = 0; sign = 1;
    pos = skipblanks(pos); 
    if ( userinput[pos] == '-' )
    {
          sign = -1;
          pos++;
    }
    while ( (userinput[pos] >= '0') && (userinput[pos] <= '9' ) )
    {
        n = 10*n + userinput[pos] - '0';
        pos++;
    }
    pos = skipblanks(pos); // skip blanks after number
    return (n*sign);
}// parseInt


int isValue (int pos)
{
   return ((userinput[pos] == '#') || isNumber(pos));
}// isValue

/* parseVal - return number starting at userinput[pos]   */

STVALUE parseVal()
{
    if (userinput[pos] == '#') { // it's SYM
      return mkSYM(parseName()); 
    }
    if (isNumber(pos)) {  // it's an INT  
      return mkINT(parseInt()); 
    }
   cout << "Error: expected a value!" << endl;
   exit (1); 
    //do it two possibilities; SYM and INT
        
}

EXPLIST parseEL();

// parseExp - return EXP starting at userinput[pos]  

EXP parseExp()
{
   pos = skipblanks(pos);
   if (userinput[pos] == '(') {
      pos = skipblanks(pos + 1); // move past (
      NAME op = parseName(); // read the operator!
      EXPLIST args = parseEL(); 
      return mkAPEXP(op, args); 
   }
   if (isValue(pos)) return mkVALEXP(parseVal()); 
   return mkVAREXP(parseName()); 
   
   //do it again
}// parseExp

// parseEL - return EXPLIST starting at userinput[pos]
EXPLIST parseEL()
{
   pos = skipblanks(pos);
   if (userinput[pos] == ')') {
      pos = skipblanks(pos + 1); // skip ) 
      return 0;
      // nothing in there!
   }
   EXP first = parseExp(); // read one argument
   EXPLIST rest = parseEL(); // read the rest! 
   return mkExplist(first, rest); 
 
}// parseEL


// parseNL - return NAMELIST starting at userinput[pos] 

NAMELIST parseNL()
{
   NAME nm;
   NAMELIST nl, nlr;
   pos = skipblanks(pos);
   if (userinput[pos] == ')') {
      pos = skipblanks(pos+1);
      // nothing's in here to parse! empty (). 
      return 0;
   }
   nm = parseName(); // reads one name and moves pos past it
   nl = parseNL(); // reads all the names that remain 
   nlr = mkNamelist(nm, nl);
   return nlr;
}// parseNL

NAME parseDef (FUNDEF& fenv, bool isMethod = false)
{
   if (userinput[pos] != '(' ||
       !matches(skipblanks(pos + 1), 6, (char*)"define")) {
      cout << "Error: expected a method or function definition" << endl;
      exit(1);
   }
   pos = skipblanks(pos + 1); // skip ( 
   pos = skipblanks(pos + 6); // skip define
   NAME fname = parseName(); // reads variable name like double in (define double (x) (+x x))
   if (fname <= numCtrlOps || strcmp(printNames[fname], "define") == 0 ||
       (!isMethod && fname <= numBuiltins)) {
      cout << "Error: invalid function or method name: ";
      prName(fname);
      cout << endl;
      exit(1);
   }
   if (userinput[pos] != '(') {
      cout << "Error: expected parameter list" << endl;
      exit(1);
   }
   pos = skipblanks(pos+1); // skip ( before parameters
   NAMELIST formals = parseNL(); // reads parameter names 
   EXP body = parseExp(); 
   if (userinput[pos] != ')') {
      cout << "Error: expected ')' after definition body" << endl;
      exit(1);
   }
   pos = skipblanks(pos + 1); // skip definition's final )
   FUNDEF newfun = newFunDef(fname, fenv); // fenv is the list of function definitions 
   newfun->formals = formals;
   newfun->body=body;
   return fname;
} // parseDef

NAME parseClass()
{
   //cname is the name of the class being defined, e.g. "FinancialHistory"
   // sname is the name of its parent class (like Object)
   // fname is the name of a method being defined inside the class (like cashOnHand :P)
   NAME cname, sname, fname;
   CLASS thisclass, superclass;
   NAMELIST rep;
   FUNDEF cenv;
   pos = skipblanks(pos);
   pos = skipblanks(pos + 1);  // move past '('
   pos = skipblanks(pos);
   pos = skipblanks(pos + 5); // move past "class"
   cname = parseName(); 
   sname = parseName(); 
   
   superclass = fetchClass(sname); 
   if (superclass == 0) {
      cout << "unknown superclass! :>"; 
      prName(sname); 
      cout << endl;
      exit(1);
      //goto 99
   }
   thisclass = newClass(cname, superclass); 
   pos = skipblanks(pos); 
   if (userinput[pos] != '(') {
      cout << "Error: expected instance variable list" << endl;
      exit(1);
   }
   pos = skipblanks(pos + 1); // moving past '('
   rep = parseNL(); // parseNL leaves pos just after the variable list's )
   cenv = 0;
   pos = skipblanks(pos); 
   if (userinput[pos] != '(') {
      cout << "Error: class needs at least one method" << endl;
      exit(1);
   }
   while (userinput[pos] == '(') {
      pos = skipblanks(pos); 
      fname = parseDef(cenv, true);
      prName(fname);
      cout << endl;
   }
   thisclass->exported = cenv;
   if (rep == 0) thisclass->clrep = superclass->clrep; 
   else {
      thisclass->clrep = rep;
      NAMELIST last = rep;
      while (last->tail != 0) last = last->tail; 
      last->tail = superclass->clrep;
   }
   pos = skipblanks(pos); 
   if (userinput[pos] != ')') {
      cout << "Error: expected ')' after class methods" << endl;
      exit(1);
   }
   pos=skipblanks(pos+1); // skip ')'
   return cname;
}// parseClass


/*****************************************************************
 *                     ENVIRONMENTS                              *
 *****************************************************************/

/* emptyEnv - return an environment with no bindings */

ENV emptyEnv()
{
   return  mkEnv(0, 0);
}


// bindVar - bind variable nm to value n in environment rho

void bindVar ( NAME nm, STVALUE v, ENV rho)
{
   rho->vars = mkNamelist(nm, rho->vars);
   rho->values = mkValuelist(v, rho->values);
}// bindVar

// findVar - look up nm in rho   

VALUELIST findVar ( NAME nm, ENV rho)
{
   NAMELIST  nl;
   VALUELIST  vl;
   nl = rho->vars;
   vl = rho->values;
   while  (nl != 0)
	{
       if ( nl->head == nm )
           return  vl;
	
	    nl = nl->tail;
	    vl = vl->tail;
		};
   return 0;
}


// assign - assign value n to variable nm in rho 

void  assign (NAME nm,  STVALUE v, ENV rho)
{
   VALUELIST varloc;
   varloc = findVar(nm, rho);
   varloc->head = v;
}// assign

// fetch - return number bound to nm in rho 

STVALUE fetch ( NAME nm, ENV rho)
{
   VALUELIST  vl;
   vl = findVar(nm, rho);
   return (vl->head);
}

// isBound - check if nm is bound in rho  

int isBound ( NAME nm, ENV rho)
{
   return ( findVar(nm, rho) != 0 );
}



/*****************************************************************
 *                     VALUES                                    *
 *****************************************************************/

// prValue - print value v

void prValue ( STVALUE v)
{
   if (v->vtype == INT )
      cout <<(v->intval);
   else if( v->vtype == SYM )
       prName(v->symval);
   else
       cout << "<userval>";

} // prValue


// isTrueVal - return true if v is true (non-zero) value

int isTrueVal ( STVALUE v)
{
  if ((v->vtype == USER) || (v->vtype == SYM))
    return 1;
  return (v->intval != 0 );
} //isTrueVal


// arity - return number of arguments expected by op  

int arity ( int op)
{
	 if ( ( op > 4) && (op < 12) )
	    return 2;
	 return  1;
}// arity

/* applyValueOp - apply VALUEOP op to arguments in VALUELIST vl */

STVALUE applyValueOp ( int op,  VALUELIST vl)
{
   NUMBER n1, n2;
   STVALUE s1, s2;
   if (lengthVL(vl) != arity(op)) {
      cout << "length of value list does not match arity." << endl;
      exit(1);
   }

   s1 = vl->head;
   if (op >= 5 && op <= 11)
      s2 = vl->tail->head;

   if (op >= 5 && op <= 11 && op != 9) {
      if (s1->vtype != INT || s2->vtype != INT) {
         cout << "Error: this operator needs integers" << endl;
         exit(1);
      }
      n1 = s1->intval;
      n2 = s2->intval;
   }

   switch (op) {
      case 5:  // +
         return mkINT(n1 + n2);
      case 6:  // -
         return mkINT(n1 - n2);
      case 7:  // *
         return mkINT(n1 * n2);
      case 8:  // /
         if (n2 == 0) {
            cout << "Division by zero" << endl;
            exit(1);
         }
         return mkINT(n1 / n2);
      case 9:  // =
         if (s1->vtype != s2->vtype)
            return falseValue;
         if (s1->vtype == INT)
            return (s1->intval == s2->intval) ? trueValue : falseValue;
         if (s1->vtype == SYM)
            return (s1->symval == s2->symval) ? trueValue : falseValue;
         return (s1 == s2) ? trueValue : falseValue; // USER object identity
      case 10: // <
         return (n1 < n2) ? trueValue : falseValue;
      case 11: // >
         return (n1 > n2) ? trueValue : falseValue;
      case 12: // print
         prValue(s1);
         cout << endl;
         return s1;
      default:
         cout << "Unknown value operator" << endl;
         exit(1);
   }
} // applyValueOp

/*****************************************************************
 *                     EVALUATION                                *
 *****************************************************************/



/* evalList - evaluate each expression in el */


STVALUE eval ( EXP e,  ENV rho, STVALUE rcvr);

VALUELIST evalList ( EXPLIST el, ENV rho, STVALUE rcvr)
{
    if (el == 0) { return 0; } // there are no arguments 
   STVALUE first_half = eval(el->head, rho, rcvr);
   VALUELIST second_half = evalList(el->tail, rho, rcvr); 
   return mkValuelist(first_half, second_half); 
}// evalList



// applyGlobalFun - apply function defined at top level

STVALUE applyGlobalFun (NAME optr, VALUELIST actuals, STVALUE rcvr)
{
   FUNDEF f = fetchFun(optr, fundefs); 
   if (f==0) {
      cout << "undefined fun" << endl;
      exit(1);
   }
   if (lengthNL(f->formals) != lengthVL(actuals)) {
      cout << "wrong number of arguments!" << endl;
      exit(1);
   }
   ENV local = mkEnv(f->formals, actuals);
   return eval(f->body, local, rcvr); 
}// applyGlobalFun


// methodSearch - find class of optr, if any, starting at cl

FUNDEF methodSearch (NAME optr,  CLASS cl)
{
   FUNDEF f;
   while (cl != 0) {
      f = fetchFun(optr, cl->exported);
      if (f != 0) return f;
      cl = cl->clsuper; 
   } 
   return 0; 
}// methodSearch

// applyMethod - apply method f to actuals

STVALUE applyMethod (FUNDEF f, VALUELIST actuals)
{
   // the first actual value is the reciever itself
   if (actuals == 0 || lengthVL(actuals) != lengthNL(f->formals) + 1) {
      cout << " wrong num of args" << endl; 
      exit(1); 
   }
   ENV rho = mkEnv(mkNamelist(SELF, f->formals), actuals); // formals are parameter names in the definiton, actuals are supplied by a particualr cell 
   return eval(f->body, rho, actuals->head); 

}// applyMethod

// mkRepFor - make list of all zeros of same length as nl

VALUELIST mkRepFor ( NAMELIST nl)
{
   if (nl == 0) return 0; 
   return mkValuelist(mkINT(0), mkRepFor(nl->tail)); 
}// mkRepFor

// applyCtrlOp - apply CONTROLOP op to args in rho

STVALUE applyCtrlOp (int op, EXPLIST args, ENV rho, STVALUE rcvr)
{
    STVALUE v;
    CLASS cl;
    VALUELIST vl; 
    STVALUE newval;
    if (op == 4) { // handling for new 
      // error handling if there is not one class name 
      if (args == 0 || args->head == 0 || args->head->etype != VAREXP || args->tail != 0) {
         cout << "Ran into an error, new expects one class name." << endl; 
         exit(1); 
      }
      cl = fetchClass(args->head->varble);
      if (cl == 0) { // fetchClass returns 0 if there is no class found
         cout << "Error: unknown class, fetchClass returned 0."; 
         prName(args->head->varble); 
         cout << endl;
         exit(1); 
      }
      vl = mkRepFor(cl->clrep);
      ENV object_env = mkEnv(cl->clrep, vl);
      newval = mkUSER(object_env, cl);
      assign ( SELF, newval, object_env);
      return newval; 
    }
    if (op == 1) { // while condition, with an optional body
      if (args == 0 || (args->tail != 0 && args->tail->tail != 0)) {
         cout << "Error: while needs one or two expressions." << endl;
         exit(1);
      }
      while (isTrueVal(eval(args->head, rho, rcvr))) {
         if (args->tail != 0)
            eval(args->tail->head, rho, rcvr);
      }
      return falseValue;
    }
   if (op == 3) { // for a begin
      if (args == 0) { // no args!
         cout << "Error: No args for begin!" << endl; 
         exit(1); 
      }
      EXPLIST loc = args; 
      while (loc != 0) { 
         v = eval(loc->head, rho, rcvr); 
         loc = loc->tail;
      }
      return v;     
   }
   if (op == 2) { // value for set 
      // for set, we need to check in rho first, if it's not in rho, then we should look in the object, if not 
      // in the object, then super then global. 
      if (args == 0 || args->head == 0 || args->tail == 0 ||
      args->tail->head == 0 || args->tail->tail != 0 ||
      args->head->etype != VAREXP) { // no args or no value to set the value to 
         cout << "Error: no args for set!" << endl;
         exit(1);
      }
      NAME nm = args->head->varble; 
      STVALUE value = eval(args->tail->head, rho, rcvr); 
      if (isBound(nm, rho)) { // is it local? 
         assign(nm, value, rho); 
         return value; 
      }
      // is it in the object's class?
      if (rcvr != 0 && rcvr->vtype == USER && isBound(nm, rcvr->userval)) {
            assign(nm, value, rcvr->userval); 
            return value;
      }
      else { // look in globalEnv
         if (isBound(nm, globalEnv)) { // the value is in globalEnv
            assign(nm, value, globalEnv); 
         }
         // otherwise, make the value a new global val 
         else { 
            bindVar(nm, value, globalEnv); 
         }
         return value;
      }
   }
   if (op == 0) { // handle if statement 
      // requires three expressions: condition, true branch, false branch. 
      // evaluate the condition first, then evaluate and return only the chosen branch 
      if (args == 0 || args->tail == 0 ||
       args->tail->tail == 0 || args->tail->tail->tail != 0) {
         cout << "Error: if needs three expressions" << endl;
         exit(1);
      }
      STVALUE condition = eval(args->head, rho, rcvr); 
      if (isTrueVal(condition)) { 
         return (eval(args->tail->head, rho, rcvr));
      }

      return (eval(args->tail->tail->head, rho, rcvr)); 
   }
   cout << "Unknown control operator!" << endl;
   exit(1); 




    //next part
}// applyCtrlOp

// eval - return value of e in environment rho, receiver rcvr


STVALUE eval (EXP e, ENV rho, STVALUE rcvr)
{
   VALUELIST vl;
   FUNDEF f;
   switch( e->etype )
   {
    case VALEXP : return(e->valu); // a literal, like 3 or #hello 
    case VAREXP : if (isBound(e->varble, rho)) return fetch(e->varble, rho); // is a name, so eval has to look up that name and return the value 
                  else if (rcvr != 0 && rcvr->vtype == USER && isBound(e->varble, rcvr->userval))
                     return fetch(e->varble, rcvr->userval);
                  else if (isBound(e->varble, globalEnv)) { return fetch(e->varble, globalEnv); // the value is in globalEnv 
         }
                  cout <<"Undefined variable: ";
                  prName(e->varble);
                  cout<<endl;;
                  exit(1);
                  //goto 99
                  break;
     case APEXP :  if (e->optr <= numCtrlOps )
                       return applyCtrlOp(e->optr, e->args, rho, rcvr);
                   vl = evalList(e->args, rho, rcvr);
				   if (vl == 0 )
                        return applyGlobalFun(e->optr, vl,  rcvr);
                   f = methodSearch(e->optr, vl->head->owner);
                   if (f != 0 )
                      return applyMethod(f, vl);
                   if (e->optr <= numBuiltins )
                      return applyValueOp(e->optr, vl);
                   return applyGlobalFun(e->optr, vl,  rcvr);

                 break;
    }//switch
} // eval




/*****************************************************************
 *                     READ-EVAL-PRINT LOOP                      *
 *****************************************************************/

// initHierarchy - allocate class Object and create an instance

void initHierarchy()
{
    fundefs = 0; 
     classes = 0;
    OBJECTCLASS = newClass(install((char* )"Object"), 0);
    OBJECTCLASS->exported = 0;
    OBJECTCLASS->clrep = mkNamelist(SELF, 0);
    objectInst = mkUSER(mkEnv(OBJECTCLASS->clrep, mkValuelist(mkINT(0), 0)),
                   OBJECTCLASS);
    assign(SELF, objectInst, objectInst->userval);
}// initHierarchy

int main()
{
   initNames();
   initHierarchy();
   globalEnv = emptyEnv();

   trueValue = mkINT(1);
   falseValue = mkINT(0);

   quittingtime = 0;

   while (!quittingtime)
   {
      if (!reader()) break;
      if (matches(pos, 4, (char* ) "quit"))
        quittingtime = 	1;
      else if ((userinput[pos] == '(') &&
                (matches(skipblanks(pos+1), 6,(char* )"define")) )
      {
           prName(parseDef(fundefs));
           cout <<endl;
      }
      else if ( (userinput[pos]=='(') &&
                    ( matches(skipblanks(pos+1),5, (char* )"class")))
      {
          prName(parseClass());
          cout << endl;
      }
      else
      {

         currentExp = parseExp();
       
         prValue(eval(currentExp, emptyEnv(), objectInst));
         cout <<endl;
      }
    }// while
    return 0;
} // smalltalk

