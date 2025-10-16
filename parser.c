// - - - ---------------- parser.c -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language
// Author: Ondrej Rohár (xroharo00)
//

#include "parser.h"
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

static Ast *parseFunction (Parser *p);
static Ast *parseStatement (Parser *p);
static Ast *parseExpression (Parser *p);
static Ast *parseBlock (Parser *p);

static error_code updateToken (Parser *p) {
	token_free(&p->currentToken);
	error_code status = scanner_next(&p->currentToken);
	if (status != NO_ERROR) {
		p->error = status;
	}
	return status;
}

static TokenType currentType (Parser *p) {
	return p->currentToken.type;
}

static bool accept (Parser *p, TokenType type) {
	if (p->error != NO_ERROR) {
		return false;
	}

	if (currentType(p) != type) {
		return false;
	}

	error_code status = updateToken(p);
	if (status != NO_ERROR) {
		return false;
	}
	return true;
}

static void expect (Parser *p, TokenType type) {
	if(!accept(p, type) && p->error == NO_ERROR) {
		p->error = SYNTACTIC_ERROR;
	}
}

static void recoverToBoundary (Parser *p) {
	while (p->error != NO_ERROR && currentType(p) != TOKEN_EOL && currentType(p) != TOKEN_EOF && currentType(p) != TOKEN_RBRACE) {
		updateToken(p);
	}
}

static void parseProlog (Parser *p) {
	expect(p, TOKEN_KW_IMPORT);
	if (p->error) return;
	
	if (currentType(p) != TOKEN_STRING || p->currentToken.content.str_val == NULL || strcmp(p->currentToken.content.str_val, "ifj25") != 0) {   // ma byt ifj25?
		p->error = SYNTACTIC_ERROR;
		return;
	}

	updateToken(p);

	expect(p, TOKEN_KW_FOR);
	if (p->error) return;

	expect(p, TOKEN_KW_IFJ);
	if (p->error) return;
	
	expect(p, TOKEN_EOL);
}

static void parseClass (Parser *p) {
	expect(p, TOKEN_KW_CLASS);
	if (p->error) return;

	if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL || strcmp(p->currentToken.content.ident, "Program") != 0 ) {   // ma byt Program?
		p->error = SYNTACTIC_ERROR;
		return;
	}
	updateToken(p);

	expect(p, TOKEN_LBRACE);
	if (p->error) return;

	expect(p, TOKEN_EOL);
	if (p->error) return;

	if (p->root == NULL) {
		p->root = astProgram();
	}

	// TODO: definicie funkcii
	while (currentType(p) != TOKEN_RBRACE && currentType(p) != TOKEN_EOF && p->error == NO_ERROR) {
		if (currentType(p) == TOKEN_EOL) {
			updateToken(p);
			continue;
		}
		Ast *func = parseFunction(p);
		if (p->error) return;
		astListAppend(&p->root->ast.program.functions, func);
	}

	expect(p, TOKEN_RBRACE);
}

static Ast *parseBlock (Parser *p) {
	expect(p, TOKEN_LBRACE);
	if (p->error) return;

	expect(p, TOKEN_EOL);
	if (p->error) return;

	Ast *block = astBlock();
	while (currentType(p) != TOKEN_RBRACE && currentType(p) != TOKEN_EOF && p->error == NO_ERROR) {
		if(currentType(p) == TOKEN_EOL) {
			updateToken(p);
			continue;
		}
		Ast *statement = parseStatement(p);
		if (p->error){
			astFree(block);
			return NULL;
		}
		if (statement != NULL) {
			astListAppend(&block->ast.block.statements, statement);
		}
	}

	expect(p, TOKEN_RBRACE);
	if (p->error) {
		astFree(block);
		return NULL;
	}

	if (currentType(p) == TOKEN_EOL) {
		updateToken(p);
	
	return block;
}

static Ast *parseFunction (Parser *p) {
	bool isStatic = accept(p, TOKEN_KW_STATIC);

	if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
		p->error = SYNTACTIC_ERROR;
		return NULL;
	}
	char *funcName = p->currentToken.content.ident;
	p->currentToken.content.ident = NULL; // prevencia pred double-free
	updateToken(p);

	expect(p, TOKEN_LPAREN);
	if (p->error) {
		free(funcName);
		return NULL;
	}

	AstList *params = NULL;
	if (currentType(p) == TOKEN_ID) {
		if (!p->currentToken.content.ident) {
			p->error = SYNTACTIC_ERROR;
			free(funcName);
			return NULL;
		}
		char *paramName = p->currentToken.content.ident;
		p->currentToken.content.ident = NULL;
		astListAppend(&params, astExId(paramName));
		updateToken(p);

		while (accept(p, TOKEN_COMMA)) {
			if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
				p->error = SYNTACTIC_ERROR;
				free(funcName);
				for (AstList *it = params; it != NULL; it = it->next) {
					astFree(it->node);
				}
				while (params != NULL) {
					AstList *next = params->next;
					free(params);
					params = next;
				}
				return NULL;
			}
			char *paramNames = p->currentToken.content.ident;
			p->currentToken.content.id = NULL;
			astListAppend(&params, astExId(paramNames));
			updateToken(p);
		}
	}

	expect(p, TOKEN_RPAREN);
	if (p->error) {
		free(funcName);
		for (AstList *it = params; it != NULL; it = it->next) {
			astFree(it->node);
		}
		while (params != NULL) {
			AstList *next = params->next;
			free(params);
			params = next;
		}
		return NULL;
	}

	Ast *body = parseBlock(p);
	if (p->error) {
		free(funcName);
		for (AstList *it = params; it != NULL; it = it->next) {
			astFree(it->node);
		}
		while (params != NULL) {
			AstList *next = params->next;
			free(params);
			params = next;
		}
		return NULL;
	}

	if (htab_find(p->symTable, funcName) != NULL) {
		p->error = SEM_REDEF_ERROR;
		free(funcName);
		for (AstList *it = params; it != NULL; it = it->next) {
			astFree(it->node);
		}
		while (params != NULL) {
			AstList *next = params->next;
			free(params);
			params = next;
		}
		return NULL;
	}

	htab_lookup_add(p->symTable, funcName);

	Ast *func = astFunc(funcName, isStatic);
	func->ast.func.params = params;
	func->ast.func.body = body;
	
	if (currentType(p) == TOKEN_EOL) {
		updateToken(p);
	}

	return func;
}

static Ast *parseStatement (Parser *p) {
	switch (currentType(p)) {
		case TOKEN_KW_VAR: {
			updateToken(p);
			if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
				p->error = SYNTACTIC_ERROR;
				return NULL;	
			}
			char *varName = p->currentToken.content.ident;
			p->currentToken.content.ident = NULL;
			updateToken(p);

			if (htab_find(p->symTable, varName) != NULL) {
				p->error = SEM_REDEF_ERROR;
				free(varName);
				return NULL;
			}

			htab_lookup_add(p->symTable, varName);

			if (accept(p, TOKEN_ASSIGN)) {
				Ast *expr = parseExpression(p);
				expect(p, TOKEN_EOL);
				if (p->error) {
					free(VarName);
					astFree(expr);
					return NULL;
				}
				return astStAssign(varName, expr);
			} else {
				expect(p, TOKEN_EOL);
				if (p->error) {
					free(varName);
					return NULL;
				}
				return astStVar(varName);
			}
		}
		case TOKEN_KW_IF: {
			updateToken(p);
			expect(p, TOKEN_LPAREN);
			if (p->error) return NULL;
			Ast *condition = parseExpression(p);
			if (p->error) return NULL;
			expect(p, TOKEN_RPAREN);
			if (p->error) {
				astFree(condition);
				return NULL;
			}
			Ast *ifBlock = parseBlock(p);
			if (p->error) {
				astFree(condition);
				return NULL;
			}
			expect(p, TOKEN_KW_ELSE);
			if (p->error) {
				astFree(condition);
				astFree(ifBlock);
				return NULL;
			}
			Ast *elseBlock = parseBlock(p);
			if (p->error) {
				astFree(condition);
				astFree(ifBlock);
				return NULL;
			}
			if (currentType(p) == TOKEN_EOL) {
				updateToken(p);
			}
			return astStIf(condition, ifBlock, elseBlock);
		}
		case TOKEN_KW_WHILE: {
			updateToken(p);
			expect(p, TOKEN_LPAREN);
			if (p->error) return NULL;
			Ast *condition = parseExpression(p);
			if (p->error) return NULL;
			expect(p, TOKEN_RPAREN);
			if (p->error) {
				astFree(condition);
				return NULL;
			}
			Ast *body = parseBlock(p);
			if (p->error) {
				astFree(condition);
				return NULL;
			}
			if (currentType(p) == TOKEN_EOL) {
				updateToken(p);
			}
			return astStWhile(condition, body);
		}
		case TOKEN_KW_RETURN: {
			updateToken(p);
			Ast *expr = NULL;
			if (currentType(p) != TOKEN_EOL) {
				expr = parseExpression(p);
				if (p->error) return NULL;
			}
			expect(p, TOKEN_EOL);
			if (p->error) {
				astFree(expr);
				return NULL;
			}
			return astStReturn(expr);
		}
		case TOKEN_ID:
		case TOKEN_GID: {
			char *name = p->currentToken.content.ident;
			p->currentToken.content.ident = NULL;
			updateToken(p);

			if (!accept(p, TOKEN_ASSIGN)) {
				p->error = SYNTACTIC_ERROR;
				free(name);
				return NULL;
			}
			Ast *expr = parseExpression(p);
			if (p->error) {
				free(name);
				return NULL;
			}
			expect(p, TOKEN_EOL);
			if (p->error) {
				free(name);
				astFree(expr);
				return NULL;
			}
			return astStAssign(name, expr);
		}
		default: 
			p->error = SYNTACTIC_ERROR;
			return NULL;
	}
}

// --------------------------- EXPRESSION -------------------------------

static inline bool isExprEnd (TokenType t) {
	switch (t) {
		case TOKEN_EOF:
		case TOKEN_EOL:
		case TOKEN_COMMA:
		case TOKEN_RPAREN:
		case TOKEN_RBRACE:
			return true;
		default:
			return false;
	}
}

static inline bool isBinOp (TokenType t) {
		switch (t) {
		case TOKEN_PLUS:
		case TOKEN_MINUS:
		case TOKEN_MUL:
		case TOKEN_DIV:
		case TOKEN_EQ:
		case TOKEN_NEQ:
		case TOKEN_LT:
		case TOKEN_LE:
		case TOKEN_GT:
		case TOKEN_GE:
		//case TOKEN_ASSIGN:
			return true;
		default:
			return false;
	}
}

static int opPrecedence (TokenType t) {
		switch (t) {
		case TOKEN_MUL:
		case TOKEN_DIV:
			return 3;
		case TOKEN_PLUS:
		case TOKEN_MINUS:
			return 2;
		case TOKEN_EQ:
		case TOKEN_NEQ:
		case TOKEN_LT:
		case TOKEN_LE:
		case TOKEN_GT:
		case TOKEN_GE:
			return 1;
		//case TOKEN_ASSIGN:
			//return 1; // right associative
		default:
			return -1;
	}
}

//static inline bool isRightAssociative (TokenType t) {
//		return (t == TOKEN_ASSIGN);}

static Ast *parsePrimary (Parser *p) {
	switch (p) {
		case TOKEN_INT: {
			double value = (double)p->currentToken.content.int_val;
			updateToken(p);
			return astExNum(value);
		}
		case TOKEN_FLOAT: {
			double value = p->currentToken.content.float_val;
			updateToken(p);
			return astExNum(value);
		}
		case TOKEN_STRING: {
			if (p->currentToken.content.str_val == NULL) {
				p->error = SYNTACTIC_ERROR;
				return NULL;
			}
			char *value = p->currentToken.content.str_val;
			p->currentToken.content.str_val = NULL;
			updateToken(p);
			return astExString(value);
		}
		case TOKEN_KW_NULL: {
			updateToken(p);
			return astExNull();
		}
		case TOKEN_KW_TRUE: {
			updateToken(p);
			return astExBool(true);
		}
		case TOKEN_KW_FALSE: {
			updateToken(p);
			return astExBool(false);
		}
		case TOKEN_LPAREN: {
			updateToken(p);
			Ast *expr = parseExpression(p);
			if (p->error) return NULL;
			expect(p, TOKEN_RPAREN);
			if (p->error) {
				astFree(expr);
				return NULL;
			}
			return expr;
		}

		case TOKEN_ID:
		case TOKEN_GID: {
			if (p->currentToken.content.ident == NULL) {
				p->error = SYNTACTIC_ERROR;
				return NULL;
			}
			bool isGid = (currentType(p) == TOKEN_GID);
			char *name = p->currentToken.content.ident;
			p->currentToken.content.ident = NULL;
			updateToken(p);

			if (accept(p, TOKEN_LPAREN)) {
				AstList *args = NULL;

				if (currentType(p) != TOKEN_RPAREN) {
					Ast *argument = parseExpression(p);
					if (p->error) {
						free(name);
						return NULL;
					}
					astListAppend(&args, argument);

					while (accept(p, TOKEN_COMMA)) {
						Ast *nextArgument = parseExpression(p);
						if (p->error) {
							free(name);
							astFreeList(args);
							return NULL;
						}
						astListAppend(&args, nextArgument);
					}
				}

				expect(p, TOKEN_RPAREN);
				if (p->error) {
					free(name);
					astFreeList(args);
					return NULL;
				}
				return astExFuncCall(name, args);
			}
			if (isGid) {
				return astExGid(name);
			} else {
				return astExId(name);
			}
		}
		default:
			p->error = SYNTACTIC_ERROR;
			return NULL;
	}
}

typedef struct {
	Ast **items;
	int size;
	int capacity;
} AstStack;

static void astStackInit (AstStack *s) {
	s->items = NULL;
	s->size = 0;
	s->capacity = 0;
}

static void astStackFree (AstStack *s) {
	if (s->items) {
		free(s->items);
		s->items = NULL;
	}
	s->size = 0;
	s->capacity = 0;
}

static void astStackPush (AstStack *s, Ast *new) {
	if (s->size >= s->capacity) {
		s->capacity = (s->capacity == 0) ? 4 : s->capacity * 2;
		s->items = (Ast**)realloc(s->items, s->capacity * sizeof(Ast *));
		if (s->items == NULL) {
			fprintf(stderr, "Internal error: memory allocation failed\n");
			exit(INTERNAL_ERROR);
		}
	}
	s->items[s->size++] = new;
}

static Ast *astStackPop (AstStack *s) {
	if (s->size == 0) {
		return NULL;
	}
	return s->items[--s->size];
}

static Ast *astStackTop (AstStack *s) {
	return (s->size ? s->items[s->size - 1] : NULL);
}

typedef struct {
	TokenType *items;
	int size;
	int capacity;
} OpStack;

static void opStackInit (OpStack *s) {
	s->items = NULL;
	s->size = 0;
	s->capacity = 0;
}

static void opStackFree (OpStack *s) {
	if (s->items) {
		free(s->items);
		s->items = NULL;
	}
	s->size = 0;
	s->capacity = 0;
}

static void opStackPush (OpStack *s, TokenType t) {
	if (s->size >= s->capacity) {
		s->capacity = (s->capacity == 0) ? 4 : s->capacity * 2;
		s->items = (TokenType*)realloc(s->items, s->capacity * sizeof(TokenType));
		if (s->items == NULL) {
			fprintf(stderr, "Internal error: memory allocation failed\n");
			exit(INTERNAL_ERROR);
		}
	}
	s->items[s->size++] = t;
}

static TokenType opStackPop (OpStack *s) {
	if (s->size == 0) {
		return TOKEN_INVALID;
	}
	return s->items[--s->size];
}

static TokenType opStackTop (OpStack *s) {
	return (s->size ? s->items[s->size - 1] : TOKEN_INVALID);
}

static bool reduceOnce (Parser *p, AstStack *values, opStack *ops) {
	TokenType op = opStackPop(ops);
	Ast *rhs = astStackPop(values);
	Ast *lhs = astStackPop(values);
	if (op == TOKEN_INVALID || rhs == NULL || lhs == NULL) {
		p->error = SYNTACTIC_ERROR;
		if (rhs) astFree(rhs);
		if (lhs) astFree(lhs);
		return false;
	}
	Ast *newNode = astExBinop(op, lhs, rhs);
	astStackPush(values, newNode);
	return true;
}



static Ast *parseExpression (Parser *p) {
	AstStack values;
	astStackInit(&values);
	OpStack ops;
	opStackInit(&ops);

	Ast *first = parsePrimary(p);
	if (p->error) {
		astStackFree(&values);
		opStackFree(&ops);
		return NULL;
	}
	astStackPush(&values, first);

	for (;;) {
		TokenType t = currentType(p);
		if (isExprEnd(t)) {
			break;
		}
		if (!isBinOp(t)) break;

		int precNew = opPrecedence(t);
		
		if (precNew < 0) {
			p->error = SYNTACTIC_ERROR;
			astStackFree(&values);
			opStackFree(&ops);
			return NULL;
		}

		while (ops.size > 0) {
			TokenType top = opStackTop(&ops);
			int precTop = opPrecedence(top);
			if (precTop < 0) {
				p->error = SYNTACTIC_ERROR;
				astStackFree(&values);
				opStackFree(&ops);
				return NULL;
			}

			bool reduce = (precTop > precNew) || (precTop == precNew);
			if (!reduce) {
				break;
			}

			if (!reduceOnce(p, &values, &ops)) {
				astStackFree(&values);
				opStackFree(&ops);
				return NULL;
			}

			if (p->error) {
				astStackFree(&values);
				opStackFree(&ops);
				return NULL;
			}
		}

		opStackPush(&ops, t);
		updateToken(p);

		Ast *rhs = parsePrimary(p);
		if (p->error) {
			astStackFree(&values);
			opStackFree(&ops);
			return NULL;
		}
		astStackPush(&values, rhs);
	}

	while (ops.size > 0) {
		if (!reduceOnce(p, &values, &ops)) {
			astStackFree(&values);
			opStackFree(&ops);
			return NULL;
		}
		if (p->error) {
			astStackFree(&values);
			opStackFree(&ops);
			return NULL;
		}
	}

	if (values.size != 1) {
		p->error = SYNTACTIC_ERROR;
		astStackFree(&values);
		opStackFree(&ops);
		return NULL;
	}

	Ast *result = astStackPop(&values);
	astStackFree(&values);
	opStackFree(&ops);
	return result;
}

// ---------------------------------------------------------------------

void parserInit (Parser *p) {
	if (p == NULL) return;
	
	p->symTable = htab_init(64);
	p->error = NO_ERROR;
	//p->pos.line = 0;			// idk
	//p->pos.column = 0;			// idk
	p->currentToken.type = TOKEN_INVALID;
	p->currentToken.content.ident = NULL;
	p->root = NULL;

	scanner_init(stdin);
}

void parserFree (Parser *p) {
	if (p == NULL) return;
	token_free(&p->currentToken);

	if (p->symTable) {
		htab_free(p->symTable);
		p->symTable = NULL;
	}
	astFree(p->root);
	p->root = NULL;

	scanner_deinit();
}

error_code parse (Parser *p) {
	if (p == NULL) return INTERNAL_ERROR; //asi

	if (updateToken(p) != NO_ERROR) return p->error;

	parseProlog(p);
	if (p->error) return p->error;

	parseClass(p);
	if (p->error) return p->error;

	while (currentType(p) == TOKEN_EOL) updateToken(p);
	if (currentType(p) != TOKEN_EOF) {
		return SYNTACTIC_ERROR;
	}

	// debug:
	// astPrint(p->root, 0);

	return NO_ERROR;
}