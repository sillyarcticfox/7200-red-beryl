/*
    em720 - Assemble and emulate programs for the 7200 "Red Beryl" CPU
    Copyright (C) 2026  sillyarcticfox

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <regex.h>

#include "em720.h"

#define KEYBOARD_CONNECTED 1
#define MOUSE_CONNECTED 0
#define TEXT_MON_CONNECTED 1
#define GRPH_MON_CONNECTED 0
#define DISK_CONNECTED 0

int main(int argv, char *argc[])
{   
    puts("em720  Copyright (C) 2026  sillyarcticfox\n\
This program comes with ABSOLUTELY NO WARRANTY.\n\
This is free software, and you are welcome to redistribute it\n\
under certain conditions.\n");

    unsigned short *memory = calloc(16777216, sizeof(short));
    Register register_file[127];
    #if DISK_CONNECTED
        VirtualDisk disk = (VirtualDisk){33554432, calloc(33554432, sizeof(short)), 1};
    #endif

    // Register Setup
    //========================================================================================================
    for (int i = 0; i < 24; i++)
    {
        snprintf(register_file[i].label, sizeof(register_file[i].label), "r%d", i);
        register_file[i].bitwidth = 16;
    }

    for (int i = 24; i < 40; i++)
    {
        snprintf(register_file[i].label, sizeof(register_file[i].label), "e%d", i-24);
        register_file[i].bitwidth = 24;
    }

    strcpy(register_file[40].label, "ir0");
    register_file[40].bitwidth = 16;
    strcpy(register_file[41].label, "ir1");
    register_file[41].bitwidth = 24;
    strcpy(register_file[42].label, "ir2");
    register_file[42].bitwidth = 24;
    strcpy(register_file[43].label, "ir3");
    register_file[43].bitwidth = 24;

    strcpy(register_file[44].label, "flags");
    register_file[44].bitwidth = 5;
    strcpy(register_file[45].label, "sp");
    register_file[45].bitwidth = 16;
    strcpy(register_file[46].label, "pc");
    register_file[46].bitwidth = 24;

    for (int i = 0; i < 47; i++)
        register_file[i].value = 0;

    for (int i = 0; i < 47; i++)
        printf("%s, %d-bit, %d\n", register_file[i].label, register_file[i].bitwidth, register_file[i].value);

    //========================================================================================================

    // Input file reading
    //=================================================================
    if (argv < 2) {
        printf("fatal: no input file\n");
        return 1;
    }

    FILE *code = fopen(argc[1], "r");
    if (code == NULL) {
        printf("fatal: file not found\n");
        return 1;
    }

    fseek(code, 0, SEEK_END);
    long fileSize = ftell(code);
    rewind(code);

    char *assemblyCode = (char *)malloc(fileSize + 1);
    if (!assemblyCode) {
        printf("fatal: failed to allocate memory for assembly code\n");
        fclose(code);
        return 1;
    }

    size_t bytesRead = fread(assemblyCode, 1, fileSize, code);
    assemblyCode[bytesRead] = '\0';

    fclose(code);
    //=================================================================

    // Assemble and start emulation
    //================================
    assemble(assemblyCode, memory, 0);

    loop(memory, register_file);
    //================================

    // Quit program
    //=================
    free(memory);
    free(assemblyCode);
    #if DISK_CONNECTED
        free(disk.values);
    #endif
    
    return 0;
    //=================
}

// Main emulation loop
void loop(unsigned short *memory, Register *registers)
{
    while (1)
    {
        
    }
}

// Assemble code into memory
void assemble(char *input, unsigned short *memory, unsigned int start_offset)
{      
    int line_count;
    Instruction *instructions = calloc(1048576, sizeof(Instruction)); // Up to 1 million instructions
    char **lines = split_string(input, "\n", &line_count);
    regex_t regex;

    int routine = 0;
    int routineIndex = 0;
    for (int i = 0; i < line_count; i++) {
        int tok_count;
        char **tokens = split_string(lines[i], " ", &tok_count);

        Instruction inst = {0,0,0,0,0};

        for (int j = 0; j < tok_count; j++)
        {   
            if (j == 0)
            {
                for (int k = 0; k < 0x29; k++)
                {
                    if (strcmp(instructionSet[k].label, tokens[j]) == 0)
                    {
                        inst.opcode = instructionSet[k].opcode;
                    }
                }
            }
            for (int k = 0; k < 47; k++)
            {
                if (strcmp(registerMap[k].label, tokens[j]) == 0)
                {
                    switch (j)
                    {
                        case 0:
                            break;
                        case 1:
                            inst.operand1 = registerMap[k].id;
                            break;
                        case 2:
                            inst.operand2 = registerMap[k].id;
                            break;
                        case 3:
                            inst.operand3 = registerMap[k].id;
                            break;
                    }
                }
            }
            switch (j)
            {
                case 0:
                    break;
                case 1:
                    parse_int(tokens[j], &inst.operand1);
                    break;
                case 2:
                    parse_int(tokens[j], &inst.operand2);
                    break;
                case 3:
                    parse_int(tokens[j], &inst.operand3);
                    break;
            }
            if (j == 0)
            {
                if (strcmp(tokens[j], "%org") == 0)
                {
                    parse_int(tokens[j+1], &start_offset);
                    break;
                }
            }
            if (j == 0)
            {
                regcomp(&regex, "^\\.[a-zA-Z0-9]+:$", REG_EXTENDED);
                if (regexec(&regex, tokens[j], 0, NULL, 0) == 0)
                {
                    routineIndex++;
                    routine = routineIndex;
                }
            }
            if (strcmp(tokens[j], "ret") == 0)
            {
                routine = 0;
            }
        }
        inst.routine = routine;
        instructions[i] = inst;

        split_string_free(tokens, tok_count);
    }

    for (int i = 0, j = 6; i < 1048577; i++, j += 4)
    {
        if (instructions[i].routine == 0)
        {
            memory[j] = instructions[i].opcode;
            memory[j+1] = (instructions[i].operand1 >> 8) & 0xffff;
            memory[j+2] = instructions[i].operand1 & 0xff; // TODO: make sure you add the high 16-bits of operand 2 to this
            // god I fucking hate bit manipulation icl
        }
    }

    free(instructions);
    split_string_free(lines, line_count);
}

char **split_string(const char *str, const char *delim, int *count) {
    char *copy = strdup(str);
    char *token;
    int capacity = 10;

    char **result = malloc(capacity * sizeof(char *));
    *count = 0;

    token = strtok(copy, delim);
    while (token != NULL) {
        if (*count >= capacity) {
            capacity *= 2;
            result = realloc(result, capacity * sizeof(char *));
        }

        result[*count] = strdup(token);
        (*count)++;

        token = strtok(NULL, delim);
    }

    free(copy);
    return result;
}

void split_string_free(char **tokens, int count) {
    for (int i = 0; i < count; i++) {
        free(tokens[i]);
    }
    free(tokens);
}

int parse_int(const char *str, int *out) {
    char *endptr;
    errno = 0;

    long val = strtol(str, &endptr, 0); // base 0 auto-detects 0x hex or decimal

    if (errno != 0) return 0;        // overflow/underflow
    if (*endptr != '\0') return 0;   // not fully parsed

    *out = (int)val;
    return 1; // success
}