#include <stdio.h>

typedef struct // Register
{
    unsigned int bitwidth;
    unsigned int value;
    char label[6];
} Register;

typedef struct // Instruction
{
    unsigned short opcode;
    unsigned int operand1;
    unsigned int operand2;
    unsigned int operand3;
    unsigned int routine;
} Instruction;

typedef struct // Instruction map object
{
    unsigned short opcode;
    char label[11];
} InstrucMap;

typedef struct // Register map object
{
    unsigned short id;
    char label[11];
} RegMap;

typedef struct 
{   
    unsigned int size; // Size in bytes
    unsigned short *values; // Array of values (bytes)
    unsigned int intPort; // Interrupt I/O port to connect the disk to (either 0 or 1)
} VirtualDisk;

InstrucMap instructionSet[] = {
    {0x0, "nop"},
    {0x1, "lir"},
    {0x2, "elir"},
    {0x3, "mov"},
    {0x4, "emov"},
    {0x5, "add"},
    {0x6, "eadd"},
    {0x7, "adc"},
    {0x8, "eadc"},
    {0x9, "sub"},
    {0xA, "esub"},
    {0xB, "mul"},
    {0xC, "div"},
    {0xD, "ediv"},
    {0xE, "and"},
    {0xF, "eand"},
    {0x10, "or"},
    {0x11, "eor"},
    {0x12, "xor"},
    {0x13, "exor"},
    {0x14, "not"},
    {0x15, "enot"},
    {0x16, "lsh"},
    {0x17, "elsh"},
    {0x18, "rsh"},
    {0x19, "ersh"},
    {0x1A, "cmp"},
    {0x1B, "ecmp"},
    {0x1C, "jmp"},
    {0x1D, "jmpi"},
    {0x1E, "jmpc"},
    {0x1F, "jmci"},
    {0x20, "svm"},
    {0x21, "ldm"},
    {0x22, "cal"},
    {0x23, "ret"},
    {0x24, "psh"},
    {0x25, "pop"},
    {0x26, "int"},
    {0x27, "pli"},
    {0x28, "hlt"}
};

RegMap registerMap[] = {
    {0, "r0"},
    {1, "r1"},
    {2, "r2"},
    {3, "r3"},
    {4, "r4"},
    {5, "r5"},
    {6, "r6"},
    {7, "r7"},
    {8, "r8"},
    {9, "r9"},
    {10, "r10"},
    {11, "r11"},
    {12, "r12"},
    {13, "r13"},
    {14, "r14"},
    {15, "r15"},
    {16, "r16"},
    {17, "r17"},
    {18, "r18"},
    {19, "r19"},
    {20, "r20"},
    {21, "r21"},
    {22, "r22"},
    {23, "r23"},
    {24, "e0"},
    {25, "e1"},
    {26, "e2"},
    {27, "e3"},
    {28, "e4"},
    {29, "e5"},
    {30, "e6"},
    {31, "e7"},
    {32, "e8"},
    {33, "e9"},
    {34, "e10"},
    {35, "e11"},
    {36, "e12"},
    {37, "e13"},
    {38, "e14"},
    {39, "e15"},
    {40, "ir0"},
    {41, "ir1"},
    {42, "ir2"},
    {43, "ir3"},
    {44, "flags"},
    {45, "sp"},
    {46, "pc"}
};

void loop(unsigned short *memory, Register *registers, FILE *memdump);
void assemble(char *input, unsigned short *memory, unsigned int start_offset);
char **split_string(const char *str, const char *delim, int *count);
void split_string_free(char **tokens, int count);
int parse_int(const char *str, int *out);
void write_array(FILE *f, unsigned short *arr, size_t len);

int u24(int n) {return (n & 0xFFF);}
int u5(int n) {return (n & 0x1F);}