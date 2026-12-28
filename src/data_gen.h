/* GERADO por tools/gen_data.py a partir de data/data.js. Não edite à mão. */
#ifndef DATA_GEN_H
#define DATA_GEN_H

#define NNODES 10
#define NCASES 6
#define NLETTERS 2
#define NBLOCKS 1
#define MAX_STAGES 3
#define MAX_OPTS 4

typedef struct { const char* name; int c; int r; int cabin; } Node;
typedef struct { const char* text; int good; } Opt;
typedef struct { const char* text; const char* q; int secs; int nopts; Opt opts[MAX_OPTS]; } Stage;
typedef struct { int at; int when; const char* clue; int nstages; Stage stages[MAX_STAGES]; } Case;
typedef struct { int when; const char* text; const char* clue; } Letter;
typedef struct { int node; int when; const char* text; } Block;

extern const Node NODES[NNODES];
extern const Case CASES[NCASES];
extern const Letter LETTERS[NLETTERS];
extern const Block BLOCKS[NBLOCKS];
extern const char* const CARTILHA;

#endif
